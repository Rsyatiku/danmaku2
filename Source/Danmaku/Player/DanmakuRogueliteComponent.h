#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DanmakuRogueliteComponent.generated.h"

class ADanmakuBoss;
class ADanmakuCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRogueliteRunEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCardSelectionsChanged);

/** カードのカテゴリー。 */
UENUM(BlueprintType)
enum class EDanmakuCardCategory : uint8
{
	Technique,
	Attack,
	Heal
};

/** カードの効果タイプ。 */
UENUM(BlueprintType)
enum class EDanmakuCardEffect : uint8
{
	SandevistanDuration,
	SandevistanCooldown,
	DashSpeed,
	SandevistanInvincibility,
	SandevistanEfficiency,
	NormalAttackDamage,
	FireRate,
	HomingStrength,
	BombDamage,
	BombCooldown,
	HealOnAcquire,
	MaxHP,
	Shield,
	AutoRecover,
	SafetyNet
};

/** カードの定義データ（効果処理とは分離して管理）。 */
USTRUCT(BlueprintType)
struct FDanmakuCardDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Card")
	FName CardID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Card")
	FString CardName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Card")
	EDanmakuCardCategory Category = EDanmakuCardCategory::Attack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Card")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Card")
	EDanmakuCardEffect Effect = EDanmakuCardEffect::NormalAttackDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Card")
	int32 MaxLevel = 5;

	/** Lv1〜Lv5 の効果値。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Card")
	TArray<float> EffectValues;

	/** 未対応カードは抽選対象から除外する。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Card")
	bool bDisabled = false;

	float GetEffectValue(int32 Level) const
	{
		return EffectValues.IsValidIndex(Level - 1) ? EffectValues[Level - 1] : 0.0f;
	}

	bool IsMaxLevel(int32 Level) const
	{
		return Level >= MaxLevel;
	}
};

/** 抽選で提示するカード1枚分の情報（UI表示用）。 */
USTRUCT(BlueprintType)
struct FDanmakuCardChoice
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Card")
	FName CardID;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Card")
	FString CardName;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Card")
	EDanmakuCardCategory Category = EDanmakuCardCategory::Attack;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Card")
	FString Description;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Card")
	int32 CurrentLevel = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Card")
	int32 NextLevel = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Card")
	float CurrentValue = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Card")
	float NextValue = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Card")
	bool bMaxLevel = false;
};

/**
 * ローグライト強化のリセット管理コンポーネント。
 *
 * カードによる強化はボス戦中のみ有効で、ボス撃破・プレイヤー敗北時に
 * すべて初期状態へ戻す。カードの中身（効果）は後から接続できるよう、
 * カードレベルと各種倍率・補正値だけを保持する。
 */
