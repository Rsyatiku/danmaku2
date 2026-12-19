#include "Player/DanmakuCharacter.h"

#include "Boss/DanmakuBoss.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/PlatformTime.h"
#include "InputActionValue.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/DanmakuPlayerLaser.h"
#include "Player/DanmakuRogueliteComponent.h"
#include "Projectile/DanmakuHomingBullet.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "VFX/DanmakuVFXComponent.h"
#include "World/DanmakuAfterimage.h"
#include "World/DanmakuShockwave.h"

ADanmakuCharacter::ADanmakuCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// 見下ろし視点なのでコントローラ回転は使わない
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// 移動設定
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = false;
	MoveComp->RotationRate = FRotator(0.0f, 640.0f, 0.0f);
	MoveComp->MaxWalkSpeed = NormalSpeed;
	MoveComp->JumpZVelocity = JumpVelocity;
	MoveComp->AirControl = AirControl;
	MoveComp->BrakingDecelerationWalking = 2000.0f;
	MoveComp->bConstrainToPlane = false;
	MoveComp->bSnapToPlaneAtStart = false;

	// カメラブーム（見下ろし・固定角度）
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->TargetArmLength = ViewDistance;
	CameraBoom->SetRelativeRotation(ViewAngle);

	// カメラ
	TopDownCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));
	TopDownCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	TopDownCamera->bUsePawnControlRotation = false;
	TopDownCamera->SetFieldOfView(80.0f);

	// 仮の視認用メッシュ（BPで差し替え可能）
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetGenerateOverlapEvents(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(SphereMesh.Object);
		BodyMesh->SetRelativeLocation(FVector::ZeroVector);
		BodyMesh->SetRelativeScale3D(FVector(0.4f));
	}

	// サンデヴィスタン中のオーラ用ライト（通常は非表示）
	SandevistanAuraLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SandevistanAuraLight"));
	SandevistanAuraLight->SetupAttachment(RootComponent);
	SandevistanAuraLight->SetMobility(EComponentMobility::Movable);
	SandevistanAuraLight->SetVisibility(false);
	SandevistanAuraLight->SetLightColor(FLinearColor(1.0f, 0.8f, 0.15f));
	SandevistanAuraLight->SetAttenuationRadius(1200.0f);
	SandevistanAuraLight->SetIntensity(8000.0f);

	// ローグライト強化のリセット管理
	RogueliteComponent = CreateDefaultSubobject<UDanmakuRogueliteComponent>(TEXT("RogueliteComponent"));

	// Niagara 演出統合（アセットは BP の Details で割り当てる。未設定なら何もしない）
	VFXComponent = CreateDefaultSubobject<UDanmakuVFXComponent>(TEXT("VFXComponent"));
	if (VFXComponent)
	{
		VFXComponent->Effects.Add(TEXT("Player_Dash"), FDanmakuVFXEntry());
		VFXComponent->Effects.Add(TEXT("Time_Slow"), FDanmakuVFXEntry());
		VFXComponent->Effects.Add(TEXT("Player_Damage"), FDanmakuVFXEntry());
		VFXComponent->Effects.Add(TEXT("Player_Bomb"), FDanmakuVFXEntry());
		VFXComponent->Effects.Add(TEXT("Card_Select"), FDanmakuVFXEntry());
		VFXComponent->Effects.Add(TEXT("Card_Upgrade"), FDanmakuVFXEntry());
		VFXComponent->Effects.Add(TEXT("Card_Heal"), FDanmakuVFXEntry());
		VFXComponent->Effects.Add(TEXT("Card_Shield"), FDanmakuVFXEntry());
		VFXComponent->Effects.Add(TEXT("Card_SafetyNet"), FDanmakuVFXEntry());
	}
}

