#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DanmakuAttackComponent.generated.h"

class ADanmakuBoss;
class ADanmakuMagicCircle;
class UDanmakuAttackBase;

/** 形態ごとの攻撃モード。 */
UENUM(BlueprintType)
enum class EDanmakuAttackMode : uint8
{
	NormalAttack,
	OpeningSpecialAttack,
	EnhancedSpecialAttack
};

/** 弾幕スケジュールの1項目。 */
USTRUCT(BlueprintType)
struct FDanmakuScheduleEntry
{
	GENERATED_BODY()

	/** 実行する攻撃のテンプレート。実行時に複製されるので同じテンプレートを複数回使える。 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Schedule")
	TObjectPtr<UDanmakuAttackBase> AttackTemplate = nullptr;

	/** 段階開始から攻撃を開始するまでの時間（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Schedule")
	float StartTime = 0.0f;

	/** 繰り返し間隔（秒）。0 以下で繰り返さない。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Schedule")
	float RepeatInterval = 0.0f;

	/** 実行回数（RepeatInterval が 0 のときは無視）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Schedule")
	int32 RepeatCount = 1;
};

/** HP段階ごとの弾幕設定。 */
USTRUCT(BlueprintType)
struct FDanmakuPhaseConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	FString PhaseName = TEXT("Phase");

	/** このHP割合以下になったらこの段階へ移行（配列は降順推奨）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	float EnterAtHPPercent = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	TArray<FDanmakuScheduleEntry> Schedule;

	/** スケジュール1周の長さ（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	float CycleDuration = 9.0f;

	/** 1周後の休止時間（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	float RestTime = 3.0f;

	/** 段階開始時に特殊攻撃シーケンスを再生してから通常スケジュールへ移る。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	bool bSpecialSequence = false;

	/** 特殊攻撃を実行する最大回数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	int32 MaxSpecialAttackCount = 2;

	/** 特殊攻撃のテンプレート（回数分繰り返し使用）。 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Phase")
	TArray<TObjectPtr<UDanmakuAttackBase>> SpecialAttackTemplates;

	/** 魔法陣表示から1回目の攻撃開始までのチャージ時間（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	float SpecialAttackDelay = 1.2f;

	/** 1回目終了から2回目開始までの待機（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	float SpecialAttackInterval = 0.8f;

	/** 魔法陣クラスの上書き（未設定ならコンポーネント既定）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	TSubclassOf<ADanmakuMagicCircle> MagicCircleClassOverride;

	/** 特殊攻撃シーケンス終了から通常攻撃開始までの待ち（魔法陣フェード用・秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	float SpecialSequenceEndDelay = 1.0f;

	/** 魔法陣のフェードアウト時間（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	float MagicCircleFadeOutDuration = 0.8f;

	// ==== 強化必殺技ループ（開幕攻撃終了後に使用） ====
	/** 開幕攻撃終了後、通常攻撃の代わりに強化必殺技を繰り返す。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Enhanced")
	bool bUseEnhancedLoop = true;

	/** 強化必殺技のスケジュール（通常攻撃は含めない）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Enhanced")
	TArray<FDanmakuScheduleEntry> EnhancedSchedule;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Enhanced")
	float EnhancedCycleDuration = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Enhanced")
	float EnhancedRestTime = 0.5f;

	/** 魔法陣の回転速度倍率（開幕演出用）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Enhanced")
	float MagicCircleRotationScale = 1.0f;
};

/**
 * ボスの攻撃を管理するコンポーネント。
 *
 * 2つのモードを持つ:
 *  - ランダム攻撃ループ（従来動作）: Attacks から重み付きで1つずつ実行。
 *  - HP段階システム（bUsePhaseSystem）: ボスHPに応じて4段階に切り替え、
 *    段階ごとのスケジュールに沿って複数の攻撃を同時実行する。
 *
 * スケジュール内の攻撃は実行時に複製されるため、同じテンプレートを
 * 複数回・同時に使っても内部状態が衝突しない。
 */
UCLASS(ClassGroup = (Danmaku), meta = (BlueprintSpawnableComponent))
class DANMAKU_API UDanmakuAttackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDanmakuAttackComponent();

	// ==== 従来のランダム攻撃ループ ====
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Attack")
	TArray<TObjectPtr<UDanmakuAttackBase>> Attacks;

