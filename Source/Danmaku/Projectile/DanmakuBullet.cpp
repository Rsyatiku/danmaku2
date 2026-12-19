#include "Projectile/DanmakuBullet.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraSystem.h"
#include "Player/DanmakuCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "VFX/DanmakuVFXComponent.h"

ADanmakuBullet::ADanmakuBullet()
{
	// MaxRange が設定された弾だけ Tick を有効にして画面外破棄を行う
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(12.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);
	RootComponent = Collision;
	Collision->OnComponentBeginOverlap.AddDynamic(this, &ADanmakuBullet::OnSphereOverlap);

	BulletMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BulletMesh"));
	BulletMesh->SetupAttachment(Collision);
	BulletMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BulletMesh->SetGenerateOverlapEvents(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		BulletMesh->SetStaticMesh(SphereMesh.Object);
		BulletMesh->SetRelativeScale3D(FVector(0.2f));
	}

	// 外周発光: 弾より一回り大きい加算合成の球を重ねる
	HaloMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HaloMesh"));
	HaloMesh->SetupAttachment(Collision);
	HaloMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HaloMesh->SetGenerateOverlapEvents(false);
	HaloMesh->SetCastShadow(false);
	if (SphereMesh.Succeeded())
	{
		HaloMesh->SetStaticMesh(SphereMesh.Object);
		HaloMesh->SetRelativeScale3D(FVector(0.36f));
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> HaloMaterial(
		TEXT("/Game/Danmaku/Materials/M_GlowAdditive.M_GlowAdditive"));
	if (HaloMaterial.Succeeded())
	{
		HaloMesh->SetMaterial(0, HaloMaterial.Object);
	}

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = Collision;
	ProjectileMovement->InitialSpeed = Speed;
	ProjectileMovement->MaxSpeed = Speed;
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;

	InitialLifeSpan = LifeSeconds;
}

void ADanmakuBullet::BeginPlay()
{
	Super::BeginPlay();

	SpawnLocation = GetActorLocation();
	SetActorTickEnabled(MaxRange > 0.0f);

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

	if (HaloMesh)
	{
		if (UMaterialInterface* HaloBase = HaloMesh->GetMaterial(0))
		{
			HaloMID = UMaterialInstanceDynamic::Create(HaloBase, this);
			if (HaloMID)
			{
				HaloMesh->SetMaterial(0, HaloMID);
				HaloMID->SetVectorParameterValue(TEXT("Color"), BulletColor * HaloIntensity);
				HaloMID->SetVectorParameterValue(TEXT("BaseColor"), BulletColor * HaloIntensity);
			}
		}
		if (HaloScale <= 1.0f)
		{
			HaloMesh->SetVisibility(false);
		}
	}

	if (ProjectileMovement)
	{
		ProjectileMovement->InitialSpeed = Speed;
		ProjectileMovement->MaxSpeed = Speed;
		ProjectileMovement->Velocity = MoveDirection.GetSafeNormal() * Speed;
	}
	SetLifeSpan(LifeSeconds);
}

void ADanmakuBullet::InitBullet(const FVector& InDirection, float InSpeed, float InDamage, AActor* InOwner)
{
	MoveDirection = InDirection.GetSafeNormal();
	Speed = InSpeed;
	Damage = InDamage;
	SetOwner(InOwner);

	if (ProjectileMovement)
	{
		ProjectileMovement->InitialSpeed = Speed;
		ProjectileMovement->MaxSpeed = Speed;
		ProjectileMovement->Velocity = MoveDirection * Speed;
	}
	SetLifeSpan(LifeSeconds);

	// 射程制限が有効なら発射位置から距離を測って破棄する
	if (MaxRange > 0.0f)
	{
		SpawnLocation = GetActorLocation();
		SetActorTickEnabled(true);
	}
	else
	{
		SetActorTickEnabled(false);
	}
}

void ADanmakuBullet::ApplyBulletStyle(FLinearColor InColor, float MeshScale, float CollisionRadius)
{
	if (InColor.A > 0.0f)
	{
		BulletColor = InColor;
		if (BulletMID)
		{
			BulletMID->SetVectorParameterValue(TEXT("Color"), BulletColor);
			BulletMID->SetVectorParameterValue(TEXT("BaseColor"), BulletColor);
		}
		if (HaloMID)
		{
			HaloMID->SetVectorParameterValue(TEXT("Color"), BulletColor * HaloIntensity);
			HaloMID->SetVectorParameterValue(TEXT("BaseColor"), BulletColor * HaloIntensity);
		}
	}

	if (MeshScale > 0.0f && BulletMesh)
	{
		BulletMesh->SetRelativeScale3D(FVector(MeshScale));
		if (HaloMesh)
		{
			HaloMesh->SetRelativeScale3D(FVector(MeshScale * HaloScale));
		}
	}

	if (CollisionRadius > 0.0f && Collision)
	{
		Collision->SetSphereRadius(CollisionRadius);
	}
}

void ADanmakuBullet::ApplyBulletShape(const FVector& MeshScale)
{
	if (BulletMesh)
	{
		BulletMesh->SetRelativeScale3D(MeshScale);
	}
	if (HaloMesh)
	{
		HaloMesh->SetRelativeScale3D(MeshScale * HaloScale);
	}
}

void ADanmakuBullet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (MaxRange > 0.0f && FVector::DistSquared(GetActorLocation(), SpawnLocation) > FMath::Square(MaxRange))
	{
		Destroy();
	}
}

void ADanmakuBullet::Destroyed()
{
	Super::Destroyed();

	// 命中以外（射程切れ・ボム消去など）の消滅演出
	if (!bHitPlayer && DestroyEffect && GetWorld())
	{
		FDanmakuVFXStyle Style;
		Style.Color = BulletColor;
		UDanmakuVFXComponent::SpawnOneShotAt(this, DestroyEffect, GetActorLocation(), FRotator::ZeroRotator, Style);
	}
}

void ADanmakuBullet::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this || OtherActor == GetOwner())
	{
		return;
	}

	if (ADanmakuCharacter* Player = Cast<ADanmakuCharacter>(OtherActor))
	{
		// 命中演出（消滅演出と区別する）
		bHitPlayer = true;
		if (HitEffect)
		{
			FDanmakuVFXStyle Style;
			Style.Color = BulletColor;
			UDanmakuVFXComponent::SpawnOneShotAt(this, HitEffect, GetActorLocation(), FRotator::ZeroRotator, Style);
		}
		UGameplayStatics::ApplyDamage(Player, Damage, nullptr, this, UDamageType::StaticClass());
		Destroy();
	}
}