void ADanmakuCharacter::BeginPlay()
{
	Super::BeginPlay();
	CurrentHP = MaxHP;
	BombReadyTime = 0.0f;
	SetActorTickEnabled(false);
	ApplyPlayerVisual();
	AddDefaultMappingContext();
	ApplyCameraSettings();
	UpdateMoveSpeed();

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->JumpZVelocity = JumpVelocity;
		MoveComp->AirControl = AirControl;
	}

	// ボス戦開始: ローグライトのカード・強化状態を初期化
	if (RogueliteComponent)
	{
		RogueliteComponent->InitializeRogueliteRun();
	}
}

void ADanmakuCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyCameraSettings();
}

void ADanmakuCharacter::ApplyPlayerVisual()
{
	if (!BodyMesh)
	{
		return;
	}

	// BP側の設定に関係なく、小さな球体の見た目を適用
	if (UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
	{
		BodyMesh->SetStaticMesh(SphereMesh);
	}
	BodyMesh->SetRelativeLocation(FVector::ZeroVector);
	BodyMesh->SetRelativeScale3D(FVector(0.4f));

	// 発光マテリアルを優先（無ければ既存マテリアル）
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Danmaku/Materials/M_GlowUnlit.M_GlowUnlit"));
	if (!BaseMaterial)
	{
		BaseMaterial = BodyMesh->GetMaterial(0);
	}

	if (BaseMaterial)
	{
		BodyMesh->SetMaterial(0, BaseMaterial);
		BodyMID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (BodyMID)
		{
			BodyMesh->SetMaterial(0, BodyMID);
			UpdatePlayerVisualColor();
		}
	}
}

void ADanmakuCharacter::UpdatePlayerVisualColor()
{
	if (!BodyMID)
	{
		return;
	}

	// サンデヴィスタン中は黄色、無敵中は金色、それ以外は青色に発光
	FLinearColor PlayerColor;
	if (bSandevistanActive)
	{
		PlayerColor = SandevistanGlowColor;
	}
	else if (bInvincible || bBombActive)
	{
		PlayerColor = InvincibleGlowColor;
	}
	else
	{
		PlayerColor = PlayerGlowColor;
	}

	BodyMID->SetVectorParameterValue(TEXT("Color"), PlayerColor);
	BodyMID->SetVectorParameterValue(TEXT("BaseColor"), PlayerColor);
}

void ADanmakuCharacter::ApplyCameraSettings()
{
	if (CameraBoom)
	{
		CameraBoom->TargetArmLength = ViewDistance;
		CameraBoom->SetRelativeRotation(ViewAngle);

		// 角度は固定のまま、位置だけをバネのように滑らかに追従させる
		CameraBoom->bEnableCameraLag = bEnableCameraFollowLag;
		CameraBoom->CameraLagSpeed = FMath::Max(0.1f, CameraFollowLagSpeed);
		CameraBoom->bEnableCameraRotationLag = false;
	}
}

void ADanmakuCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	AddDefaultMappingContext();

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ADanmakuCharacter::Move);
		}

		if (SlowAction)
		{
			EnhancedInput->BindAction(SlowAction, ETriggerEvent::Started, this, &ADanmakuCharacter::StartSlow);
			EnhancedInput->BindAction(SlowAction, ETriggerEvent::Completed, this, &ADanmakuCharacter::StopSlow);
			EnhancedInput->BindAction(SlowAction, ETriggerEvent::Canceled, this, &ADanmakuCharacter::StopSlow);
		}

		if (DashAction)
		{
			EnhancedInput->BindAction(DashAction, ETriggerEvent::Started, this, &ADanmakuCharacter::StartDash);
			EnhancedInput->BindAction(DashAction, ETriggerEvent::Completed, this, &ADanmakuCharacter::StopDash);
			EnhancedInput->BindAction(DashAction, ETriggerEvent::Canceled, this, &ADanmakuCharacter::StopDash);
		}

		if (JumpAction)
		{
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ADanmakuCharacter::DoJumpStart);
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ADanmakuCharacter::DoJumpEnd);
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Canceled, this, &ADanmakuCharacter::DoJumpEnd);
		}

		if (FireAction)
		{
			EnhancedInput->BindAction(FireAction, ETriggerEvent::Started, this, &ADanmakuCharacter::StartFire);
			EnhancedInput->BindAction(FireAction, ETriggerEvent::Completed, this, &ADanmakuCharacter::StopFire);
			EnhancedInput->BindAction(FireAction, ETriggerEvent::Canceled, this, &ADanmakuCharacter::StopFire);
		}

		if (BombAction)
		{
			EnhancedInput->BindAction(BombAction, ETriggerEvent::Started, this, &ADanmakuCharacter::ActivateBomb);
		}
	}
}

