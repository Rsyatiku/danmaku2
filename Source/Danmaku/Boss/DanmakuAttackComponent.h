#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DanmakuAttackComponent.generated.h"

class ADanmakuBoss;
class UDanmakuAttackBase;

/**
 * ボスの攻撃を順番に実行・管理するコンポーネント。
 * 攻撃中は次の攻撃を開始しないため、攻撃が重複しない。
 * Attacks 配列に攻撃クラスのインスタンスを追加すれば拡張できる。
 */
UCLASS(ClassGroup = (Danmaku), meta = (BlueprintSpawnableComponent))
class DANMAKU_API UDanmakuAttackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDanmakuAttackComponent();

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

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Attack")
	void StartAttackLoop();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Attack")
	void StopAttackLoop();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Attack")
	void StartNextAttack();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Attack")
	ADanmakuBoss* GetBoss() const;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void FinishCurrentAttack();

	void EnsureDefaultAttacks();

	/** Weight に基づいて次に実行する攻撃のインデックスを選ぶ。 */
	int32 SelectNextAttackIndex() const;

	UPROPERTY()
	TObjectPtr<UDanmakuAttackBase> CurrentAttack;

	FTimerHandle AttackTimer;
	FTimerHandle WaitTimer;
};
