#pragma once

#include "CoreMinimal.h"
#include "Boss/Attacks/DanmakuAttackBase.h"
#include "DanmakuAttackCircle.generated.h"

/**
 * 円形弾幕。ボスを中心に360度を等間隔で発射する。
 */
UCLASS(EditInlineNew, DefaultToInstanced, BlueprintType)
class DANMAKU_API UDanmakuAttackCircle : public UDanmakuAttackBase
{
	GENERATED_BODY()

public:
	UDanmakuAttackCircle();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Circle")
	int32 BulletCount = 32;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Circle")
	float BulletSpeed = 1200.0f;

	/** 発射角度のオフセット（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Circle")
	float AngleOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Circle")
	float Damage = 10.0f;

	virtual void ExecuteBurst() override;
	virtual FString GetAttackName() const override;
};
