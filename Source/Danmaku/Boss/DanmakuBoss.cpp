#include "Boss/DanmakuBoss.h"

#include "Boss/DanmakuAttackComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Player/DanmakuCharacter.h"
#include "UObject/ConstructorHelpers.h"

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
	LaserClass = ADanmakuLaser::StaticClass();
}

void ADanmakuBoss::BeginPlay()
{
	Super::BeginPlay();

	CurrentHP = MaxHP;
	OnBossHealthChanged.Broadcast(CurrentHP, MaxHP);
	UE_LOG(LogTemp, Log, TEXT("DanmakuBoss BeginPlay at %s (HP %.0f)"), *GetActorLocation().ToString(), CurrentHP);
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
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const FVector Dir = Direction.GetSafeNormal();
	const FVector SpawnLocation = GetMuzzleLocation() + Dir * MuzzleOffset;
	const FRotator SpawnRotation = Dir.Rotation();

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = nullptr;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UClass* ClassToSpawn = BulletClass ? BulletClass.Get() : ADanmakuBullet::StaticClass();
	ADanmakuBullet* Bullet = World->SpawnActor<ADanmakuBullet>(ClassToSpawn, SpawnLocation, SpawnRotation, Params);
	if (Bullet)
	{
		// 射程を超えた弾は破棄される
		Bullet->MaxRange = MaxRange;
		Bullet->InitBullet(Dir, Speed, Damage, this);
	}
	return Bullet;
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
