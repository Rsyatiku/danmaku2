#pragma once

#include "CoreMinimal.h"
#include "Projectile/DanmakuBullet.h"
#include "DanmakuLargeBullet.generated.h"

/**
 * 大型の黄色い弾。
 * 通常弾より大きい当たり判定と見た目を持つ（大型リング弾などで使用）。
 */
UCLASS(Blueprintable)
class DANMAKU_API ADanmakuLargeBullet : public ADanmakuBullet
{
	GENERATED_BODY()

public:
	ADanmakuLargeBullet();
};
