#include "Player/DanmakuPlayerLaser.h"

#include "Boss/DanmakuBoss.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Projectile/DanmakuBullet.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ADanmakuPlayerLaser::ADanmakuPlayerLaser()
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

	// 加算合成の発光マテリアル（Color パラメータ）
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMaterial(
		TEXT("/Game/Danmaku/Materials/M_GlowAdditive.M_GlowAdditive"));
	if (GlowMaterial.Succeeded())
	{
		BeamMesh->SetMaterial(0, GlowMaterial.Object);
	}

	OuterBeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OuterBeamMesh"));
	OuterBeamMesh->SetupAttachment(Root);
	OuterBeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OuterBeamMesh->SetGenerateOverlapEvents(false);
	if (CubeMesh.Succeeded())
	{
		OuterBeamMesh->SetStaticMesh(CubeMesh.Object);
	}
	if (GlowMaterial.Succeeded())
	{
		OuterBeamMesh->SetMaterial(0, GlowMaterial.Object);
	}

	ChargeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChargeMesh"));
	ChargeMesh->SetupAttachment(Root);
	ChargeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ChargeMesh->SetGenerateOverlapEvents(false);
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
	DamageBox->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	DamageBox->SetGenerateOverlapEvents(true);
	DamageBox->OnComponentBeginOverlap.AddDynamic(this, &ADanmakuPlayerLaser::OnBoxBeginOverlap);
}

void ADanmakuPlayerLaser::InitPlayerLaser(float InChargeTime, float InFireTime, float InLength, float InWidth,
	float InTotalDamage, float InDamageInterval, AActor* InInstigator)
{
	ChargeTime = FMath::Max(0.0f, InChargeTime);
	FireTime = FMath::Max(0.1f, InFireTime);
	Length = FMath::Max(100.0f, InLength);
	Width = FMath::Max(10.0f, InWidth);
	TotalDamage = FMath::Max(0.0f, InTotalDamage);
	DamageInterval = FMath::Max(0.05f, InDamageInterval);
	SetOwner(InInstigator);
}

void ADanmakuPlayerLaser::BeginPlay()
{
	Super::BeginPlay();

	RemainingDamage = TotalDamage;
	const float TickCount = FMath::Max(1.0f, FireTime / DamageInterval);
	DamagePerTick = TotalDamage / TickCount;

	// 莠亥相: 邏ｰ縺・ン繝ｼ繝・九メ繝｣繝ｼ繧ｸ逅・ｼ亥愛螳壹↑縺暦ｼ・
	bCharging = true;
	UpdateBeamTransform(FMath::Max(8.0f, Width * 0.12f));
	DamageBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	auto SetupBeamMaterial = [this](UStaticMeshComponent* Mesh, TObjectPtr<UMaterialInstanceDynamic>& OutMID, const FLinearColor& InitColor)
	{
		if (!Mesh) return;
		UMaterialInterface* Base = Mesh->GetMaterial(0);
		if (!Base)
		{
			Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
			if (Base) { Mesh->SetMaterial(0, Base); }
		}
		if (!Base) return;
		OutMID = UMaterialInstanceDynamic::Create(Base, this);
		if (!OutMID) return;
		const int32 MatCount = FMath::Max(1, Mesh->GetNumMaterials());
		for (int32 i = 0; i < MatCount; ++i) { Mesh->SetMaterial(i, OutMID); }
		OutMID->SetVectorParameterValue(TEXT("Color"), InitColor);
		OutMID->SetVectorParameterValue(TEXT("BaseColor"), InitColor);
		OutMID->SetVectorParameterValue(TEXT("EmissiveColor"), InitColor);
	};

	SetupBeamMaterial(BeamMesh, BeamMID, FLinearColor(0.6f, 3.0f, 5.0f, 1.0f));
	SetupBeamMaterial(OuterBeamMesh, OuterBeamMID, FLinearColor(0.1f, 1.2f, 3.5f, 1.0f));
	SetupBeamMaterial(ChargeMesh, ChargeMID, FLinearColor(0.4f, 2.5f, 5.0f, 1.0f));

	SetLifeSpan(ChargeTime + FireTime + 1.0f);
	GetWorldTimerManager().SetTimer(ChargeTimer, this, &ADanmakuPlayerLaser::StartFiring, ChargeTime, false);

	UE_LOG(LogTemp, Log, TEXT("Player laser charging: charge %.2fs, fire %.2fs, total damage %.0f"), ChargeTime, FireTime, TotalDamage);
}

