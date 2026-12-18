#include "World/DanmakuMagicCircle.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ADanmakuMagicCircle::ADanmakuMagicCircle()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	DotISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DotISM"));
	DotISM->SetupAttachment(Root);
	DotISM->SetMobility(EComponentMobility::Movable);
	DotISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DotISM->SetGenerateOverlapEvents(false);
	DotISM->SetCastShadow(false);
	if (UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
	{
		DotISM->SetStaticMesh(Sphere);
	}

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(Root);
	GlowLight->SetMobility(EComponentMobility::Movable);
	GlowLight->SetLightColor(FLinearColor(1.0f, 0.05f, 0.02f));
	GlowLight->SetAttenuationRadius(1200.0f);
	GlowLight->SetIntensity(4000.0f);
	GlowLight->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
}

void ADanmakuMagicCircle::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Danmaku/Materials/M_GlowUnlit.M_GlowUnlit")))
	{
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Glow, this))
		{
			MID->SetVectorParameterValue(TEXT("Color"), CircleColor);
			DotISM->SetMaterial(0, MID);
		}
	}

	BuildCircle();
}

void ADanmakuMagicCircle::BuildCircle()
{
	if (!DotISM)
	{
		return;
	}

	const float Scale = FMath::Max(0.5f, DotRadius) / 50.0f;
	const float Spacing = FMath::Max(10.0f, DotSpacing);
	const float MaxRadius = FMath::Max(50.0f, Radius);

	auto AddDot = [&](const FVector& Position, float ExtraScale)
	{
		const FTransform Transform(FRotator::ZeroRotator, Position, FVector(Scale * ExtraScale));
		DotISM->AddInstance(Transform, /*bWorldSpace=*/false);
	};

	// 同心円
	const int32 Rings = FMath::Max(1, RingCount);
	for (int32 Ring = 1; Ring <= Rings; ++Ring)
	{
		const float RingRadius = MaxRadius * static_cast<float>(Ring) / static_cast<float>(Rings);
		const int32 Steps = FMath::Max(12, FMath::RoundToInt(2.0f * PI * RingRadius / Spacing));
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			const float Angle = 2.0f * PI * static_cast<float>(Step) / static_cast<float>(Steps);
			AddDot(FVector(FMath::Cos(Angle) * RingRadius, FMath::Sin(Angle) * RingRadius, 0.0f), 1.0f);
		}
	}

	// 放射状の線
	const int32 Spokes = FMath::Max(0, SpokeCount);
	for (int32 Spoke = 0; Spoke < Spokes; ++Spoke)
	{
		const float Angle = 2.0f * PI * static_cast<float>(Spoke) / static_cast<float>(Spokes);
		const FVector Dir(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		for (float Dist = MaxRadius * 0.55f; Dist <= MaxRadius; Dist += Spacing)
		{
			AddDot(Dir * Dist, 0.8f);
		}
	}

	// 外周のルーン（大きめの点）
	const int32 Runes = 12;
	for (int32 Index = 0; Index < Runes; ++Index)
	{
		const float Angle = 2.0f * PI * static_cast<float>(Index) / static_cast<float>(Runes);
		AddDot(FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f) * MaxRadius * 1.12f, 1.8f);
	}
}

void ADanmakuMagicCircle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// ゆっくり回転
	AddActorLocalRotation(FRotator(0.0f, RotationSpeed * DeltaSeconds, 0.0f));

	if (GlowLight && bPulseLight)
	{
		const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 6.0f);
		GlowLight->SetIntensity(FMath::Lerp(2000.0f, 6500.0f, Pulse));
	}
}
