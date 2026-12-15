#pragma once

#include "CoreMinimal.h"
#include "Boss/Attacks/DanmakuAttackBase.h"
#include "DanmakuAttackFan.generated.h"

/**
 * 扇型弾幕。プレイヤー方向を中心に、指定角度・弾数で扇状に発射する。
 */
UCLASS(EditInlineNew, DefaultToInstanced, BlueprintType)
class DANMAKU_API UDanmakuAttackFan : public UDanmakuAttackBase
{
	GENERATED_BODY()

public:
	UDanmakuAttackFan();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Fan")
	int32 BulletCount = 14;

	/** 扇の全体角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Fan")
	float SpreadAngle = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Fan")
	float BulletSpeed = 1600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Fan")
	float Damage = 10.0f;

	virtual void ExecuteBurst() override;
	virtual FString GetAttackName() const override;
};
