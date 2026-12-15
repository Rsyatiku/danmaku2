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
	Waiting,
	Finished
};

/** 小弾1個分の軽量データ */
USTRUCT()
struct FKagomePellet
{
	GENERATED_BODY()

	UPROPERTY() FVector Position = FVector::ZeroVector;
	UPROPERTY() FVector Velocity = FVector::ZeroVector;
	/** 拡散方向と速度（弾かれた瞬間に決定） */
	UPROPERTY() FVector ScatterDir = FVector::ZeroVector;
	UPROPERTY() float ScatterInitialSpeed = 0.0f;
	UPROPERTY() float ScatterConstantSpeed = 0.0f;
	UPROPERTY() int32 InstanceIndex = INDEX_NONE;
	/** 0=赤, 1=青, 2=緑 */
	UPROPERTY() int32 Family = 0;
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
 * 禁忌「カゴメカゴメ」モチーフ。
 * 3軸の平行線で籠目格子を織り、大玉との干渉で小弾をベクトル合成して弾き飛ばす。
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
	/** 展開角度の初期オフセット（度）。ウェーブごとに加算される */
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float NetAngleOffset = 0.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") int32 LineCount = 6;
	/** bExactTriangularLattice=false のときの平行線間隔 */
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float LineSpacing = 140.0f;
	/** 弾同士のピッチ。exact時は格子定数として使う */
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float PelletSpacing = 90.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float LineLength = 900.0f;
	/** true: 三角格子が正確になるよう LineSpacing = PelletSpacing * sqrt(3)/2 を使う */
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") bool bExactTriangularLattice = true;
	/** 網目維持中のごくゆっくりした外側ドリフト速度 */
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float NetDriftSpeed = 4.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float FormTime = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float HoldTime = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Net") float PelletRadius = 12.0f;

	// ==== 大玉 ====
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") int32 OrbCount = 7;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") float OrbSpeed = 1100.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") float OrbRadius = 45.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") bool bAimAtPlayer = true;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") float SpreadAngleDeg = 360.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") float OrbMaxRange = 2400.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Orb") float OrbPhaseDuration = 5.0f;

	// ==== 干渉・拡散 ====
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float InterferenceRadius = 80.0f;
	/** 法線（大玉→小弾）成分の重み */
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float PushOutward = 1.0f;
	/** 大玉の進行方向成分の重み */
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float PushForward = 0.6f;
	/** 弾き飛ばしの基準速度 */
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float PushStrength = 650.0f;
	/** 弾かれた直後の初速倍率 */
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float ScatterInitialSpeedMultiplier = 1.6f;
	/** 減衰後に落ち着く一定速度 */
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float ScatterConstantSpeed = 320.0f;
	/** 初速から一定速度へ落ち着くまでの時間 */
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float ScatterDecelTime = 0.6f;
	/** 拡散方向のランダム揺らぎ（±度） */
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float ScatterJitterDeg = 3.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float MaxScatterSpeed = 1400.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Interference") float PelletLifeAfterScatter = 4.0f;

	// ==== 波状サイクル ====
	UPROPERTY(EditAnywhere, Category = "Kagome|Wave") bool bLoopWaves = true;
	UPROPERTY(EditAnywhere, Category = "Kagome|Wave") float WaveInterval = 1.2f;
	/** 1ウェーブごとに加算する網目の角度 */
	UPROPERTY(EditAnywhere, Category = "Kagome|Wave") float WaveAngleStep = 15.0f;
	/** 0で無限ループ */
	UPROPERTY(EditAnywhere, Category = "Kagome|Wave") int32 MaxWaves = 3;

	// ==== ダメージ ====
	UPROPERTY(EditAnywhere, Category = "Kagome|Damage") float PelletDamage = 5.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Damage") float OrbDamage = 20.0f;
	UPROPERTY(EditAnywhere, Category = "Kagome|Damage") float PlayerHitRadius = 40.0f;

	/** ゲーム開始時に自動発動する */
	UPROPERTY(EditAnywhere, Category = "Kagome") bool bAutoStart = true;
	/** 自動発動までの遅延（秒） */
	UPROPERTY(EditAnywhere, Category = "Kagome") float AutoStartDelay = 1.0f;

protected:
	void BeginWave();
	void BuildNet();
	void StartOrbPhase();
	void UpdatePellets(float Dt);
	void UpdateOrbs(float Dt);
	void RebuildSpatialHash();
	void DamagePlayerIfInRange(const FVector& Pos, float Radius, float Damage);
	FVector GetPlayerLocation() const;
	FVector ToWorld(const FVector2D& P) const;
	FIntPoint ToCell(const FVector& P) const;
	float GetEffectiveLineSpacing() const;
	UInstancedStaticMeshComponent* GetPelletISM(int32 Family) const;
	int32 AddPelletInstance(int32 Family, const FVector& Pos, float Scale);
	void UpdatePelletInstance(const FKagomePellet& Pellet);

	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> PelletISM_Red;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> PelletISM_Blue;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> PelletISM_Green;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> OrbISM;

	TArray<FKagomePellet> Pellets;
	TArray<FKagomeOrb> Orbs;

	/** セル → 小弾インデックス（干渉判定用） */
	TMap<FIntPoint, TArray<int32>> SpatialHash;

	EKagomePhase Phase = EKagomePhase::Idle;
	float PhaseTime = 0.0f;
	float GridRebuildTimer = 0.0f;
	int32 WaveCount = 0;
	FVector Center = FVector::ZeroVector;
	FTimerHandle AutoStartTimer;
};
