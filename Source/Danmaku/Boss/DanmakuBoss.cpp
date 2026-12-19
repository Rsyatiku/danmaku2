#include "Boss/DanmakuBoss.h"

#include "Boss/DanmakuAttackComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/DanmakuCharacter.h"
#include "Projectile/DanmakuLargeBullet.h"
#include "UObject/ConstructorHelpers.h"
#include "VFX/DanmakuVFXComponent.h"

ADanmakuBoss::ADanmakuBoss()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(Root);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(SphereMesh.Object);
		BodyMesh->SetRelativeScale3D(FVector(3.0f));
	}

	AttackComponent = CreateDefaultSubobject<UDanmakuAttackComponent>(TEXT("AttackComponent"));

	// Niagara 演出統合（アセット未設定なら何もしない）
	VFXComponent = CreateDefaultSubobject<UDanmakuVFXComponent>(TEXT("VFXComponent"));
	if (VFXComponent)
	{
		VFXComponent->Effects.Add(TEXT("Boss_Aura"), FDanmakuVFXEntry());
		VFXComponent->Effects.Add(TEXT("Boss_Transform"), FDanmakuVFXEntry());
		VFXComponent->Effects.Add(TEXT("Boss_Charge"), FDanmakuVFXEntry());
	}

	// 形態ごとのオーラ色: 青白 → 紫青 → 赤白 → 赤紫白
	PhaseAuraColors = {
		FLinearColor(0.3f, 0.7f, 2.5f, 1.0f),
		FLinearColor(1.2f, 0.3f, 2.5f, 1.0f),
		FLinearColor(2.8f, 0.25f, 0.2f, 1.0f),
		FLinearColor(2.8f, 0.15f, 1.6f, 1.0f)
	};

	// プレイヤー弾/レーザー用の当たり判定。
	// オブジェクトタイプを Pawn にして、既存の弾（Pawn に Overlap）と衝突させる。
	Hitbox = CreateDefaultSubobject<USphereComponent>(TEXT("Hitbox"));
	Hitbox->SetupAttachment(Root);
	Hitbox->InitSphereRadius(150.0f);
	Hitbox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Hitbox->SetCollisionObjectType(ECC_Pawn);
	Hitbox->SetCollisionResponseToAllChannels(ECR_Ignore);
	Hitbox->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	Hitbox->SetGenerateOverlapEvents(true);

	BulletClass = ADanmakuBullet::StaticClass();
	LargeBulletClass = ADanmakuLargeBullet::StaticClass();
	LaserClass = ADanmakuLaser::StaticClass();
}

