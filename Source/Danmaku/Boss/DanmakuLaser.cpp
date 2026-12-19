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
	PrimaryActorTick.bCanEverTick = true;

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

	// チャージ中の発光球（プレイヤーのボムと同じ演出）
	ChargeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChargeMesh"));
	ChargeMesh->SetupAttachment(Root);
	ChargeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ChargeMesh->SetGenerateOverlapEvents(false);
	ChargeMesh->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		ChargeMesh->SetStaticMesh(SphereMesh.Object);
		ChargeMesh->SetRelativeScale3D(FVector(1.5f));
	}
	if (GlowMaterial.Succeeded())
	{
		ChargeMesh->SetMaterial(0, GlowMaterial.Object);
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

	if (ChargeMesh)
	{
		if (UMaterialInterface* ChargeBase = ChargeMesh->GetMaterial(0))
		{
			ChargeMID = UMaterialInstanceDynamic::Create(ChargeBase, this);
			if (ChargeMID)
			{
				ChargeMesh->SetMaterial(0, ChargeMID);
				ChargeMID->SetVectorParameterValue(TEXT("Color"), BeamColor);
				ChargeMID->SetVectorParameterValue(TEXT("BaseColor"), BeamColor);
			}
		}
	}

	bCharging = true;
	bFiring = false;

	SetLifeSpan(ChargeTime + FireTime + 1.0f);
	GetWorldTimerManager().SetTimer(ChargeTimer, this, &ADanmakuLaser::StartFiring, ChargeTime, false);

	UE_LOG(LogTemp, Log, TEXT("Laser charging: %.2fs, firing: %.2fs, length: %.0f, thickness: %.0f"),
		ChargeTime, FireTime, Length, Thickness);
}

void ADanmakuLaser::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float T = World->GetTimeSeconds();

	if (bCharging)
	{
		// プレイヤーのボムと同じ動き: 発光球が脈動・回転し、予告ビームも明滅する
		if (ChargeMesh)
		{
			const float Pulse = 2.2f + 1.0f * FMath::Sin(T * 22.0f);
			ChargeMesh->SetRelativeScale3D(FVector(Pulse));
			ChargeMesh->AddLocalRotation(FRotator(0.0f, 360.0f * DeltaSeconds, 90.0f * DeltaSeconds));
		}

		const float PreviewWidth = FMath::Max(5.0f,
			Thickness * (0.10f + 0.04f * (0.5f + 0.5f * FMath::Sin(T * 18.0f))));
		UpdateBeamTransform(PreviewWidth);

		const float Glow = 1.5f + 2.0f * (0.5f + 0.5f * FMath::Sin(T * 18.0f));
		if (ChargeMID)
		{
			const FLinearColor C(BeamColor.R * Glow, BeamColor.G * Glow, BeamColor.B * Glow, 1.0f);
			ChargeMID->SetVectorParameterValue(TEXT("Color"), C);
			ChargeMID->SetVectorParameterValue(TEXT("BaseColor"), C);
		}
		if (BeamMID)
		{
			const FLinearColor C(BeamColor.R * Glow * 0.5f, BeamColor.G * Glow * 0.5f, BeamColor.B * Glow * 0.5f, 1.0f);
			BeamMID->SetVectorParameterValue(TEXT("Color"), C);
			BeamMID->SetVectorParameterValue(TEXT("BaseColor"), C);
		}
	}
	else if (bFiring)
	{
		// 照射中は太さと明るさを脈動させる（色は維持）
		const float Pulse01 = 0.5f + 0.5f * FMath::Sin(T * 35.0f);
		UpdateBeamTransform(Thickness * (0.95f + 0.12f * Pulse01));

		const float Glow = 0.8f + 0.5f * Pulse01;
		if (BeamMID)
		{
			const FLinearColor C(BeamColor.R * Glow, BeamColor.G * Glow, BeamColor.B * Glow, 1.0f);
			BeamMID->SetVectorParameterValue(TEXT("Color"), C);
		}
		if (MidBeamMID)
		{
			const FLinearColor C(MidBeamColor.R * Glow, MidBeamColor.G * Glow, MidBeamColor.B * Glow, 1.0f);
			MidBeamMID->SetVectorParameterValue(TEXT("Color"), C);
		}
		if (CoreBeamMID)
		{
			const FLinearColor C(CoreBeamColor.R * Glow, CoreBeamColor.G * Glow, CoreBeamColor.B * Glow, 1.0f);
			CoreBeamMID->SetVectorParameterValue(TEXT("Color"), C);
		}
	}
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
	bCharging = false;
	bFiring = true;
	if (ChargeMesh)
	{
		ChargeMesh->SetVisibility(false);
	}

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
	bFiring = false;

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
