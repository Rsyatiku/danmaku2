#include "World/DanmakuMagicCircle.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ADanmakuMagicCircle::ADanmakuMagicCircle()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	auto MakeISM = [&](const TCHAR* Name) -> UInstancedStaticMeshComponent*
	{
		UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		ISM->SetupAttachment(Root);
		ISM->SetMobility(EComponentMobility::Movable);
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ISM->SetGenerateOverlapEvents(false);
		ISM->SetCastShadow(false);
		if (UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
		{
			ISM->SetStaticMesh(Sphere);
		}
		return ISM;
	};

	DotISM = MakeISM(TEXT("DotISM"));
	PentagramISM = MakeISM(TEXT("PentagramISM"));
	EnergyISM = MakeISM(TEXT("EnergyISM"));

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(Root);
	GlowLight->SetMobility(EComponentMobility::Movable);
	GlowLight->SetLightColor(FLinearColor(1.0f, 0.05f, 0.02f));
	GlowLight->SetAttenuationRadius(1500.0f);
	GlowLight->SetIntensity(4000.0f);
	GlowLight->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
}

void ADanmakuMagicCircle::BeginPlay()
{
	Super::BeginPlay();

	SpawnRealTime = FPlatformTime::Seconds();

	UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Danmaku/Materials/M_GlowAdditive.M_GlowAdditive"));

	auto MakeMID = [&](UInstancedStaticMeshComponent* ISM, const FLinearColor& Color) -> UMaterialInstanceDynamic*
	{
		if (!Glow || !ISM)
		{
			return nullptr;
		}
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Glow, this);
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			ISM->SetMaterial(0, MID);
		}
		return MID;
	};

	DotMID = MakeMID(DotISM, CircleColor);
	PentagramMID = MakeMID(PentagramISM, PentagramColor);
	EnergyMID = MakeMID(EnergyISM, EnergyRingColor);

	BuildCircle();
	if (bDrawPentagram)
	{
		BuildPentagram();
	}
	if (bDrawEnergyRing)
	{
		BuildEnergyRing();
	}

	// フェードイン開始
	CurrentAlpha = (FadeInDuration > 0.0f) ? 0.0f : 1.0f;
	ApplyFade(CurrentAlpha);
}

void ADanmakuMagicCircle::SetFollowTarget(AActor* InTarget, float InHeightOffset)
{
	FollowTarget = InTarget;
	FollowHeight = InHeightOffset;
	if (InTarget)
	{
		const FVector Base = InTarget->GetActorLocation();
		SetActorLocation(FVector(Base.X, Base.Y, Base.Z + FollowHeight));
	}
}

void ADanmakuMagicCircle::StartFadeOut(float Duration)
{
	if (FadeOutStartTime < 0.0)
	{
		FadeOutStartTime = FPlatformTime::Seconds();
		FadeOutDuration = FMath::Max(0.05f, Duration);
	}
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

	auto AddDot = [&](UInstancedStaticMeshComponent* ISM, const FVector& Position, float ExtraScale)
	{
		if (!ISM)
		{
			return;
		}
		const FTransform Transform(FRotator::ZeroRotator, Position, FVector(Scale * ExtraScale));
		ISM->AddInstance(Transform, /*bWorldSpace=*/false);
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
			AddDot(DotISM, FVector(FMath::Cos(Angle) * RingRadius, FMath::Sin(Angle) * RingRadius, 0.0f), 1.0f);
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
			AddDot(DotISM, Dir * Dist, 0.8f);
		}
	}

	// 外周のルーン
	const int32 Runes = 12;
	for (int32 Index = 0; Index < Runes; ++Index)
	{
		const float Angle = 2.0f * PI * static_cast<float>(Index) / static_cast<float>(Runes);
		AddDot(DotISM, FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f) * MaxRadius * 1.08f, 1.8f);
	}
}

void ADanmakuMagicCircle::BuildPentagram()
{
	if (!PentagramISM)
	{
		return;
	}

	const float Scale = FMath::Max(0.5f, DotRadius) / 50.0f;
	const float Spacing = FMath::Max(10.0f, DotSpacing) * 0.8f;
	const float StarRadius = FMath::Max(50.0f, Radius) * FMath::Clamp(PentagramRadiusRatio, 0.1f, 1.5f);
	const int32 Points = FMath::Max(3, PentagramPoints);

	// 頂点（上向き開始）
	TArray<FVector> Vertices;
	Vertices.Reserve(Points);
	for (int32 Index = 0; Index < Points; ++Index)
	{
		const float Angle = -PI * 0.5f + 2.0f * PI * static_cast<float>(Index) / static_cast<float>(Points);
		Vertices.Add(FVector(FMath::Cos(Angle) * StarRadius, FMath::Sin(Angle) * StarRadius, 0.0f));
	}

	// 星型多角形（5なら2つ先の頂点へ結ぶ）の辺をドットで描く
	const int32 ConnectStep = FMath::Max(1, (Points - 1) / 2);
	for (int32 Index = 0; Index < Points; ++Index)
	{
		const FVector From = Vertices[Index];
		const FVector To = Vertices[(Index + ConnectStep) % Points];
		const float EdgeLength = FVector::Dist(From, To);
		const int32 Steps = FMath::Max(2, FMath::RoundToInt(EdgeLength / Spacing));
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			const float Alpha = static_cast<float>(Step) / static_cast<float>(Steps);
			const FVector Position = FMath::Lerp(From, To, Alpha);
			PentagramISM->AddInstance(
				FTransform(FRotator::ZeroRotator, Position, FVector(Scale * 1.1f)), false);
		}
	}
}

