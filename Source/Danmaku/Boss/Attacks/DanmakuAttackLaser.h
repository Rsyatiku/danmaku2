#pragma once

#include "CoreMinimal.h"
#include "Boss/Attacks/DanmakuAttackBase.h"
#include "DanmakuAttackLaser.generated.h"

class ADanmakuLaser;

/**
 * レーザー攻撃。チャージ開始時にプレイヤー方向を固定し、レーザーActorを生成する。
 */
UCLASS(EditInlineNew, DefaultToInstanced, BlueprintType)
class DANMAKU_API UDanmakuAttackLaser : public UDanmakuAttackBase
{
	GENERATED_BODY()

public:
	UDanmakuAttackLaser();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float ChargeTime = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float FireTime = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float LaserLength = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float LaserThickness = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float Damage = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float DamageInterval = 0.5f;

	virtual void ExecuteBurst() override;
	virtual void EndAttack() override;
	virtual float GetDuration() const override;
	virtual FString GetAttackName() const override;

protected:
	TArray<TWeakObjectPtr<ADanmakuLaser>> ActiveLasers;
};