UCLASS(ClassGroup = (Danmaku), meta = (BlueprintSpawnableComponent))
class DANMAKU_API UDanmakuRogueliteComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDanmakuRogueliteComponent();

	// ==== 管理関数 ====

	/** 新しいボス戦開始時にカード情報と強化状態を初期化する。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite")
	void InitializeRogueliteRun();

	/** すべてのカードレベルと強化効果を基本値へ戻す。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite")
	void ResetRogueliteUpgrades();

	/** ボス撃破・敗北時にカードシステムを終了する。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite")
	void EndRogueliteRun();

	// ==== カード ====

	/** カードのレベルを設定する（効果はカード側から各種 Set 関数で反映）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite")
	void SetCardLevel(FName CardId, int32 Level);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite")
	void AddCardLevel(FName CardId, int32 Delta);

	UFUNCTION(BlueprintPure, Category = "Danmaku|Roguelite")
	int32 GetCardLevel(FName CardId) const;

	UFUNCTION(BlueprintPure, Category = "Danmaku|Roguelite")
	int32 GetTotalCardLevels() const;

	// ==== 強化値の設定（カード効果から呼ぶ） ====
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Modifiers")
	void SetNormalAttackMultiplier(float InMultiplier);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Modifiers")
	void SetBombMultiplier(float InMultiplier);

	/** 負値で基本値を使用。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Modifiers")
	void SetBombCooldownOverride(float InCooldown);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Modifiers")
	void SetSandevistanDurationOverride(float InDuration);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Modifiers")
	void SetSandevistanCooldownOverride(float InCooldown);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Modifiers")
	void SetMaxHPBonus(float InBonus);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Modifiers")
	void SetShield(float InShield, float InShieldMax);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Modifiers")
	void SetAutoRecover(bool bEnabled, float HealPerFiveSeconds);

	/** ダメージをシールドで吸収し、残りのダメージを返す。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite")
	float AbsorbDamage(float DamageAmount);

	// ==== カード定義・抽選 ====
	/** カード定義（初期値は15種。Details で編集可能）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Roguelite|Cards")
	TArray<FDanmakuCardDefinition> Cards;

	/** 1回のカード選択に必要な累計ダメージ。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Roguelite|Cards")
	float DamagePerSelection = 1000.0f;

	/** ボスへ与えた実ダメージの累計。 */
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Cards")
	float AccumulatedBossDamage = 0.0f;

	/** これまでに獲得した選択回数。 */
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Cards")
	int32 CardSelectionsGranted = 0;

	/** 未処理のカード選択回数。 */
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Cards")
	int32 PendingCardSelections = 0;

	/** 選択待ちが変化したときに通知する（UI接続用）。 */
	UPROPERTY(BlueprintAssignable, Category = "Danmaku|Roguelite|Cards")
	FOnCardSelectionsChanged OnCardSelectionsChanged;

	/** 抽選で候補を最大 Count 枚生成する。全カードが Lv5 なら空。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Cards")
	TArray<FDanmakuCardChoice> DrawCardChoices(int32 Count = 3);

	/** ボスへの実ダメージを累計し、1,000ごとに選択権を付与する。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Cards")
	void AddBossDamage(float Damage);

	/** 選択を1回処理済みにする（UIで選択したときに呼ぶ）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Cards")
	void ConsumePendingSelection();

	UFUNCTION(BlueprintPure, Category = "Danmaku|Roguelite|Cards")
	int32 GetPendingCardSelections() const { return PendingCardSelections; }

	UFUNCTION(BlueprintPure, Category = "Danmaku|Roguelite|Cards")
	int32 GetCardSelectionsGranted() const { return CardSelectionsGranted; }

	UFUNCTION(BlueprintPure, Category = "Danmaku|Roguelite|Cards")
	float GetAccumulatedBossDamage() const { return AccumulatedBossDamage; }

	/** 抽選可能なカードが残っているか。 */
	UFUNCTION(BlueprintPure, Category = "Danmaku|Roguelite|Cards")
	bool HasDrawableCards() const;

	/** カード選択処理を停止し UI を閉じるための状態。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite")
	void CloseCardSelection();

	UFUNCTION(BlueprintPure, Category = "Danmaku|Roguelite")
	bool IsRunActive() const { return bRunActive; }

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	bool bRunActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	bool bCardSelectionActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	TMap<FName, int32> CardLevels;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float NormalAttackMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float BombMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float BombCooldownOverride = -1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float SandevistanDurationOverride = -1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float SandevistanCooldownOverride = -1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float MaxHPBonus = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float Shield = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float ShieldMax = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	bool bAutoRecover = false;

	/** 5秒ごとの回復量（最大HPに対する割合）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float AutoRecoverPerFiveSeconds = 0.0f;

	// ==== カード効果で決まる派生値 ====
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float FireIntervalOverride = -1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float DashSpeedMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float HomingStrengthMultiplier = 1.0f;

	/** サンデヴィスタン終了後に追加される無敵時間（秒）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float SandevistanInvincibilityBonus = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	int32 SafetyNetLevel = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	bool bSafetyNetArmed = true;

	/** セーフティネットの残りクールタイム（秒）。 */
	UFUNCTION(BlueprintPure, Category = "Danmaku|Roguelite")
	float GetSafetyNetCooldownRemaining() const;

	/** 選択したカードを1枚取得する（レベル+1・選択権消費）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Cards")
	void ApplyCardChoice(FName CardID);

	/** カードレベルから全強化値を再計算してプレイヤーへ反映する。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite|Cards")
	void RecalculateCardEffects();

	/** ボス戦終了時に UI などへ通知する。 */
	UPROPERTY(BlueprintAssignable, Category = "Danmaku|Roguelite")
	FOnRogueliteRunEnded OnRunEnded;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** 基本ステータスをプレイヤーから取得する。 */
	void CaptureBaseStats();

	/** 15種のカード定義を作成する。 */
	void BuildDefaultCards();

	/** カード1枚分の表示情報を作る。 */
	FDanmakuCardChoice MakeCardChoice(const FDanmakuCardDefinition& Definition) const;

	/** 現在の強化値をプレイヤーへ反映する。 */
	void ApplyUpgrades();

	UFUNCTION()
	void HandleBossHealthChanged(float CurrentHealth, float MaxHealth);

	void BindBossEvents();
	void UnbindBossEvents();

	ADanmakuCharacter* GetPlayer() const;

	UPROPERTY()
	TWeakObjectPtr<ADanmakuBoss> BoundBoss;

	// 基本値（既存の基本仕様）
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Base")
	float BaseMaxHP = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Base")
	float BaseBombCooldown = 30.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Base")
	float BaseSandevistanDuration = 5.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Base")
	float BaseSandevistanCooldown = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Base")
	float BaseBulletDamage = 2.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Base")
	float BaseBombDamage = 500.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Base")
	float BaseFireInterval = 0.05f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Base")
	float BaseHomingStrength = 240.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite|Base")
	float BaseDashSpeed = 1000.0f;

	bool bBaseCaptured = false;

	/** 直前に観測したボスHP（実ダメージ差分の計算用）。 */
	float LastBossHP = -1.0f;

	/** セーフティネットのクールタイム値（Lvごと）。 */
	float SafetyNetCooldownValue = 0.0f;

	float SafetyNetReadyTime = 0.0f;

	/** ナノリジェネの5秒周期用。 */
	float RegenAccumulator = 0.0f;

	/** カード定義を検索する。 */
	const FDanmakuCardDefinition* FindCardDefinition(FName CardID) const;

	/** 取得時にだけ効く効果（即時回復・シールドなど）。 */
	void ApplyAcquireEffects(FName CardID, int32 Level);

	/** セーフティネットの発動判定。 */
	bool TryTriggerSafetyNet();

	void PlayCardVFX(const TCHAR* EffectId, const FLinearColor& Color);
};
