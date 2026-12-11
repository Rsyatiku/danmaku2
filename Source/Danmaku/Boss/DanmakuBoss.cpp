#include "Boss/DanmakuBoss.h"

#include "Boss/DanmakuAttackComponent.h"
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

	BulletClass = ADanmakuBullet::StaticClass();
	LaserClass = ADanmakuLaser::StaticClass();
}

void ADanmakuBoss::BeginPlay()
{
	Super::BeginPlay();
	UE_LOG(LogTemp, Log, TEXT("DanmakuBoss BeginPlay at %s"), *GetActorLocation().ToString());
}

ADanmakuCharacter* ADanmakuBoss::GetPlayerCharacter() const
{
	return Cast<ADanmakuCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
}

FVector ADanmakuBoss::GetMuzzleLocation() const
{
	return GetActorLocation();
}

ADanmakuBullet* ADanmakuBoss::SpawnBullet(const FVector& Direction, float Speed, float Damage)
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
