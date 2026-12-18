#include "Player/DanmakuCharacter.h"

#include "Boss/DanmakuBoss.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/DanmakuPlayerLaser.h"
#include "Projectile/DanmakuHomingBullet.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ADanmakuCharacter::ADanmakuCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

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
}

void ADanmakuCharacter::BeginPlay()
{
	Super::BeginPlay();
	CurrentHP = MaxHP;
	BombReadyTime = 0.0f;
	ApplyPlayerVisual();
	AddDefaultMappingContext();
	ApplyCameraSettings();
	UpdateMoveSpeed();

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->JumpZVelocity = JumpVelocity;
		MoveComp->AirControl = AirControl;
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

	// 無敵中（被弾後の無敵時間・ボム発動中）は金色、それ以外は青色に発光
	const bool bIsInvincible = bInvincible || bBombActive;
	const FLinearColor PlayerColor = bIsInvincible ? InvincibleGlowColor : PlayerGlowColor;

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
	bIsSlow = true;
	UpdateMoveSpeed();
}

void ADanmakuCharacter::StopSlow(const FInputActionValue& Value)
{
	bIsSlow = false;
	UpdateMoveSpeed();
}

void ADanmakuCharacter::StartDash(const FInputActionValue& Value)
{
	bIsDash = true;
	UpdateMoveSpeed();
}

void ADanmakuCharacter::StopDash(const FInputActionValue& Value)
{
	bIsDash = false;
	UpdateMoveSpeed();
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
	if (bDead || bInvincible || bBombActive || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float AppliedDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	CurrentHP = FMath::Clamp(CurrentHP - AppliedDamage, 0.0f, MaxHP);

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

	// 1発目は即時、以降は FireInterval ごと
	FireOneShot();
	GetWorldTimerManager().SetTimer(FireTimer, this, &ADanmakuCharacter::FireOneShot, FireInterval, true);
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
		++ShotsFired;
	}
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

	bBombActive = true;
	bInvincible = true;
	UpdatePlayerVisualColor();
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

	UE_LOG(LogTemp, Log, TEXT("Bomb finished; invincibility cleared"));
}

void ADanmakuCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(FireTimer);
	GetWorldTimerManager().ClearTimer(BombTimer);

	if (ActiveBombLaser.IsValid())
	{
		ActiveBombLaser->Destroy();
	}
	ActiveBombLaser.Reset();
	bBombActive = false;
	bInvincible = false;

	Super::EndPlay(EndPlayReason);
}
