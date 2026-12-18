#pragma once

#include "CoreMinimal.h"
#include "Boss/Attacks/DanmakuAttackBase.h"
#include "DanmakuAttackSpiral.generated.h"

/**
 * 低速螺旋弾幕（スロースパイラル）。
 * 発射ごとに角度を少しずつ回転させ、同じ方向数の弾を連続発射する。
 * 弾速を遅く、発射間隔を短くすることで螺旋の線が見える。
 */
UCLASS(EditInlineNew, DefaultToInstanced, BlueprintType)
class DANMAKU_API UDanmakuAttackSpiral : public UDanmakuAttackBase
{
	GENERATED_BODY()

public:
	UDanmakuAttackSpiral();

	/** 同時発射する方向数（6なら60度間隔）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Spiral")
	int32 Directions = 6;

	/** 弾速（Unreal単位/秒）。低速ほど隙間が見やすい。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Spiral")
	float BulletSpeed = 1600.0f;

	/** 1回の発射で加算する回転角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Spiral")
	float RotationStep = 4.0f;

	/** 螺旋の初期角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Spiral")
	float AngleOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Spiral")
	float Damage = 5.0f;

	/** 弾の最大飛距離。画面外に出た弾を破棄するために使う。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Spiral")
	float BulletMaxRange = 1000.0f;

	virtual void BeginAttack(ADanmakuBoss* InBoss) override;
	virtual void ExecuteBurst() override;
	virtual FString GetAttackName() const override;

protected:
	/** 現在の螺旋の基準角度（度）。 */
	float CurrentAngle = 0.0f;
};
