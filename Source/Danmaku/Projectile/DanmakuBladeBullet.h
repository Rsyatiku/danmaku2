#pragma once

#include "CoreMinimal.h"
#include "Projectile/DanmakuBullet.h"
#include "DanmakuBladeBullet.generated.h"

/**
 * 刃状弾。
 * ボスの周囲を円軌道で回転したあと、外側へ向かって直線的に発射される。
 * 回転中・発射後のどちらもプレイヤーとの当たり判定を持つ。
 */
UCLASS(Blueprintable)
class DANMAKU_API ADanmakuBladeBullet : public ADanmakuBullet
{
	GENERATED_BODY()

public:
	ADanmakuBladeBullet();

	/** 回転軌道を設定する。SpawnActor 直後に呼ぶ。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Blade")
	void InitBlade(AActor* InOrbitCenter, float InOrbitRadius, float InStartAngleDeg,
		float InOrbitSpeedDeg, float InOrbitDuration, float InLaunchSpeed, float InLaunchMaxRange);

	/** 軌道の中心（ボス）。無効になったら最後の位置を使う。 */
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Blade")
	TWeakObjectPtr<AActor> OrbitCenter;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Blade")
	bool bLaunched = false;

protected:
	virtual void Tick(float DeltaSeconds) override;

	/** 回転を終えて外側へ発射する。 */
	void Launch();

	FVector FallbackCenter = FVector::ZeroVector;
	float OrbitRadius = 320.0f;
	float OrbitAngle = 0.0f;
	float OrbitSpeed = 90.0f;
	float OrbitDuration = 2.5f;
	float LaunchSpeed = 420.0f;
	float LaunchMaxRange = 4000.0f;
	float Age = 0.0f;
};
