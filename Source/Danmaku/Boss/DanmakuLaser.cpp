#include "Boss/DanmakuLaser.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/DanmakuCharacter.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ADanmakuLaser::ADanmakuLaser()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	BeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeamMesh"));
	BeamMesh->SetupAttachment(Root);
	BeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeamMesh->SetGenerateOverlapEvents(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		BeamMesh->SetStaticMesh(CubeMesh.Object);
	}

	DamageBox = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageBox"));
	DamageBox->SetupAttachment(Root);
	DamageBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DamageBox->SetCollisionObjectType(ECC_WorldDynamic);
	DamageBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	DamageBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	DamageBox->SetGenerateOverlapEvents(true);
}

void ADanmakuLaser::InitLaser(float InChargeTime, float InFireTime, float InLength, float InThickness, float InDamage, float InDamageInterval)
{
	ChargeTime = FMath::Max(0.0f, InChargeTime);
	FireTime = FMath::Max(0.1f, InFireTime);
	Length = FMath::Max(100.0f, InLength);
	Thickness = FMath::Max(10.0f, InThickness);
	Damage = FMath::Max(0.0f, InDamage);
	DamageInterval = FMath::Max(0.1f, InDamageInterval);
}

void ADanmakuLaser::BeginPlay()
{
	Super::BeginPlay();

	// 予告中は細い表示（判定なし）
	UpdateBeamTransform(FMath::Max(5.0f, Thickness * 0.1f));
	DamageBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (UMaterialInterface* BaseMaterial = BeamMesh->GetMaterial(0))
	{
		BeamMID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (BeamMID)
		{
			BeamMesh->SetMaterial(0, BeamMID);
			BeamMID->SetVectorParameterValue(TEXT("Color"), BeamColor);
			BeamMID->SetVectorParameterValue(TEXT("BaseColor"), BeamColor);
		}
	}

	SetLifeSpan(ChargeTime + FireTime + 1.0f);
	GetWorldTimerManager().SetTimer(ChargeTimer, this, &ADanmakuLaser::StartFiring, ChargeTime, false);

	UE_LOG(LogTemp, Log, TEXT("Laser charging: %.2fs, firing: %.2fs, length: %.0f, thickness: %.0f"),
		ChargeTime, FireTime, Length, Thickness);
}

void ADanmakuLaser::ApplyBeamColor(const FLinearColor& InColor)
{
	BeamColor = InColor;
	if (BeamMID)
	{
		BeamMID->SetVectorParameterValue(TEXT("Color"), BeamColor);
		BeamMID->SetVectorParameterValue(TEXT("BaseColor"), BeamColor);
	}
}

void ADanmakuLaser::UpdateBeamTransform(float InThickness)
{
	const float HalfLength = Length * 0.5f;
	BeamMesh->SetRelativeLocation(FVector(HalfLength, 0.0f, 0.0f));
	BeamMesh->SetRelativeScale3D(FVector(Length / 100.0f, InThickness / 100.0f, InThickness / 100.0f));

	DamageBox->SetRelativeLocation(FVector(HalfLength, 0.0f, 0.0f));
	DamageBox->SetBoxExtent(FVector(HalfLength, Thickness * 0.5f, Thickness * 0.5f));
}

void ADanmakuLaser::StartFiring()
{
	UpdateBeamTransform(Thickness);
	DamageBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	GetWorldTimerManager().SetTimer(FireTimer, this, &ADanmakuLaser::StopFiring, FireTime, false);
	GetWorldTimerManager().SetTimer(DamageTimer, this, &ADanmakuLaser::ApplyLaserDamage, DamageInterval, true, 0.0f);
	ApplyLaserDamage();

	UE_LOG(LogTemp, Log, TEXT("Laser firing start"));
}

void ADanmakuLaser::StopFiring()
{
	GetWorldTimerManager().ClearTimer(DamageTimer);
	DamageBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeamMesh->SetVisibility(false);

	UE_LOG(LogTemp, Log, TEXT("Laser firing end"));
	Destroy();
}

void ADanmakuLaser::ApplyLaserDamage()
{
	if (!DamageBox || DamageBox->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
	{
		return;
	}

	TArray<AActor*> OverlappingActors;
	DamageBox->GetOverlappingActors(OverlappingActors, ADanmakuCharacter::StaticClass());
	for (AActor* Actor : OverlappingActors)
	{
		if (IsValid(Actor))
		{
			UGameplayStatics::ApplyDamage(Actor, Damage, nullptr, this, UDamageType::StaticClass());
		}
	}
}
