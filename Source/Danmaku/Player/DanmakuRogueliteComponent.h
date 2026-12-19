#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DanmakuRogueliteComponent.generated.h"

class ADanmakuBoss;
class ADanmakuCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRogueliteRunEnded);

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
	void SetAutoRecover(bool bEnabled, float HealPerSecond);

	/** ダメージをシールドで吸収し、残りのダメージを返す。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Roguelite")
	float AbsorbDamage(float DamageAmount);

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

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Roguelite")
	float AutoRecoverPerSecond = 0.0f;

	/** ボス戦終了時に UI などへ通知する。 */
	UPROPERTY(BlueprintAssignable, Category = "Danmaku|Roguelite")
	FOnRogueliteRunEnded OnRunEnded;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** 基本ステータスをプレイヤーから取得する。 */
	void CaptureBaseStats();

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

	bool bBaseCaptured = false;
};