void ADanmakuCharacter::AddDefaultMappingContext()
{
	if (bMappingContextAdded || !DefaultMappingContext)
	{
		return;
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LP))
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
				bMappingContextAdded = true;
			}
		}
	}
}

void ADanmakuCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();
	if (!Controller || MovementVector.IsNearlyZero())
	{
		return;
	}

	// カメラは固定角度なのでワールド軸ベースで移動（前=+X, 右=+Y）
	AddMovementInput(FVector::ForwardVector, MovementVector.Y);
	AddMovementInput(FVector::RightVector, MovementVector.X);
}

void ADanmakuCharacter::UpdateMoveSpeed()
{
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	// Ctrl と Shift 同時押しは低速を優先
	if (bIsSlow)
	{
		MoveComp->MaxWalkSpeed = SlowSpeed;
	}
	else if (bIsDash)
	{
		MoveComp->MaxWalkSpeed = DashSpeed;
	}
	else
	{
		MoveComp->MaxWalkSpeed = NormalSpeed;
	}
}

void ADanmakuCharacter::StartSlow(const FInputActionValue& Value)
{
	// 短押し判定用に押下時刻を記録（長押しは従来どおり低速移動）
	SlowPressRealTime = FPlatformTime::Seconds();
	bIsSlow = true;
	UpdateMoveSpeed();
}

void ADanmakuCharacter::StopSlow(const FInputActionValue& Value)
{
	const bool bTap = (FPlatformTime::Seconds() - SlowPressRealTime) <= SandevistanTapMaxDuration;

	bIsSlow = false;
	UpdateMoveSpeed();

	// Ctrl を素早く離したときだけサンデヴィスタンを発動/解除する
	if (bTap)
	{
		ToggleSandevistan();
	}
}

void ADanmakuCharacter::StartDash(const FInputActionValue& Value)
{
	bIsDash = true;
	UpdateMoveSpeed();

	if (VFXComponent)
	{
		VFXComponent->PlayEffectWithColor(TEXT("Player_Dash"), FLinearColor(0.4f, 0.8f, 1.0f, 1.0f));
	}
}

void ADanmakuCharacter::StopDash(const FInputActionValue& Value)
{
	bIsDash = false;
	UpdateMoveSpeed();

	if (VFXComponent)
	{
		VFXComponent->StopEffect(TEXT("Player_Dash"));
	}
}

void ADanmakuCharacter::DoJumpStart(const FInputActionValue& Value)
{
	Jump();
}

void ADanmakuCharacter::DoJumpEnd(const FInputActionValue& Value)
{
	StopJumping();
}

float ADanmakuCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// サンデヴィスタン中は完全無敵（既存の無敵・ボム無敵に加えて判定）
	if (bDead || bInvincible || bBombActive || bSandevistanActive || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	// ローグライトのシールドでダメージを吸収
	if (RogueliteComponent)
	{
		DamageAmount = RogueliteComponent->AbsorbDamage(DamageAmount);
		if (DamageAmount <= 0.0f)
		{
			return 0.0f;
		}
	}

	const float AppliedDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	CurrentHP = FMath::Clamp(CurrentHP - AppliedDamage, 0.0f, MaxHP);

	if (VFXComponent && AppliedDamage > 0.0f)
	{
		VFXComponent->PlayEffectWithColor(TEXT("Player_Damage"), FLinearColor(1.0f, 0.3f, 0.2f, 1.0f));
	}

	bInvincible = true;
	UpdatePlayerVisualColor();
	GetWorldTimerManager().SetTimer(InvincibleTimer, this, &ADanmakuCharacter::ResetInvincibility, InvincibleTime, false);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red,
			FString::Printf(TEXT("Player HP: %.0f / %.0f"), CurrentHP, MaxHP));
	}

	if (CurrentHP <= 0.0f)
	{
		bDead = true;
		// 発動中に死亡した場合は時間倍率などを必ず元に戻す
		EndSandevistan();
		// 敗北: ローグライトのカード・強化を終了
		if (RogueliteComponent)
		{
			RogueliteComponent->EndRogueliteRun();
		}
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->DisableMovement();
		}
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			PC->DisableInput(PC);
		}
	}

	return AppliedDamage;
}

