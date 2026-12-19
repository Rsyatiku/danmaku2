#pragma once

#include "CoreMinimal.h"
#include "Boss/Attacks/DanmakuAttackBase.h"
#include "DanmakuAttackPentagram.generated.h"

class ADanmakuBladeBullet;

/**
 * 第三形態の特殊攻撃「五芒星魔法陣弾幕」。
 *
 * 1. 刃状弾をボス周囲に円形配置し、回転させる。
 * 2. 刃状弾を全方位へ展開（各弾が外側へ発射）。
 * 3. 連続弾幕: 回転する複数方向へ刃状弾を連射し、時間とともに密度・速度を上げる。
 *
 * 魔法陣の表示・フェードは攻撃管理コンポーネント側が担当する。
 */
UCLASS(EditInlineNew, DefaultToInstanced, BlueprintType)
class DANMAKU_API UDanmakuAttackPentagram : public UDanmakuAttackBase
{
	GENERATED_BODY()

public:
	UDanmakuAttackPentagram();

	// ==== 刃状弾の配置・回転 ====
	/** 円形に配置する刃状弾の数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	int32 BladeBulletCount = 16;

	/** 回転軌道の半径。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	float BladeOrbitRadius = 320.0f;

	/** 回転速度（度/秒）。負で逆回転。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	float BladeRotationSpeed = 90.0f;

	/** true: 刃ごとに回転方向を交互に反転させる。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	bool bAlternateOrbitDirection = false;

	/** 回転してから発射されるまでの時間（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	float BladeOrbitDuration = 2.5f;

	/** 発射速度。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	float BladeLaunchSpeed = 420.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	float BladeMaxRange = 4200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	float BladeDamage = 10.0f;

	/** 刃状弾のクラス。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	TSubclassOf<ADanmakuBladeBullet> BladeBulletClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	FLinearColor BladeColor = FLinearColor(1.8f, 1.6f, 2.4f, 1.0f);

	/** 刃状弾の非等方スケール（細長い形状）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	FVector BladeScale = FVector(0.9f, 0.12f, 0.12f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Blade")
	float BladeCollisionRadius = 10.0f;

	// ==== 連続弾幕 ====
	/** 連続弾幕の開始時の方向数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Continuous")
	int32 ContinuousArmsStart = 3;

	/** 連続弾幕の終了時の方向数（密度が上がる）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Continuous")
	int32 ContinuousArmsEnd = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Continuous")
	float ContinuousSpeedStart = 400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Continuous")
	float ContinuousSpeedEnd = 650.0f;

	/** 1バーストごとの回転角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Continuous")
	float ContinuousRotationStep = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Continuous")
	float ContinuousDamage = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Continuous")
	float ContinuousMaxRange = 4200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Continuous")
	FLinearColor ContinuousColor = FLinearColor(1.2f, 0.9f, 2.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram|Continuous")
	FVector ContinuousScale = FVector(0.7f, 0.1f, 0.1f);

	/** 攻撃終了後に弾が飛びきるまでの余韻（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Pentagram")
	float TailTime = 1.2f;

	virtual void ExecuteBurst() override;
	virtual float GetDuration() const override;
	virtual FString GetAttackName() const override;

protected:
	void SpawnBlades();
	void FireContinuous(int32 StageIndex, int32 StageTotal);
};
