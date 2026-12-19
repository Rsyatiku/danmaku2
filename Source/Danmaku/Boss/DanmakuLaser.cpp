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

	// 三層が重なって見えるよう、加算合成の発光マテリアルを割り当てる
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMaterial(TEXT("/Game/Danmaku/Materials/M_GlowAdditive.M_GlowAdditive"));
	if (GlowMaterial.Succeeded())
	{
		BeamMesh->SetMaterial(0, GlowMaterial.Object);
	}

	// 三層構造: 外層（BeamMesh）の内側に中間層と中心層を重ねる
	MidBeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MidBeamMesh"));
	MidBeamMesh->SetupAttachment(Root);
	MidBeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MidBeamMesh->SetGenerateOverlapEvents(false);
	if (CubeMesh.Succeeded())
	{
		MidBeamMesh->SetStaticMesh(CubeMesh.Object);
	}
	if (GlowMaterial.Succeeded())
	{
		MidBeamMesh->SetMaterial(0, GlowMaterial.Object);
	}

	CoreBeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoreBeamMesh"));
	CoreBeamMesh->SetupAttachment(Root);
	CoreBeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CoreBeamMesh->SetGenerateOverlapEvents(false);
	if (CubeMesh.Succeeded())
	{
		CoreBeamMesh->SetStaticMesh(CubeMesh.Object);
	}
	if (GlowMaterial.Succeeded())
	{
		CoreBeamMesh->SetMaterial(0, GlowMaterial.Object);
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
	if (MidBeamMesh)
	{
		if (UMaterialInterface* MidBase = MidBeamMesh->GetMaterial(0))
		{
			MidBeamMID = UMaterialInstanceDynamic::Create(MidBase, this);
			if (MidBeamMID)
			{
				MidBeamMesh->SetMaterial(0, MidBeamMID);
				MidBeamMID->SetVectorParameterValue(TEXT("Color"), MidBeamColor);
				MidBeamMID->SetVectorParameterValue(TEXT("BaseColor"), MidBeamColor);
			}
		}
	}
	if (CoreBeamMesh)
	{
		if (UMaterialInterface* CoreBase = CoreBeamMesh->GetMaterial(0))
		{
			CoreBeamMID = UMaterialInstanceDynamic::Create(CoreBase, this);
			if (CoreBeamMID)
			{
				CoreBeamMesh->SetMaterial(0, CoreBeamMID);
				CoreBeamMID->SetVectorParameterValue(TEXT("Color"), CoreBeamColor);
				CoreBeamMID->SetVectorParameterValue(TEXT("BaseColor"), CoreBeamColor);
			}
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

void ADanmakuLaser::ApplyLayeredBeamColors(const FLinearColor& Outer, const FLinearColor& Mid, const FLinearColor& Core)
{
	BeamColor = Outer;
	MidBeamColor = Mid;
	CoreBeamColor = Core;

	if (BeamMID)
	{
		BeamMID->SetVectorParameterValue(TEXT("Color"), Outer);
		BeamMID->SetVectorParameterValue(TEXT("BaseColor"), Outer);
	}
	if (MidBeamMID)
	{
		MidBeamMID->SetVectorParameterValue(TEXT("Color"), Mid);
		MidBeamMID->SetVectorParameterValue(TEXT("BaseColor"), Mid);
	}
	if (CoreBeamMID)
	{
		CoreBeamMID->SetVectorParameterValue(TEXT("Color"), Core);
		CoreBeamMID->SetVectorParameterValue(TEXT("BaseColor"), Core);
	}
}

void ADanmakuLaser::UpdateBeamTransform(float InThickness)
{
	const float HalfLength = Length * 0.5f;

	// 外層
	BeamMesh->SetRelativeLocation(FVector(HalfLength, 0.0f, 0.0f));
	BeamMesh->SetRelativeScale3D(FVector(Length / 100.0f, InThickness / 100.0f, InThickness / 100.0f));

	// 中間層（薄青）
	if (MidBeamMesh)
	{
		const float MidThickness = InThickness * 0.55f;
		MidBeamMesh->SetRelativeLocation(FVector(HalfLength, 0.0f, 0.0f));
		MidBeamMesh->SetRelativeScale3D(FVector(Length / 100.0f, MidThickness / 100.0f, MidThickness / 100.0f));
	}

	// 中心層（白）
	if (CoreBeamMesh)
	{
		const float CoreThickness = InThickness * 0.22f;
		CoreBeamMesh->SetRelativeLocation(FVector(HalfLength, 0.0f, 0.0f));
		CoreBeamMesh->SetRelativeScale3D(FVector(Length / 100.0f, CoreThickness / 100.0f, CoreThickness / 100.0f));
	}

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

	UE_LOG(LogTemp, Log, TEXT("Laser firing end"));

	// 判定は即停止し、見た目は縮小しながらフェードアウトする
	StartFadeOut();
}

void ADanmakuLaser::StartFadeOut()
{
	FadeElapsed = 0.0f;
	if (FadeOutTime <= 0.0f)
	{
		BeamMesh->SetVisibility(false);
		if (MidBeamMesh) { MidBeamMesh->SetVisibility(false); }
		if (CoreBeamMesh) { CoreBeamMesh->SetVisibility(false); }
		Destroy();
		return;
	}

	GetWorldTimerManager().SetTimer(FadeTimer, this, &ADanmakuLaser::TickFadeOut, 0.03f, true);
}

void ADanmakuLaser::TickFadeOut()
{
	FadeElapsed += 0.03f;
	const float Alpha = FMath::Clamp(1.0f - FadeElapsed / FadeOutTime, 0.0f, 1.0f);

	// 太さを徐々に縮小
	UpdateBeamTransform(FMath::Max(1.0f, Thickness * Alpha));

	// 明るさも落とす
	if (BeamMID)
	{
		BeamMID->SetVectorParameterValue(TEXT("Color"), BeamColor * Alpha);
	}
	if (MidBeamMID)
	{
		MidBeamMID->SetVectorParameterValue(TEXT("Color"), MidBeamColor * Alpha);
	}
	if (CoreBeamMID)
	{
		CoreBeamMID->SetVectorParameterValue(TEXT("Color"), CoreBeamColor * Alpha);
	}

	if (Alpha <= 0.0f)
	{
		GetWorldTimerManager().ClearTimer(FadeTimer);
		BeamMesh->SetVisibility(false);
		if (MidBeamMesh) { MidBeamMesh->SetVisibility(false); }
		if (CoreBeamMesh) { CoreBeamMesh->SetVisibility(false); }
		Destroy();
	}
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