void ADanmakuCharacter::ResetInvincibility()
{
	bInvincible = false;
	UpdatePlayerVisualColor();
}

void ADanmakuCharacter::StartFire()
{
	if (bDead || GetWorldTimerManager().IsTimerActive(FireTimer))
	{
		return;
	}

	// 1発目は即時、以降は FireInterval ごと。
	// サンデヴィスタン中は世界が遅いので、実時間で同じ連射速度になるよう間隔を補正する。
	const float Slow = FMath::Clamp(TimeSlowMultiplier, 0.05f, 1.0f);
	const float Interval = bSandevistanActive ? FireInterval * Slow : FireInterval;
	FireOneShot();
	GetWorldTimerManager().SetTimer(FireTimer, this, &ADanmakuCharacter::FireOneShot, FMath::Max(0.005f, Interval), true);
}

void ADanmakuCharacter::StopFire()
{
	GetWorldTimerManager().ClearTimer(FireTimer);
}

void ADanmakuCharacter::FireOneShot()
{
	if (bDead)
	{
		return;
	}

	ADanmakuBoss* Target = FindNearestEnemy();
	if (!Target)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector SpawnLocation = GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);
	const FVector Direction = (Target->GetActorLocation() - SpawnLocation).GetSafeNormal();

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UClass* ClassToSpawn = HomingBulletClass ? HomingBulletClass.Get() : ADanmakuHomingBullet::StaticClass();
	ADanmakuHomingBullet* Bullet = World->SpawnActor<ADanmakuHomingBullet>(ClassToSpawn, SpawnLocation, Direction.Rotation(), Params);
	if (Bullet)
	{
		Bullet->InitHomingBullet(Target, BulletSpeed, BulletDamage, HomingStrength, HomingRange, this);

		// サンデヴィスタン中でも自弾は通常速度で飛ぶように補正する
		if (bSandevistanActive)
		{
			Bullet->CustomTimeDilation = 1.0f / FMath::Clamp(TimeSlowMultiplier, 0.05f, 1.0f);
		}
		++ShotsFired;
	}
}

// =====================================================================
// サンデヴィスタン（時間加速能力）
// =====================================================================

void ADanmakuCharacter::ActivateSandevistan()
{
	// 発動中は再発動しない（効果時間は延長されない）
	if (bSandevistanActive || bDead)
	{
		return;
	}

	const double Now = FPlatformTime::Seconds();
	if (SandevistanCooldown > 0.0f && Now < SandevistanReadyRealTime)
	{
		return;
	}

	bSandevistanActive = true;
	SandevistanStartRealTime = Now;
	LastSandevistanTickRealTime = Now;
	LastAfterimageRealTime = Now;
	LastAfterimageLocation = GetActorLocation();
	AfterimageHue = 0.0f;

	const float Slow = FMath::Clamp(TimeSlowMultiplier, 0.05f, 1.0f);

	// 世界だけを低速化し、プレイヤーは CustomTimeDilation で相殺して通常速度を維持する
	SavedGlobalTimeDilation = UGameplayStatics::GetGlobalTimeDilation(this);
	UGameplayStatics::SetGlobalTimeDilation(this, SavedGlobalTimeDilation * Slow);
	CustomTimeDilation = 1.0f / Slow;

	// 射撃レート・自弾も実時間で通常どおりになるよう補正
	RescaleFireTimer(Slow);
	ApplySandevistanToPlayerAttacks(1.0f / Slow);

	if (SandevistanAuraLight)
	{
		SandevistanAuraLight->SetVisibility(true);
	}

	SetActorTickEnabled(true);
	UpdatePlayerVisualColor();

	if (VFXComponent)
	{
		VFXComponent->PlayEffectWithColor(TEXT("Time_Slow"), FLinearColor(1.0f, 0.9f, 0.1f, 1.0f));
	}

	UE_LOG(LogTemp, Log, TEXT("Sandevistan activated (time %.2f, duration %.1fs)"), Slow, SandevistanDuration);
}

