#pragma once

#include "CoreMinimal.h"
#include "Boss/Attacks/DanmakuAttackBase.h"
#include "DanmakuAttackLargeRing.generated.h"

/**
 * 大型リング弾。
 * 黄色い大型弾をリング状（または扇状）に放射し、発射ごとに角度を回転させる。
 */
UCLASS(EditInlineNew, DefaultToInstanced, BlueprintType)
class DANMAKU_API UDanmakuAttackLargeRing : public UDanmakuAttackBase
{
	GENERATED_BODY()

public:
	UDanmakuAttackLargeRing();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|LargeRing")
	int32 BulletCount = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|LargeRing")
	float SpreadAngle = 360.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|LargeRing")
	float BulletSpeed = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|LargeRing")
	float Damage = 15.0f;

	/** true: プレイヤー方向を基準に放射。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|LargeRing")
	bool bAimAtPlayer = true;

	/** 基準角度（AimAtPlayer が無効のとき、または加算オフセット）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|LargeRing")
	float AngleOffset = 0.0f;

	/** 発射ごとに回転させる角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|LargeRing")
	float RotationStep = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|LargeRing")
	float BulletMaxRange = 2600.0f;

	virtual void ExecuteBurst() override;
	virtual FString GetAttackName() const override;
};
