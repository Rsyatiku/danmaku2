#include "Projectile/DanmakuHomingBullet.h"

#include "Boss/DanmakuBoss.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ADanmakuHomingBullet::ADanmakuHomingBullet()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(10.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);
	RootComponent = Collision;
	Collision->OnComponentBeginOverlap.AddDynamic(this, &ADanmakuHomingBullet::OnSphereOverlap);

	BulletMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BulletMesh"));
	BulletMesh->SetupAttachment(Collision);
	BulletMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BulletMesh->SetGenerateOverlapEvents(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		BulletMesh->SetStaticMesh(SphereMesh.Object);
		BulletMesh->SetRelativeScale3D(FVector(0.15f));
	}

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = Collision;
	ProjectileMovement->InitialSpeed = Speed;
	ProjectileMovement->MaxSpeed = Speed;
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;
}

void ADanmakuHomingBullet::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(LifeSeconds);

	if (BulletMesh)
	{
		if (UMaterialInterface* BaseMaterial = BulletMesh->GetMaterial(0))
		{
			BulletMID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			if (BulletMID)
			{
				BulletMesh->SetMaterial(0, BulletMID);
				BulletMID->SetVectorParameterValue(TEXT("Color"), BulletColor);
				BulletMID->SetVectorParameterValue(TEXT("BaseColor"), BulletColor);
			}
		}
	}
}

void ADanmakuHomingBullet::InitHomingBullet(AActor* InTarget, float InSpeed, float InDamage, float InHomingStrength, float InHomingRange, AActor* InInstigator)
{
	Target = InTarget;
	Speed = InSpeed;
	Damage = InDamage;
	HomingStrength = InHomingStrength;
	HomingRange = InHomingRange;
	SetOwner(InInstigator);
	SetInstigator(Cast<APawn>(InInstigator));

	FVector Direction = GetActorForwardVector();
	if (Target.IsValid())
	{
		Direction = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	}

	if (ProjectileMovement)
	{
		ProjectileMovement->InitialSpeed = Speed;
		ProjectileMovement->MaxSpeed = Speed;
		ProjectileMovement->Velocity = Direction * Speed;
	}
	SetLifeSpan(LifeSeconds);
}

AActor* ADanmakuHomingBullet::GetTarget() const
{
	return Target.Get();
}

void ADanmakuHomingBullet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	RetargetIfNeeded();

	if (!Target.IsValid() || !ProjectileMovement)
	{
		return;
	}

	const FVector CurrentDirection = ProjectileMovement->Velocity.GetSafeNormal();
	const FVector DesiredDirection = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	const FVector NewDirection = FMath::VInterpNormalRotationTo(CurrentDirection, DesiredDirection, DeltaSeconds, HomingStrength);

	ProjectileMovement->Velocity = NewDirection * Speed;
	SetActorRotation(NewDirection.Rotation());
}

void ADanmakuHomingBullet::RetargetIfNeeded()
{
	if (Target.IsValid())
	{
		if (const ADanmakuBoss* Boss = Cast<ADanmakuBoss>(Target.Get()))
		{
			if (Boss->IsDefeated())
			{
				Target = FindNearestEnemy();
			}
		}
		return;
	}
	Target = FindNearestEnemy();
}

AActor* ADanmakuHomingBullet::FindNearestEnemy() const
{
	TArray<AActor*> Bosses;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ADanmakuBoss::StaticClass(), Bosses);

	AActor* BestTarget = nullptr;
	float BestDistanceSq = HomingRange * HomingRange;
	for (AActor* Candidate : Bosses)
	{
		if (!IsValid(Candidate))
		{
			continue;
		}
		if (const ADanmakuBoss* Boss = Cast<ADanmakuBoss>(Candidate))
		{
			if (Boss->IsDefeated())
			{
				continue;
			}
		}
		const float DistanceSq = FVector::DistSquared(Candidate->GetActorLocation(), GetActorLocation());
		if (DistanceSq < BestDistanceSq)
		{
			BestDistanceSq = DistanceSq;
			BestTarget = Candidate;
		}
	}
	return BestTarget;
}

void ADanmakuHomingBullet::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this || OtherActor == GetOwner())
	{
		return;
	}

	if (ADanmakuBoss* Boss = Cast<ADanmakuBoss>(OtherActor))
	{
		if (!Boss->IsDefeated())
		{
			UGameplayStatics::ApplyDamage(Boss, Damage, GetInstigatorController(), this, UDamageType::StaticClass());
		}
		Destroy();
	}
}