void ADanmakuCharacter::ToggleSandevistan()
{
	// 単押しで発動、発動中の単押しで解除
	if (bSandevistanActive)
	{
		EndSandevistan();
	}
	else
	{
		ActivateSandevistan();
	}
}

void ADanmakuCharacter::EndSandevistan()
{
	if (!bSandevistanActive)
	{
		return;
	}

	bSandevistanActive = false;
	SandevistanEndRealTime = FPlatformTime::Seconds();
	SandevistanReadyRealTime = SandevistanEndRealTime + FMath::Max(0.0f, SandevistanCooldown);

	// 時間倍率を確実に元へ戻す
	UGameplayStatics::SetGlobalTimeDilation(this, SavedGlobalTimeDilation);
	CustomTimeDilation = 1.0f;

	RescaleFireTimer(1.0f);
	ApplySandevistanToPlayerAttacks(1.0f);

	if (SandevistanAuraLight)
	{
		SandevistanAuraLight->SetVisibility(false);
	}

	SetActorTickEnabled(false);
	UpdatePlayerVisualColor();

	if (VFXComponent)
	{
		VFXComponent->StopEffect(TEXT("Time_Slow"));
	}

	// フェイズシフト: 終了後に追加の無敵時間を付与（カード未取得なら何もしない）
	if (RogueliteComponent && RogueliteComponent->SandevistanInvincibilityBonus > 0.0f && !bDead)
	{
		const float Bonus = RogueliteComponent->SandevistanInvincibilityBonus;
		const float Remaining = GetWorldTimerManager().GetTimerRemaining(InvincibleTimer);
		bInvincible = true;
		GetWorldTimerManager().SetTimer(InvincibleTimer, this, &ADanmakuCharacter::ResetInvincibility,
			FMath::Max(Bonus, Remaining), false);
		UpdatePlayerVisualColor();
	}

	UE_LOG(LogTemp, Log, TEXT("Sandevistan ended"));
}

void ADanmakuCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bSandevistanActive)
	{
		return;
	}

	if (bDead)
	{
		EndSandevistan();
		return;
	}

	// 実時間（時間低速化の影響を受けない）で発動時間を管理する
	const double Now = FPlatformTime::Seconds();

	// ポーズや長いヒッチで実時間が飛んだ場合は残り時間を保つ
	if (LastSandevistanTickRealTime > 0.0 && (Now - LastSandevistanTickRealTime) > 0.5)
	{
		SandevistanStartRealTime += (Now - LastSandevistanTickRealTime);
	}
	LastSandevistanTickRealTime = Now;

	if (Now - SandevistanStartRealTime >= SandevistanDuration)
	{
		EndSandevistan();
		return;
	}

	// 移動距離ベースで残像を生成（高速移動時も間隔が自然に広がる）
	const FVector Location = GetActorLocation();
	const float Speed = GetVelocity().Size2D();
	if (Speed > 100.0f
		&& FVector::Dist2D(Location, LastAfterimageLocation) >= AfterimageDistance
		&& (Now - LastAfterimageRealTime) >= AfterimageInterval)
	{
		LastAfterimageRealTime = Now;
		LastAfterimageLocation = Location;
		SpawnAfterimage();
	}

	UpdateSandevistanAura();
}

