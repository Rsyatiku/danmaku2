#include "World/DanmakuAfterimage.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ADanmakuAfterimage::ADanmakuAfterimage()
{
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(false);
	Mesh->SetRelativeScale3D(FVector(0.4f));

	if (UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
	{
		Mesh->SetStaticMesh(Sphere);
	}
}

void ADanmakuAfterimage::InitAfterimage(const FLinearColor& InColor, float InLifetime, float InScale)
{
	BaseColor = InColor;
	Lifetime = FMath::Max(0.05f, InLifetime);
	StartScale = FMath::Max(0.01f, InScale);
	StartRealTime = FPlatformTime::Seconds();

	SetActorScale3D(FVector(StartScale));

	if (Mesh)
	{
		UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Game/Danmaku/Materials/M_GlowUnlit.M_GlowUnlit"));
		if (!Glow)
		{
			Glow = Mesh->GetMaterial(0);
		}
		if (Glow)
		{
			MID = UMaterialInstanceDynamic::Create(Glow, this);
			if (MID)
			{
				Mesh->SetMaterial(0, MID);
				MID->SetVectorParameterValue(TEXT("Color"), BaseColor);
			}
		}
	}
}

void ADanmakuAfterimage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double Now = FPlatformTime::Seconds();
	const float Elapsed = static_cast<float>(Now - StartRealTime);
	const float Alpha = FMath::Clamp(1.0f - Elapsed / Lifetime, 0.0f, 1.0f);

	if (MID)
	{
		MID->SetVectorParameterValue(TEXT("Color"), BaseColor * Alpha);
	}
	SetActorScale3D(FVector(StartScale * (0.5f + 0.5f * Alpha)));

	if (Alpha <= 0.0f)
	{
		Destroy();
	}
}