	/** ゲーム開始から最初の攻撃までの待機時間。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	float InitialDelay = 2.0f;

	/** 攻撃をループするか。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	bool bLoop = true;

	/** BeginPlay で自動的に攻撃を開始するか。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	bool bAutoStart = true;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Attack")
	int32 CurrentAttackIndex = -1;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Attack")
	bool bAttacking = false;

	// ==== HP段階システム ====
	/** true なら Attacks のランダムループの代わりに HP 段階スケジュールを実行する。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	bool bUsePhaseSystem = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	TArray<FDanmakuPhaseConfig> Phases;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Phase")
	int32 CurrentPhaseIndex = -1;

	/** 段階移行時に敵弾・レーザーを消去する。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	bool bClearBulletsOnPhaseChange = true;

	/** 段階移行時の演出待ち時間（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	float PhaseTransitionPause = 1.5f;

	/** デバッグ情報を画面に表示する（開発用）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Debug")
	bool bShowDebug = false;

	// ==== スケジュールで使う攻撃テンプレート（Details で調整可能） ====
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> GridTemplate;

	/** 横20列の格子（第二形態以降で使用）。 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> GridWideTemplate;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> DiagonalTemplate;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> FanTemplate;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> CircleTemplate;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> LargeRingTemplate;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> LaserTemplate;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> SpiralTemplate;

	/** 第二形態の特殊攻撃（螺旋＋湾曲）。 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> SpecialSpiralTemplate;

	/** 第三形態の特殊攻撃（五芒星魔法陣）。 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> PentagramTemplate;

	/** 最終形態の特殊攻撃（大規模複合弾幕）。 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> FinalAttackTemplate;

	// ==== 強化必殺技テンプレート ====
	/** 第二形態の強化螺旋（回転方向反転・高密度）。 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> EnhancedSpiralTemplate;

	/** 第三形態の強化五芒星（刃数増加・回転方向交互）。 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> EnhancedPentagramTemplate;

	/** 最終形態の強化複合（複数レーザー・短間隔）。 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Danmaku|Templates")
	TObjectPtr<UDanmakuAttackBase> EnhancedFinalTemplate;

	/** 特殊攻撃のチャージ演出に使う魔法陣クラス。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Phase")
	TSubclassOf<ADanmakuMagicCircle> MagicCircleClass;

	/** 現在の特殊攻撃の実行回数（シーケンス終了ごとに加算）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Phase")
	int32 SpecialAttackCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Phase")
	bool bSpecialSequenceActive = false;

	// ==== 第三形態の管理状態 ====
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Phase")
	bool bHasStartedSecondPhase = false;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Phase")
	bool bHasStartedThirdPhase = false;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Phase")
	bool bIsThirdPhaseSpecialActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Phase")
	bool bHasFinishedThirdPhaseSpecial = false;

	// ==== 最終形態の管理状態 ====
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Phase")
	bool bHasStartedFinalPhase = false;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Phase")
	bool bIsFinalSpecialActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Phase")
	bool bHasFinishedFinalSpecial = false;

	/** 現在の攻撃モード（通常 / 開幕必殺 / 強化必殺）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Phase")
	EDanmakuAttackMode CurrentAttackMode = EDanmakuAttackMode::NormalAttack;

	// ==== API ====
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Attack")
	void StartAttackLoop();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Attack")
	void StopAttackLoop();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Attack")
	void StartNextAttack();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Phase")
	void StartPhaseSystem();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Phase")
	void StopPhaseSystem();

	/** 指定段階へ移行する（デバッグ・強制演出用）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Phase")
	void TransitionToPhase(int32 NewPhaseIndex, bool bForce = false);

	/** 攻撃テンプレートを1回だけ実行する。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Phase")
	void TriggerAttackTemplate(UDanmakuAttackBase* AttackTemplate);

	UFUNCTION(BlueprintPure, Category = "Danmaku|Phase")
	FString GetCurrentPhaseName() const;

	UFUNCTION(BlueprintPure, Category = "Danmaku|Attack")
	int32 GetActiveAttackCount() const { return ActiveAttacks.Num(); }

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Attack")
	ADanmakuBoss* GetBoss() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION()
	void FinishCurrentAttack();

	UFUNCTION()
	void HandleBossHealthChanged(float CurrentHealth, float MaxHealth);

	/** 段階のスケジュールを（再）開始する。 */
	UFUNCTION()
	void StartCurrentPhaseSchedule();

	/** 1周終了後にスケジュールを繰り返す。 */
	UFUNCTION()
	void RepeatPhaseSchedule();

	/** 特殊攻撃シーケンスを開始する（魔法陣の表示を含む）。 */
	UFUNCTION()
	void StartSpecialSequence();

	/** 特殊攻撃を1回実行する。 */
	UFUNCTION()
	void StartSpecialAttack();

	/** 特殊攻撃1回の終了処理。回数を加算して次を判定する。 */
	UFUNCTION()
	void FinishSpecialAttack();

	void EnsureDefaultAttacks();
	void EnsureDefaultPhases();

	/** HP割合から現在の段階インデックスを求める。 */
	int32 EvaluatePhaseIndex(float HPPercent) const;

	void ClearPhaseTimers();
	void StartManagedAttack(UDanmakuAttackBase* Attack);
	void FinishManagedAttack(UDanmakuAttackBase* Attack);
	void StopAllManagedAttacks();
	void StopSpecialSequence();
	void NotifyPhaseChanged();

	/** 重み付きで次に実行する攻撃のインデックスを選ぶ。 */
	int32 SelectNextAttackIndex() const;

	UPROPERTY()
	TObjectPtr<UDanmakuAttackBase> CurrentAttack;

	/** 実行中の攻撃（複数同時実行可）。 */
	UPROPERTY()
	TArray<TObjectPtr<UDanmakuAttackBase>> ActiveAttacks;

	/** スケジュール済み・実行中の複製攻撃（GC防止）。 */
	UPROPERTY()
	TArray<TObjectPtr<UDanmakuAttackBase>> ManagedAttacks;

	/** 実行中の特殊攻撃。 */
	UPROPERTY()
	TObjectPtr<UDanmakuAttackBase> ActiveSpecialAttack;

	/** 表示中の魔法陣。 */
	UPROPERTY()
	TObjectPtr<ADanmakuMagicCircle> ActiveMagicCircle;

	FTimerHandle AttackTimer;
	FTimerHandle WaitTimer;
	FTimerHandle CycleTimer;
	FTimerHandle PhasePauseTimer;
	FTimerHandle SpecialTimer;

	TArray<FTimerHandle> ScheduleTimers;
	TMap<UDanmakuAttackBase*, FTimerHandle> ActiveAttackTimers;

	bool bPhaseSystemActive = false;
	float DebugAccum = 0.0f;

	/** 現在の周回が強化必殺技ループか。 */
	bool bRunningEnhancedLoop = false;
};