void ADanmakuCharacter::SpawnAfterimage()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 消えた残像の参照を掃除し、上限を超えないようにする
	ActiveAfterimages.RemoveAll([](const TWeakObjectPtr<ADanmakuAfterimage>& Item)
	{
		return !Item.IsValid();
	});
	if (ActiveAfterimages.Num() >= MaxAfterimages)
	{
		return;
	}

	// 赤・橙・黄・緑・青・紫を循環
	AfterimageHue = FMath::Fmod(AfterimageHue + 47.0f, 360.0f);
	const FLinearColor Rainbow = FLinearColor::MakeFromHSV8(
		static_cast<uint8>(AfterimageHue / 360.0f * 255.0f), 255, 255);

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UClass* ClassToSpawn = AfterimageClass ? AfterimageClass.Get() : ADanmakuAfterimage::StaticClass();
	ADanmakuAfterimage* Afterimage = World->SpawnActor<ADanmakuAfterimage>(
		ClassToSpawn, GetActorLocation(), FRotator::ZeroRotator, Params);
	if (Afterimage)
	{
		Afterimage->InitAfterimage(Rainbow * AfterimageBrightness, AfterimageLifetime, 0.4f);
		ActiveAfterimages.Add(Afterimage);
	}
}

void ADanmakuCharacter::ApplySandevistanToPlayerAttacks(float CustomDilation)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<ADanmakuHomingBullet> It(World); It; ++It)
	{
		ADanmakuHomingBullet* Bullet = *It;
		if (Bullet && Bullet->GetOwner() == this)
		{
			Bullet->CustomTimeDilation = CustomDilation;
		}
	}
}

void ADanmakuCharacter::RescaleFireTimer(float Scale)
{
	if (!GetWorldTimerManager().IsTimerActive(FireTimer))
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(FireTimer);
	GetWorldTimerManager().SetTimer(FireTimer, this, &ADanmakuCharacter::FireOneShot,
		FMath::Max(0.005f, FireInterval * Scale), true);
}

void ADanmakuCharacter::UpdateSandevistanAura()
{
	if (!SandevistanAuraLight)
	{
		return;
	}
	const float Pulse = 0.5f + 0.5f * FMath::Sin(static_cast<float>(FPlatformTime::Seconds()) * 18.0f);
	SandevistanAuraLight->SetIntensity(FMath::Lerp(5000.0f, 11000.0f, Pulse));
}

float ADanmakuCharacter::GetSandevistanRemaining() const
{
	if (!bSandevistanActive)
	{
		return 0.0f;
	}
	return FMath::Max(0.0f,
		SandevistanDuration - static_cast<float>(FPlatformTime::Seconds() - SandevistanStartRealTime));
}

float ADanmakuCharacter::GetSandevistanFlashAlpha() const
{
	const double Now = FPlatformTime::Seconds();
	float Alpha = 0.0f;
	if (bSandevistanActive)
	{
		Alpha = FMath::Max(Alpha,
			0.45f * FMath::Exp(-static_cast<float>(Now - SandevistanStartRealTime) * 9.0f));
	}
	if (SandevistanEndRealTime > 0.0)
	{
		const float SinceEnd = static_cast<float>(Now - SandevistanEndRealTime);
		if (SinceEnd < 1.0f)
		{
			Alpha = FMath::Max(Alpha, 0.3f * FMath::Exp(-SinceEnd * 9.0f));
		}
	}
	return FMath::Clamp(Alpha, 0.0f, 0.5f);
}

ADanmakuBoss* ADanmakuCharacter::FindNearestEnemy() const
{
	TArray<AActor*> Bosses;
	UGameplayStatics::GetAllActorsOfClass(this, ADanmakuBoss::StaticClass(), Bosses);

	ADanmakuBoss* BestTarget = nullptr;
	float BestDistanceSq = HomingRange * HomingRange;
	for (AActor* Candidate : Bosses)
	{
		ADanmakuBoss* Boss = Cast<ADanmakuBoss>(Candidate);
		if (!Boss || Boss->IsDefeated())
		{
			continue;
		}
		const float DistanceSq = FVector::DistSquared(Boss->GetActorLocation(), GetActorLocation());
		if (DistanceSq < BestDistanceSq)
		{
			BestDistanceSq = DistanceSq;
			BestTarget = Boss;
		}
	}
	return BestTarget;
}

