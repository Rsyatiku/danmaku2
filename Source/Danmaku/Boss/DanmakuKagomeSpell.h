#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanmakuKagomeSpell.generated.h"

class UInstancedStaticMeshComponent;

UENUM(BlueprintType)
enum class EKagomePhase : uint8
{
	Idle,
	Forming,
	Holding,
	Orbs,
	Finished
};

/** 小弾1個分の軽量データ */
USTRUCT()
struct FKagomePellet
{
	GENERATED_BODY()

	UPROPERTY() FVector Position = FVector::ZeroVector;
	UPROPERTY() FVector Velocity = FVector::ZeroVector;
	UPROPERTY() int32 InstanceIndex = INDEX_NONE;
	UPROPERTY() float Age = 0.0f;
	UPROPERTY() bool bScattered = false;
	UPROPERTY() bool bAlive = true;
};

/** 大玉1個分のデータ */
USTRUCT()
struct FKagomeOrb
{
	GENERATED_BODY()

	UPROPERTY() FVector Position = FVector::ZeroVector;
	UPROPERTY() FVector Velocity = FVector::ZeroVector;
	UPROPERTY() int32 InstanceIndex = INDEX_NONE;
	UPROPERTY() bool bActive = true;
};

/**
 * 籠目（六芒星・三角格子）弾幕。
 * 網目を形成して維持した後、大玉を放射状に放ち、
 * 大玉と接触した小弾を画面全体へ吹き飛ばす。
 */
UCLASS(Blueprintable)
class DANMAKU_API ADanmakuKagomeSpell : public AActor
{
	GENERATED_BODY()

public:
	ADanmakuKagomeSpell();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "Kagome")
	void StartSpell();

	// ==== 網目 ====
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") int32 LineCount = 6;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float LineSpacing = 140.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float PelletSpacing = 70.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float LineLength = 900.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float NetAngleOffset = 0.0f;
	/** 網目維持中のごくゆっくりした外側ドリフト速度 */
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float NetDriftSpeed = 8.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float FormTime = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float HoldTime = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float PelletRadius = 12.0f;

	// ==== 大玉 ====
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") int32 OrbCount = 6;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") float OrbSpeed = 900.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") float OrbRadius = 45.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") bool bAimAtPlayer = true;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") float SpreadAngleDeg = 360.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") float OrbMaxRange = 2200.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") float OrbPhaseDuration = 6.0f;

	// ==== 干渉・拡散 ====
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float InterferenceRadius = 70.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float PushForward = 1.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float PushOutward = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float PushStrength = 700.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float MaxScatterSpeed = 1300.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float ScatterDrag = 0.15f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float PelletLifeAfterScatter = 4.0f;

	// ==== ダメージ ====
	UPROPERTY(EditAnywhere, Category = "Kagome|Damage") float PelletDamage = 5.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Damage") float OrbDamage = 20.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Damage") float PlayerHitRadius = 40.0f;

	/** ゲーム開始時に自動発動する */
	UPROPERTY(EditAnywhere, Category = "Kagome") bool bAutoStart = true;

	/** 自動発動までの遅延（秒） */
	UPROPERTY(EditAnywhere, Category = "Kagome") float AutoStartDelay = 1.0f;

protected:
	void BuildNet();
	void StartOrbPhase();
	void UpdatePellets(float Dt);
	void UpdateOrbs(float Dt);
	void RebuildSpatialHash();
	void DamagePlayerIfInRange(const FVector& Pos, float Radius, float Damage);
	FVector GetPlayerLocation() const;
	FVector ToWorld(const FVector2D& P) const;
	FIntPoint ToCell(const FVector& P) const;
	int32 AddPelletInstance(const FVector& Pos, float Scale);
	void UpdatePelletInstance(const FKagomePellet& Pellet);

	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> PelletISM;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> OrbISM;

	TArray<FKagomePellet> Pellets;
	TArray<FKagomeOrb> Orbs;

	/** セル → 小弾インデックス（干渉判定用） */
	TMap<FIntPoint, TArray<int32>> SpatialHash;

	EKagomePhase Phase = EKagomePhase::Idle;
	float PhaseTime = 0.0f;
	float GridRebuildTimer = 0.0f;
	FVector Center = FVector::ZeroVector;
	FTimerHandle AutoStartTimer;
};
