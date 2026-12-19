#pragma once

#include "CoreMinimal.h"
#include "Boss/Attacks/DanmakuAttackBase.h"
#include "DanmakuAttackSpecialSpiral.generated.h"

class ADanmakuCurvedBullet;

/**
 * 第二形態の特殊攻撃。
 * 前半: 360度へ螺旋状に針状弾を連射（赤・白・青紫）。
 * 後半: 進行方向が徐々に曲がる湾曲弾を扇状に発射。
 *
 * BurstCount のうち SpiralRatio の割合が螺旋、残りが湾曲になる。
 */
UCLASS(EditInlineNew, DefaultToInstanced, BlueprintType)
class DANMAKU_API UDanmakuAttackSpecialSpiral : public UDanmakuAttackBase
{
	GENERATED_BODY()

public:
	UDanmakuAttackSpecialSpiral();

	// ==== 螺旋 ====
	/** 同時に出す螺旋の腕数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	int32 SpiralArms = 5;

	/** 1バーストごとに螺旋全体が回る角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	float SpiralRotationStep = 6.0f;

	/** 腕ごとの回転速度差（1腕あたりの倍率差）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	float ArmSpeedVariation = 0.08f;

	/** 螺旋の初期角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	float AngleOffset = 0.0f;

	/** true: 一定バーストごとに螺旋の回転方向を反転させる。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	bool bAlternateRotation = false;

	/** 回転方向を反転するバースト間隔。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	int32 RotationFlipBursts = 25;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	float BulletSpeed = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	float Damage = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	float BulletMaxRange = 4000.0f;

	/** 針状に見せるメッシュ拡縮。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	FVector NeedleScale = FVector(1.1f, 0.12f, 0.12f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	FLinearColor ColorA = FLinearColor(2.2f, 0.03f, 0.02f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	FLinearColor ColorB = FLinearColor(2.0f, 2.0f, 2.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Spiral")
	FLinearColor ColorC = FLinearColor(0.45f, 0.1f, 1.4f, 1.0f);

	// ==== 湾曲 ====
	/** 湾曲弾のクラス。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Curved")
	TSubclassOf<ADanmakuCurvedBullet> CurvedBulletClass;

	/** 1バーストあたりの湾曲弾数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Curved")
	int32 CurvedPerBurst = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Curved")
	float CurvedSpeed = 550.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Curved")
	float CurvedSpreadAngle = 140.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Curved")
	float CurvedTurnRate = 55.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Curved")
	float CurvedTurnPeriod = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Curved")
	float CurvedMaxRange = 4000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special|Curved")
	float CurvedDamage = 6.0f;

	// ==== 共通 ====
	/** バースト全体のうち螺旋に使う割合（残りは湾曲）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special")
	float SpiralRatio = 0.8f;

	/** 攻撃終了後に弾が飛びきるまでの余韻（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Special")
	float TailTime = 1.5f;

	virtual void BeginAttack(ADanmakuBoss* InBoss) override;
	virtual void ExecuteBurst() override;
	virtual float GetDuration() const override;
	virtual FString GetAttackName() const override;

protected:
	void FireSpiralBurst();
	void FireCurvedBurst(int32 CurvedIndex);

	/** 螺旋の基準角度（度）。 */
	float SpiralBaseAngle = 0.0f;

	/** 回転方向反転に対応する現在角度。 */
	float CurrentSpiralAngle = 0.0f;
};