void ADanmakuPlayerLaser::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	if (bCharging && ChargeMesh)
	{
		// 繝√Ε繝ｼ繧ｸ荳ｭ: 螟ｧ縺阪￥閼亥虚・句屓霆｢縺励※貅懊ａ繧呈ｴｾ謇九↓隕九○繧具ｼ郁匯濶ｲ・・
		const float Pulse = 2.2f + 1.0f * FMath::Sin(T * 22.0f);
		ChargeMesh->SetRelativeScale3D(FVector(Pulse));
		ChargeMesh->AddLocalRotation(FRotator(0.0f, 360.0f * DeltaSeconds, 90.0f * DeltaSeconds));

		// 繝√Ε繝ｼ繧ｸ縺ｫ蜷医ｏ縺帙※莠亥相繝薙・繝繧ょｰ代＠閼亥虚
		const float PreviewWidth = FMath::Max(8.0f, Width * (0.10f + 0.04f * (0.5f + 0.5f * FMath::Sin(T * 18.0f))));
		UpdateBeamTransform(PreviewWidth);

		const float Hue = FMath::Fmod(T * 260.0f, 360.0f);
		const FLinearColor Rainbow = FLinearColor(Hue / 360.0f, 0.9f, 1.0f).HSVToLinearRGB();
		const float Glow = 2.5f + 2.0f * (0.5f + 0.5f * FMath::Sin(T * 18.0f));
		const FLinearColor C(Rainbow.R * Glow, Rainbow.G * Glow, Rainbow.B * Glow, 1.0f);
		if (ChargeMID)
		{
			ChargeMID->SetVectorParameterValue(TEXT("Color"), C);
			ChargeMID->SetVectorParameterValue(TEXT("BaseColor"), C);
			ChargeMID->SetVectorParameterValue(TEXT("EmissiveColor"), C);
		}
		if (BeamMID)
		{
			const FLinearColor BeamC(Rainbow.R * Glow * 0.6f, Rainbow.G * Glow * 0.6f, Rainbow.B * Glow * 0.6f, 1.0f);
			BeamMID->SetVectorParameterValue(TEXT("Color"), BeamC);
			BeamMID->SetVectorParameterValue(TEXT("BaseColor"), BeamC);
			BeamMID->SetVectorParameterValue(TEXT("EmissiveColor"), BeamC);
		}
		if (OuterBeamMID)
		{
			const FLinearColor OuterC(Rainbow.R * Glow * 0.4f, Rainbow.G * Glow * 0.4f, Rainbow.B * Glow * 0.4f, 1.0f);
			OuterBeamMID->SetVectorParameterValue(TEXT("Color"), OuterC);
			OuterBeamMID->SetVectorParameterValue(TEXT("BaseColor"), OuterC);
			OuterBeamMID->SetVectorParameterValue(TEXT("EmissiveColor"), OuterC);
		}
	}
	else if (!bCharging && BeamMesh && BeamMesh->IsVisible())
	{
		// 逋ｺ蟆・ｸｭ: 繧ｳ繧｢・句､門・繧ｰ繝ｭ繝ｼ繧定ц蜍輔＆縺帙※豢ｾ謇九↓縺吶ｋ・郁匯濶ｲ縺ｫ逋ｺ蜈会ｼ・
		FireElapsed += DeltaSeconds;
		const float Pulse01 = 0.5f + 0.5f * FMath::Sin(T * 35.0f);
		const float PulseFast = 0.5f + 0.5f * FMath::Sin(T * 55.0f);
		const float CoreWidth = Width * (0.95f + 0.12f * Pulse01);
		const float OuterWidth = Width * (1.45f + 0.25f * PulseFast);

		UpdateBeamTransform(CoreWidth);
		if (OuterBeamMesh)
		{
			const float HalfLength = Length * 0.5f;
			OuterBeamMesh->SetRelativeLocation(FVector(HalfLength, 0.0f, 0.0f));
			OuterBeamMesh->SetRelativeScale3D(FVector(Length / 100.0f, OuterWidth / 100.0f, OuterWidth / 100.0f));
		}

		// 陌ｹ濶ｲ繧ｵ繧､繧ｯ繝ｫ・医さ繧｢縺ｨ螟門・縺ｧ菴咲嶌繧偵★繧峨☆・・
		const float HueCore = FMath::Fmod(T * 220.0f, 360.0f);
		const float HueOuter = FMath::Fmod(T * 220.0f + 60.0f, 360.0f);
		const FLinearColor RainbowCore = FLinearColor(HueCore / 360.0f, 0.85f, 1.0f).HSVToLinearRGB();
		const FLinearColor RainbowOuter = FLinearColor(HueOuter / 360.0f, 1.0f, 1.0f).HSVToLinearRGB();

		if (BeamMID)
		{
			const float Glow = 3.0f + 3.0f * Pulse01;
			const FLinearColor C(RainbowCore.R * Glow, RainbowCore.G * Glow, RainbowCore.B * Glow, 1.0f);
			BeamMID->SetVectorParameterValue(TEXT("Color"), C);
			BeamMID->SetVectorParameterValue(TEXT("BaseColor"), C);
			BeamMID->SetVectorParameterValue(TEXT("EmissiveColor"), C);
		}
		if (OuterBeamMID)
		{
			const float Glow = 1.8f + 2.2f * PulseFast;
			const FLinearColor C(RainbowOuter.R * Glow, RainbowOuter.G * Glow, RainbowOuter.B * Glow, 1.0f);
			OuterBeamMID->SetVectorParameterValue(TEXT("Color"), C);
			OuterBeamMID->SetVectorParameterValue(TEXT("BaseColor"), C);
			OuterBeamMID->SetVectorParameterValue(TEXT("EmissiveColor"), C);
		}
	}
}

