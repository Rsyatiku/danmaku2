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

	// 予告: 細いビーム＋チャージ球（判定なし）
	bCharging = true;
	UpdateBeamTransform(FMath::Max(5.0f, Width * 0.08f));
	DamageBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (UMaterialInterface* BeamBase = BeamMesh->GetMaterial(0))
	{
		BeamMID = UMaterialInstanceDynamic::Create(BeamBase, this);
		if (BeamMID)
		{
			BeamMesh->SetMaterial(0, BeamMID);
			BeamMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.0f, 0.6f, 1.0f, 1.0f));
			BeamMID->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(0.0f, 0.6f, 1.0f, 1.0f));
		}
	}
	if (UMaterialInterface* ChargeBase = ChargeMesh->GetMaterial(0))
	{
		ChargeMID = UMaterialInstanceDynamic::Create(ChargeBase, this);
		if (ChargeMID)
		{
			ChargeMesh->SetMaterial(0, ChargeMID);
			ChargeMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.0f, 0.8f, 1.0f, 1.0f));
			ChargeMID->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(0.0f, 0.8f, 1.0f, 1.0f));
		}
	}

	SetLifeSpan(ChargeTime + FireTime + 1.0f);
	GetWorldTimerManager().SetTimer(ChargeTimer, this, &ADanmakuPlayerLaser::StartFiring, ChargeTime, false);

	UE_LOG(LogTemp, Log, TEXT("Player laser charging: charge %.2fs, fire %.2fs, total damage %.0f"), ChargeTime, FireTime, TotalDamage);
}

void ADanmakuPlayerLaser::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bCharging && ChargeMesh)
	{
		const float Pulse = 1.5f + 0.6f * FMath::Sin(GetWorld()->GetTimeSeconds() * 18.0f);
		ChargeMesh->SetRelativeScale3D(FVector(Pulse));
		ChargeMesh->AddLocalRotation(FRotator(0.0f, 180.0f * DeltaSeconds, 0.0f));
	}
}

void ADanmakuPlayerLaser::UpdateBeamTransform(float InWidth)
{
	const float HalfLength = Length * 0.5f;
	BeamMesh->SetRelativeLocation(FVector(HalfLength, 0.0f, 0.0f));
	BeamMesh->SetRelativeScale3D(FVector(Length / 100.0f, InWidth / 100.0f, InWidth / 100.0f));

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

	UpdateBeamTransform(Width);
	DamageBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	GetWorldTimerManager().SetTimer(FireTimer, this, &ADanmakuPlayerLaser::StopFiring, FireTime, false);
	// 最初の0.05秒後に開始し、3秒以内に12回（0.25秒間隔）のダメージ判定を行う
	GetWorldTimerManager().SetTimer(DamageTimer, this, &ADanmakuPlayerLaser::ApplyDamageTick, DamageInterval, true, 0.05f);

	UE_LOG(LogTemp, Log, TEXT("Player laser firing start"));
}

void ADanmakuPlayerLaser::StopFiring()
{
	GetWorldTimerManager().ClearTimer(DamageTimer);
	GetWorldTimerManager().ClearTimer(FireTimer);
	DamageBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeamMesh->SetVisibility(false);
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

		// 敵弾は消去
		if (Cast<ADanmakuBullet>(Actor))
		{
			Actor->Destroy();
			continue;
		}

		// 敵本体には合計ダメージを超えない範囲でダメージ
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

	// 敵弾のみ消去（プレイヤーのホーミング弾には影響しない）
	if (Cast<ADanmakuBullet>(OtherActor))
	{
		OtherActor->Destroy();
	}
}
