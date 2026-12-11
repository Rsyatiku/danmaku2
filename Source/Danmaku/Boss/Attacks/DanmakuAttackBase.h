#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "DanmakuAttackBase.generated.h"

class ADanmakuBoss;

/**
 * ボス攻撃の基底クラス。
 * 発射間隔・連射回数・攻撃後待機を持ち、サブクラスが ExecuteBurst を実装する。
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, BlueprintType, Blueprintable)
class DANMAKU_API UDanmakuAttackBase : public UObject
{
	GENERATED_BODY()

public:
	/** 連射間隔（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	float Interval = 2.0f;

	/** 連射回数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	int32 BurstCount = 3;

	/** 攻撃終了後、次の攻撃までの待機時間（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	float PostWait = 1.5f;

	/** 攻撃選択の重み（相対値）。例: 0.3 / 0.3 / 0.4 で 30% / 30% / 40%。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	float Weight = 1.0f;

	virtual void BeginAttack(ADanmakuBoss* InBoss);
	virtual void EndAttack();
	virtual void ExecuteBurst();
	virtual float GetDuration() const;
	virtual FString GetAttackName() const;

protected:
	void FireBurst();

	UPROPERTY()
	TObjectPtr<ADanmakuBoss> Boss;

	FTimerHandle BurstTimer;
	int32 BurstsFired = 0;
};
