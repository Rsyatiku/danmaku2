#include "World/DanmakuShockwave.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ADanmakuShockwave::ADanmakuShockwave()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	RingISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("RingISM"));
	RingISM->SetupAttachment(Root);
	RingISM->SetMobility(EComponentMobility::Movable);
	RingISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RingISM->SetGenerateOverlapEvents(false);
	RingISM->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		RingISM->SetStaticMesh(SphereMesh.Object);
	}
}

void ADanmakuShockwave::BeginPlay()
{
	Super::BeginPlay();

	UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Danmaku/Materials/M_GlowAdditive.M_GlowAdditive"));
	if (Glow && RingISM)
	{
		RingMID = UMaterialInstanceDynamic::Create(Glow, this);
		if (RingMID)
		{
			RingMID->SetVectorParameterValue(TEXT("Color"), WaveColor);
			RingISM->SetMaterial(0, RingMID);
		}
	}

	// 円周上のドットを初期半径に配置
	Directions.Reset();
	const int32 Count = FMath::Max(8, DotCount);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Angle = 2.0f * PI * static_cast<float>(Index) / static_cast<float>(Count);
		const FVector Dir(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		Directions.Add(Dir);
		if (RingISM)
		{
			RingISM->AddInstance(FTransform(FRotator::ZeroRotator, Dir * StartRadius, FVector(DotScale)), false);
		}
	}
}

void ADanmakuShockwave::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!RingISM || Directions.Num() == 0)
	{
		Destroy();
		return;
	}

	Elapsed += DeltaSeconds;
	const float Alpha = FMath::Clamp(Elapsed / FMath::Max(0.05f, Duration), 0.0f, 1.0f);

	// 勢いよく広がって減速する（ease-out）
	const float Radius = FMath::Lerp(StartRadius, MaxRadius, 1.0f - FMath::Square(1.0f - Alpha));
	const float Scale = DotScale * (1.0f - Alpha * 0.4f);

	for (int32 Index = 0; Index < Directions.Num(); ++Index)
	{
		const FTransform Transform(FRotator::ZeroRotator, Directions[Index] * Radius, FVector(Scale));
		RingISM->UpdateInstanceTransform(Index, Transform, /*bWorldSpace=*/false,
			/*bMarkRenderStateDirty=*/false, /*bTeleport=*/Index == Directions.Num() - 1);
	}

	if (RingMID)
	{
		const FLinearColor Faded = WaveColor * (1.0f - Alpha);
		RingMID->SetVectorParameterValue(TEXT("Color"), Faded);
	}

	if (Alpha >= 1.0f)
	{
		Destroy();
	}
}
