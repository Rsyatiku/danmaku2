#pragma once

#include "CoreMinimal.h"
#include "Projectile/DanmakuBullet.h"
#include "DanmakuCurvedBullet.generated.h"

/**
 * 進行方向が時間とともに曲がる弾（湾曲型弾幕用）。
 * 旋回方向を周期的に反転させて S 字・円弧を描く。
 * MaxRange を設定して生成すること（画面外破棄の Tick が有効になる）。
 */
UCLASS(Blueprintable)
class DANMAKU_API ADanmakuCurvedBullet : public ADanmakuBullet
{
	GENERATED_BODY()

public:
	ADanmakuCurvedBullet();

	/** 旋回速度（度/秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Curved")
	float TurnRate = 55.0f;

	/** 旋回方向を反転する周期（秒）。0 で反転しない。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Curved")
	float TurnPeriod = 0.8f;

	/** 最初の旋回方向（+1 / -1）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Curved")
	float TurnDirection = 1.0f;

	/** 旋回を始めるまでの時間（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Curved")
	float TurnDelay = 0.12f;

protected:
	virtual void Tick(float DeltaSeconds) override;

	float Age = 0.0f;
};