void ADanmakuMagicCircle::BuildEnergyRing()
{
	if (!EnergyISM)
	{
		return;
	}

	const float Scale = FMath::Max(0.5f, DotRadius) / 50.0f;
	const float Spacing = FMath::Max(10.0f, DotSpacing);
	const float RingRadius = FMath::Max(50.0f, Radius) * FMath::Max(1.0f, EnergyRingRadiusRatio);

	// 二重の外周リング
	for (int32 Ring = 0; Ring < 2; ++Ring)
	{
		const float R = RingRadius + Ring * Spacing * 0.9f;
		const int32 Steps = FMath::Max(12, FMath::RoundToInt(2.0f * PI * R / (Spacing * 0.75f)));
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			const float Angle = 2.0f * PI * static_cast<float>(Step) / static_cast<float>(Steps);
			EnergyISM->AddInstance(FTransform(FRotator::ZeroRotator,
				FVector(FMath::Cos(Angle) * R, FMath::Sin(Angle) * R, 0.0f),
				FVector(Scale * (Ring == 0 ? 0.7f : 0.5f))), false);
		}
	}
}

void ADanmakuMagicCircle::ApplyFade(float Alpha)
{
	CurrentAlpha = FMath::Clamp(Alpha, 0.0f, 1.0f);

	if (DotMID)
	{
		DotMID->SetVectorParameterValue(TEXT("Color"), CircleColor * CurrentAlpha);
	}
	if (PentagramMID)
	{
		PentagramMID->SetVectorParameterValue(TEXT("Color"), PentagramColor * CurrentAlpha);
	}
	if (EnergyMID)
	{
		EnergyMID->SetVectorParameterValue(TEXT("Color"), EnergyRingColor * CurrentAlpha);
	}
}

void ADanmakuMagicCircle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// ボスに追従
	if (FollowTarget.IsValid())
	{
		const FVector Base = FollowTarget->GetActorLocation();
		SetActorLocation(FVector(Base.X, Base.Y, Base.Z + FollowHeight));
	}

	// 外周はゆっくり回転
	AddActorLocalRotation(FRotator(0.0f, RotationSpeed * DeltaSeconds, 0.0f));

	// 五芒星は逆方向に回転（親の回転を打ち消してから逆回転）
	if (PentagramISM && bDrawPentagram)
	{
		const float Relative = -(RotationSpeed + PentagramRotationSpeed) * DeltaSeconds;
		PentagramISM->AddLocalRotation(FRotator(0.0f, Relative, 0.0f));
	}

	// エネルギーリングは別方向に速く回転
	if (EnergyISM && bDrawEnergyRing)
	{
		const float Relative = (EnergyRingRotationSpeed - RotationSpeed) * DeltaSeconds;
		EnergyISM->AddLocalRotation(FRotator(0.0f, Relative, 0.0f));
	}

	// フェード処理
	float Alpha = 1.0f;
	if (FadeOutStartTime >= 0.0)
	{
		const float Elapsed = static_cast<float>(FPlatformTime::Seconds() - FadeOutStartTime);
		Alpha = 1.0f - Elapsed / FadeOutDuration;
		if (Alpha <= 0.0f)
		{
			Destroy();
			return;
		}
	}
	else if (FadeInDuration > 0.0f)
	{
		const float Elapsed = static_cast<float>(FPlatformTime::Seconds() - SpawnRealTime);
		Alpha = FMath::Clamp(Elapsed / FadeInDuration, 0.0f, 1.0f);
	}

	if (!FMath::IsNearlyEqual(Alpha, CurrentAlpha, 0.01f))
	{
		ApplyFade(Alpha);
	}

	if (GlowLight)
	{
		const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 6.0f);
		GlowLight->SetIntensity(FMath::Lerp(2000.0f, 6500.0f, Pulse) * CurrentAlpha);
	}
}

ADanmakuPentagramCircle::ADanmakuPentagramCircle()
{
	// 第三形態用: 五芒星＋紫白の外周エネルギーリング
	bDrawPentagram = true;
	bDrawEnergyRing = true;
	Radius = 550.0f;
	RingCount = 3;
	SpokeCount = 0;
	DotSpacing = 80.0f;
	PentagramPoints = 5;
	PentagramRadiusRatio = 0.62f;
	PentagramRotationSpeed = 55.0f;
	EnergyRingRadiusRatio = 1.25f;
	EnergyRingRotationSpeed = 70.0f;
	FadeInDuration = 0.8f;
}