void ADanmakuBoss::BeginPlay()
{
	Super::BeginPlay();

	CurrentHP = MaxHP;
	OnBossHealthChanged.Broadcast(CurrentHP, MaxHP);

	// 本体を赤く発光させる（Unlit 発光マテリアル）
	if (BodyMesh)
	{
		if (UMaterialInterface* GlowMaterial = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Game/Danmaku/Materials/M_GlowUnlit.M_GlowUnlit")))
		{
			if (UMaterialInstanceDynamic* GlowMID = UMaterialInstanceDynamic::Create(GlowMaterial, this))
			{
				GlowMID->SetVectorParameterValue(TEXT("Color"), BodyGlowColor);
				BodyMesh->SetMaterial(0, GlowMID);
			}
		}
	}

	UE_LOG(LogTemp, Log, TEXT("DanmakuBoss BeginPlay at %s (HP %.0f)"), *GetActorLocation().ToString(), CurrentHP);

	// 第1形態のオーラ演出
	if (VFXComponent)
	{
		VFXComponent->PlayEffectWithColor(TEXT("Boss_Aura"), PhaseAuraColors.IsValidIndex(0) ? PhaseAuraColors[0] : FLinearColor::White);
	}
}

void ADanmakuBoss::NotifyPhaseVisual(int32 PhaseIndex)
{
	if (!VFXComponent)
	{
		return;
	}

	const FLinearColor Color = PhaseAuraColors.IsValidIndex(PhaseIndex)
		? PhaseAuraColors[PhaseIndex]
		: FLinearColor::White;

	// 変化エフェクトを出し、オーラを新形態の色で張り直す
	VFXComponent->PlayEffectWithColor(TEXT("Boss_Transform"), Color);
	VFXComponent->StopEffect(TEXT("Boss_Aura"));
	VFXComponent->PlayEffectWithColor(TEXT("Boss_Aura"), Color);
}

float ADanmakuBoss::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDefeated || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float AppliedDamage = FMath::Min(DamageAmount, CurrentHP);
	CurrentHP = FMath::Max(0.0f, CurrentHP - AppliedDamage);
	OnBossHealthChanged.Broadcast(CurrentHP, MaxHP);

	UE_LOG(LogTemp, Log, TEXT("Boss damaged: %.1f -> HP %.1f / %.1f"), AppliedDamage, CurrentHP, MaxHP);

	if (CurrentHP <= 0.0f)
	{
		bDefeated = true;
		if (AttackComponent)
		{
			AttackComponent->StopAttackLoop();
		}
		if (Hitbox)
		{
			Hitbox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		// 撃破時: 残っている敵弾・レーザーをすべて消去
		ClearAllEnemyProjectiles();
		UE_LOG(LogTemp, Log, TEXT("Boss defeated"));
	}

	return AppliedDamage;
}

float ADanmakuBoss::GetHPPercent() const
{
	return MaxHP > 0.0f ? FMath::Clamp(CurrentHP / MaxHP, 0.0f, 1.0f) : 0.0f;
}

ADanmakuCharacter* ADanmakuBoss::GetPlayerCharacter() const
{
	return Cast<ADanmakuCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
}

FVector ADanmakuBoss::GetMuzzleLocation() const
{
	return GetActorLocation();
}

ADanmakuBullet* ADanmakuBoss::SpawnBullet(const FVector& Direction, float Speed, float Damage, float MaxRange)
{
	const FVector Dir = Direction.GetSafeNormal();
	return SpawnBulletAt(GetMuzzleLocation() + Dir * MuzzleOffset, Dir, Speed, Damage, MaxRange);
}

ADanmakuBullet* ADanmakuBoss::SpawnBulletAt(const FVector& SpawnLocation, const FVector& Direction, float Speed, float Damage,
	float MaxRange, TSubclassOf<ADanmakuBullet> ClassOverride)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FVector Dir = Direction.GetSafeNormal();
	if (Dir.IsNearlyZero())
	{
		Dir = FVector::ForwardVector;
	}
	const FRotator SpawnRotation = Dir.Rotation();

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = nullptr;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UClass* ClassToSpawn = ClassOverride
		? ClassOverride.Get()
		: (BulletClass ? BulletClass.Get() : ADanmakuBullet::StaticClass());
	ADanmakuBullet* Bullet = World->SpawnActor<ADanmakuBullet>(ClassToSpawn, SpawnLocation, SpawnRotation, Params);
	if (Bullet)
	{
		// 射程を超えた弾は破棄される
		Bullet->MaxRange = MaxRange;
		Bullet->InitBullet(Dir, Speed, Damage, this);
	}
	return Bullet;
}

ADanmakuBullet* ADanmakuBoss::SpawnLargeBullet(const FVector& Direction, float Speed, float Damage, float MaxRange)
{
	const FVector Dir = Direction.GetSafeNormal();
	ADanmakuBullet* Bullet = SpawnBulletAt(GetMuzzleLocation() + Dir * MuzzleOffset, Dir, Speed, Damage, MaxRange, LargeBulletClass);
	if (Bullet)
	{
		// クラス設定に関係なく大型・黄色の見た目と当たり判定を保証する
		Bullet->ApplyBulletStyle(FLinearColor(1.0f, 0.85f, 0.05f, 1.0f), 0.7f, 40.0f);
	}
	return Bullet;
}

void ADanmakuBoss::ClearAllEnemyProjectiles()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<ADanmakuBullet> It(World); It; ++It)
	{
		ADanmakuBullet* Bullet = *It;
		if (IsValid(Bullet) && Bullet->GetOwner() == this)
		{
			Bullet->Destroy();
		}
	}

	for (TActorIterator<ADanmakuLaser> It(World); It; ++It)
	{
		if (ADanmakuLaser* Laser = *It)
		{
			Laser->Destroy();
		}
	}
}

ADanmakuLaser* ADanmakuBoss::SpawnLaser(const FVector& Direction, float ChargeTime, float FireTime,
	float Length, float Thickness, float Damage, float DamageInterval)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FVector Dir = Direction;
	Dir.Z = 0.0f;
	Dir = Dir.GetSafeNormal();
	if (Dir.IsNearlyZero())
	{
		Dir = FVector::ForwardVector;
	}

	const FVector SpawnLocation = GetMuzzleLocation();
	const FRotator SpawnRotation(0.0f, Dir.Rotation().Yaw, 0.0f);
	const FTransform SpawnTransform(SpawnRotation, SpawnLocation);

	UClass* ClassToSpawn = LaserClass ? LaserClass.Get() : ADanmakuLaser::StaticClass();
	ADanmakuLaser* Laser = World->SpawnActorDeferred<ADanmakuLaser>(
		ClassToSpawn, SpawnTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Laser)
	{
		Laser->InitLaser(ChargeTime, FireTime, Length, Thickness, Damage, DamageInterval);
		Laser->FinishSpawning(SpawnTransform);
	}
	return Laser;
}
