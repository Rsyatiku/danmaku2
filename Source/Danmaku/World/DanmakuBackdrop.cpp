#include "World/DanmakuBackdrop.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ADanmakuBackdrop::ADanmakuBackdrop()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	auto MakeISM = [&](const TCHAR* Name, const TCHAR* MeshPath) -> UInstancedStaticMeshComponent*
	{
		UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		ISM->SetupAttachment(Root);
		ISM->SetMobility(EComponentMobility::Movable);
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ISM->SetGenerateOverlapEvents(false);
		ISM->SetCastShadow(false);
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath))
		{
			ISM->SetStaticMesh(Mesh);
		}
		return ISM;
	};

	GridISM = MakeISM(TEXT("GridISM"), TEXT("/Engine/BasicShapes/Cube.Cube"));
	BeamISM_A = MakeISM(TEXT("BeamISM_A"), TEXT("/Engine/BasicShapes/Cube.Cube"));
	BeamISM_B = MakeISM(TEXT("BeamISM_B"), TEXT("/Engine/BasicShapes/Cube.Cube"));
	DotISM_A = MakeISM(TEXT("DotISM_A"), TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	DotISM_B = MakeISM(TEXT("DotISM_B"), TEXT("/Engine/BasicShapes/Sphere.Sphere"));
}

void ADanmakuBackdrop::BeginPlay()
{
	Super::BeginPlay();

	if (!GlowMaterial)
	{
		GlowMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Danmaku/Materials/M_GlowUnlit.M_GlowUnlit"));
	}

	Random.Initialize(Seed);

	if (bFloorGrid)
	{
		BuildFloorGrid();
	}
	BuildBeams();
	BuildDotClusters();
}

void ADanmakuBackdrop::ApplyGlow(UInstancedStaticMeshComponent* ISM, const FLinearColor& Color)
{
	if (!ISM || !GlowMaterial)
	{
		return;
	}

	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(GlowMaterial, this);
	if (MID)
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		ISM->SetMaterial(0, MID);
	}
}

void ADanmakuBackdrop::BuildFloorGrid()
{
	if (!GridISM)
	{
		return;
	}

	ApplyGlow(GridISM, GridColor);

	const float Spacing = FMath::Max(10.0f, GridSpacing);
	const float Extent = FMath::Max(100.0f, GridExtent);
	const float Thickness = FMath::Max(1.0f, GridLineThickness);
	const int32 Lines = FMath::CeilToInt(Extent / Spacing);

	for (int32 Index = -Lines; Index <= Lines; ++Index)
	{
		const float Offset = Index * Spacing;

		// X方向のライン
		FTransform AlongX(
			FRotator::ZeroRotator,
			FVector(0.0f, Offset, GridZ),
			FVector(Extent * 2.0f / 100.0f, Thickness / 100.0f, Thickness / 100.0f));
		GridISM->AddInstance(AlongX, /*bWorldSpace=*/true);

		// Y方向のライン
		FTransform AlongY(
			FRotator::ZeroRotator,
			FVector(Offset, 0.0f, GridZ),
			FVector(Thickness / 100.0f, Extent * 2.0f / 100.0f, Thickness / 100.0f));
		GridISM->AddInstance(AlongY, /*bWorldSpace=*/true);
	}
}

void ADanmakuBackdrop::BuildBeams()
{
	if (!BeamISM_A || !BeamISM_B)
	{
		return;
	}

	ApplyGlow(BeamISM_A, BeamColorA);
	ApplyGlow(BeamISM_B, BeamColorB);

	const int32 Count = FMath::Max(0, BeamCount);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const bool bUseA = (Index % 2 == 0);
		UInstancedStaticMeshComponent* ISM = bUseA ? BeamISM_A.Get() : BeamISM_B.Get();

		// 太い「主役」の光線をときどき混ぜる
		const bool bHero = (Index % 5 == 0);
		const float Thickness = bHero
			? FMath::FRandRange(BeamMaxThickness * 1.5f, BeamMaxThickness * 3.0f)
			: Random.FRandRange(BeamMinThickness, BeamMaxThickness);

		const float Yaw = Random.FRandRange(20.0f, 70.0f) * (bUseA ? 1.0f : -1.0f);
		const float Pitch = Random.FRandRange(-8.0f, 8.0f);

		const FVector Location(
			Random.FRandRange(-1500.0f, 2500.0f),
			Random.FRandRange(-3500.0f, 3500.0f),
			Random.FRandRange(BeamMinHeight, BeamMaxHeight));

		FTransform Transform(
			FRotator(Pitch, Yaw, 0.0f),
			Location,
			FVector(BeamLength / 100.0f, Thickness / 100.0f, Thickness / 100.0f));

		ISM->AddInstance(Transform, /*bWorldSpace=*/true);
	}
}

void ADanmakuBackdrop::BuildDotClusters()
{
	if (!DotISM_A || !DotISM_B)
	{
		return;
	}

	ApplyGlow(DotISM_A, DotColorA);
	ApplyGlow(DotISM_B, DotColorB);

	const int32 Clusters = FMath::Max(0, DotClusterCount);
	const float Spacing = FMath::Max(10.0f, DotSpacing);
	const float RowStep = Spacing * FMath::Sqrt(3.0f) * 0.5f;

	for (int32 Cluster = 0; Cluster < Clusters; ++Cluster)
	{
		const FVector Center(
			Random.FRandRange(-1500.0f, 2500.0f),
			Random.FRandRange(-3500.0f, 3500.0f),
			Random.FRandRange(100.0f, 850.0f));

		const float ClusterRadius = Random.FRandRange(180.0f, 520.0f);
		const bool bUseA = (Cluster % 3 != 2);
		UInstancedStaticMeshComponent* ISM = bUseA ? DotISM_A.Get() : DotISM_B.Get();

		// 六角格子（三角格子）状にドットを並べる
		const int32 Rows = FMath::CeilToInt(ClusterRadius / RowStep);
		for (int32 Row = -Rows; Row <= Rows; ++Row)
		{
			const float Y = Row * RowStep;
			const float XOffset = (FMath::Abs(Row) % 2 == 1) ? Spacing * 0.5f : 0.0f;
			const int32 Cols = FMath::CeilToInt(ClusterRadius / Spacing);

			for (int32 Col = -Cols; Col <= Cols; ++Col)
			{
				const float X = Col * Spacing + XOffset;
				if (X * X + Y * Y > ClusterRadius * ClusterRadius)
				{
					continue;
				}

				const float DotRadius = Random.FRandRange(DotMinRadius, DotMaxRadius);
				FTransform Transform(
					FRotator::ZeroRotator,
					Center + FVector(X, Y, 0.0f),
					FVector(DotRadius / 50.0f));
				ISM->AddInstance(Transform, /*bWorldSpace=*/true);
			}
		}
	}
}