bool ADanmakuCharacter::CanActivateBomb() const
{
	const UWorld* World = GetWorld();
	return !bBombActive && World && World->GetTimeSeconds() >= BombReadyTime;
}

float ADanmakuCharacter::GetBombCooldownRemaining() const
{
	const UWorld* World = GetWorld();
	return World ? FMath::Max(0.0f, BombReadyTime - World->GetTimeSeconds()) : 0.0f;
}

void ADanmakuCharacter::ActivateBomb()
{
	if (!CanActivateBomb())
	{
		return;
	}

	ADanmakuBoss* Target = FindNearestEnemy();
	if (!Target)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Origin = GetActorLocation();
	FVector Direction = (Target->GetActorLocation() - Origin).GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		Direction = GetActorForwardVector();
	}

	const FTransform SpawnTransform(Direction.Rotation(), Origin);
	UClass* LaserClass = PlayerLaserClass ? PlayerLaserClass.Get() : ADanmakuPlayerLaser::StaticClass();

	ADanmakuPlayerLaser* Laser = World->SpawnActorDeferred<ADanmakuPlayerLaser>(
		LaserClass, SpawnTransform, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Laser)
	{
		return;
	}

	Laser->InitPlayerLaser(BombChargeTime, BombLaserDuration, BombLaserLength, BombLaserWidth,
		BombTotalDamage, BombDamageInterval, this);
	Laser->FinishSpawning(SpawnTransform);
	ActiveBombLaser = Laser;

	// 発動地点から円形のエネルギー波を広げる
	{
		UClass* WaveClass = BombShockwaveClass ? BombShockwaveClass.Get() : ADanmakuShockwave::StaticClass();
		const FVector WaveLocation = Origin + FVector(0.0f, 0.0f, -80.0f);
		World->SpawnActor<ADanmakuShockwave>(WaveClass, WaveLocation, FRotator::ZeroRotator);
	}

	bBombActive = true;
	bInvincible = true;
	UpdatePlayerVisualColor();

	if (VFXComponent)
	{
		VFXComponent->PlayEffectWithColor(TEXT("Player_Bomb"), FLinearColor(0.2f, 0.7f, 1.0f, 1.0f));
	}

	BombReadyTime = World->GetTimeSeconds() + BombCooldown;
	World->GetTimerManager().SetTimer(BombTimer, this, &ADanmakuCharacter::EndBomb, BombChargeTime + BombLaserDuration, false);

	UE_LOG(LogTemp, Log, TEXT("Bomb activated (cooldown %.0fs)"), BombCooldown);
}

void ADanmakuCharacter::EndBomb()
{
	GetWorldTimerManager().ClearTimer(BombTimer);

	if (ActiveBombLaser.IsValid())
	{
		ActiveBombLaser->Destroy();
	}
	ActiveBombLaser.Reset();

	bBombActive = false;
	bInvincible = false;
	UpdatePlayerVisualColor();

	if (VFXComponent)
	{
		VFXComponent->StopEffect(TEXT("Player_Bomb"));
	}

	UE_LOG(LogTemp, Log, TEXT("Bomb finished; invincibility cleared"));
}

void ADanmakuCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(FireTimer);
	GetWorldTimerManager().ClearTimer(BombTimer);

	// 発動中に終了・リスポーンした場合も時間倍率を必ず戻す
	if (bSandevistanActive)
	{
		UGameplayStatics::SetGlobalTimeDilation(this, SavedGlobalTimeDilation);
		CustomTimeDilation = 1.0f;
		bSandevistanActive = false;
	}

	if (ActiveBombLaser.IsValid())
	{
		ActiveBombLaser->Destroy();
	}
	ActiveBombLaser.Reset();
	bBombActive = false;
	bInvincible = false;

	Super::EndPlay(EndPlayReason);
}