void ADanmakuPlayerLaser::UpdateBeamTransform(float InWidth)
{
	const float HalfLength = Length * 0.5f;
	BeamMesh->SetRelativeLocation(FVector(HalfLength, 0.0f, 0.0f));
	BeamMesh->SetRelativeScale3D(FVector(Length / 100.0f, InWidth / 100.0f, InWidth / 100.0f));

	if (OuterBeamMesh)
	{
		OuterBeamMesh->SetRelativeLocation(FVector(HalfLength, 0.0f, 0.0f));
		// 螟門・縺ｯ繧ｳ繧｢繧医ｊ蟆代＠螟ｪ縺・
		OuterBeamMesh->SetRelativeScale3D(FVector(Length / 100.0f, (InWidth * 1.5f) / 100.0f, (InWidth * 1.5f) / 100.0f));
	}

	DamageBox->SetRelativeLocation(FVector(HalfLength, 0.0f, 0.0f));
	DamageBox->SetBoxExtent(FVector(HalfLength, Width * 0.5f, Width * 0.5f));
}

void ADanmakuPlayerLaser::StartFiring()
{
	bCharging = false;
	if (ChargeMesh)
	{
		ChargeMesh->SetVisibility(false);
	}
	if (OuterBeamMesh)
	{
		OuterBeamMesh->SetVisibility(true);
	}

	FireElapsed = 0.0f;
	UpdateBeamTransform(Width);
	DamageBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	GetWorldTimerManager().SetTimer(FireTimer, this, &ADanmakuPlayerLaser::StopFiring, FireTime, false);
	// 譛蛻昴・0.05遘貞ｾ後↓髢句ｧ九＠縲・遘剃ｻ･蜀・↓12蝗橸ｼ・.25遘帝俣髫費ｼ峨・繝繝｡繝ｼ繧ｸ蛻､螳壹ｒ陦後≧
	GetWorldTimerManager().SetTimer(DamageTimer, this, &ADanmakuPlayerLaser::ApplyDamageTick, DamageInterval, true, 0.05f);

	UE_LOG(LogTemp, Log, TEXT("Player laser firing start"));
}

void ADanmakuPlayerLaser::StopFiring()
{
	GetWorldTimerManager().ClearTimer(DamageTimer);
	GetWorldTimerManager().ClearTimer(FireTimer);
	DamageBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeamMesh->SetVisibility(false);
	if (OuterBeamMesh)
	{
		OuterBeamMesh->SetVisibility(false);
	}
	if (ChargeMesh)
	{
		ChargeMesh->SetVisibility(false);
	}

	UE_LOG(LogTemp, Log, TEXT("Player laser firing end (remaining damage %.1f)"), RemainingDamage);
	Destroy();
}

void ADanmakuPlayerLaser::ApplyDamageTick()
{
	if (!DamageBox || RemainingDamage <= 0.0f)
	{
		return;
	}

	TArray<AActor*> OverlappingActors;
	DamageBox->GetOverlappingActors(OverlappingActors);

	for (AActor* Actor : OverlappingActors)
	{
		if (!IsValid(Actor))
		{
			continue;
		}

		// 謨ｵ蠑ｾ縺ｯ豸亥悉
		if (Cast<ADanmakuBullet>(Actor))
		{
			Actor->Destroy();
			continue;
		}

		// 謨ｵ譛ｬ菴薙↓縺ｯ蜷郁ｨ医ム繝｡繝ｼ繧ｸ繧定ｶ・∴縺ｪ縺・ｯ・峇縺ｧ繝繝｡繝ｼ繧ｸ
		if (ADanmakuBoss* Boss = Cast<ADanmakuBoss>(Actor))
		{
			if (Boss->IsDefeated() || RemainingDamage <= 0.0f)
			{
				continue;
			}
			const float DamageToApply = FMath::Min(DamagePerTick, RemainingDamage);
			UGameplayStatics::ApplyDamage(Boss, DamageToApply, nullptr, this, UDamageType::StaticClass());
			RemainingDamage = FMath::Max(0.0f, RemainingDamage - DamageToApply);
		}
	}
}

void ADanmakuPlayerLaser::OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor)
	{
		return;
	}

	// 謨ｵ蠑ｾ縺ｮ縺ｿ豸亥悉・医・繝ｬ繧､繝､繝ｼ縺ｮ繝帙・繝溘Φ繧ｰ蠑ｾ縺ｫ縺ｯ蠖ｱ髻ｿ縺励↑縺・ｼ・
	if (Cast<ADanmakuBullet>(OtherActor))
	{
		OtherActor->Destroy();
	}
}


