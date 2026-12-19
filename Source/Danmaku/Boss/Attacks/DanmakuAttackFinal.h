#pragma once

#include "CoreMinimal.h"
#include "Boss/Attacks/DanmakuAttackBase.h"
#include "DanmakuAttackFinal.generated.h"

/**
 * 最終形態の特殊攻撃「大規模複合弾幕」。
 * バースト進行で以下の段階を順番に実行する。
 *
 *  1. 極太レーザー（チャージ→照射→終了）
 *  2. 星型弾幕
 *  3. 放射状高速弾（針状）
 *  4. 最終複合攻撃（星＋針＋短いレーザー）
 *
 * 魔法陣の表示・フェードは攻撃管理コンポーネント側が担当する。
 */
UCLASS(EditInlineNew, DefaultToInstanced, BlueprintType)
class DANMAKU_API UDanmakuAttackFinal : public UDanmakuAttackBase
{
	GENERATED_BODY()

public:
	UDanmakuAttackFinal();

	// ==== 極太レーザー ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	float LaserChargeTime = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	float LaserDuration = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	float LaserWidth = 420.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	float LaserLength = 9000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	float LaserDamage = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	float LaserDamageInterval = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	FLinearColor LaserColor = FLinearColor(0.5f, 0.2f, 3.0f, 1.0f);

	/** 中間層（薄青）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	FLinearColor MidLaserColor = FLinearColor(0.3f, 0.8f, 2.5f, 1.0f);

	/** 中心層（白）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	FLinearColor CoreLaserColor = FLinearColor(5.0f, 5.0f, 6.0f, 1.0f);

	/** true: 発射時にプレイヤー方向へ / false: LaserAngle 方向へ。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	bool bAimLaserAtPlayer = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	float LaserAngle = 270.0f;

	/** 同時に発射する極太レーザーの本数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	int32 LaserCount = 1;

	/** 複数レーザーの角度間隔（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Laser")
	float LaserSpreadAngle = 60.0f;

	// ==== 星型弾幕 ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Star")
	int32 StarVolleys = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Star")
	int32 StarBulletCount = 12;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Star")
	float StarSpeed = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Star")
	float StarDamage = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Star")
	float StarRotationStep = 7.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Star")
	FLinearColor StarColor = FLinearColor(3.0f, 2.6f, 0.35f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Star")
	FVector StarScale = FVector(0.4f, 0.4f, 0.4f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Star")
	float StarMaxRange = 4200.0f;

	// ==== 放射状高速弾 ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Needle")
	int32 NeedleVolleys = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Needle")
	int32 NeedleBulletCount = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Needle")
	float NeedleSpeed = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Needle")
	float NeedleDamage = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Needle")
	float NeedleRotationStep = -5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Needle")
	FLinearColor NeedleColor = FLinearColor(2.4f, 2.4f, 3.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Needle")
	FVector NeedleScale = FVector(1.0f, 0.1f, 0.1f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Needle")
	float NeedleMaxRange = 4200.0f;

	// ==== 最終複合攻撃 ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Combo")
	int32 ComboVolleys = 15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Combo")
	float ComboLaserChargeTime = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Combo")
	float ComboLaserDuration = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final|Combo")
	float ComboLaserWidth = 260.0f;

	/** 攻撃終了後に弾が飛びきるまでの余韻（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Final")
	float TailTime = 1.5f;

	/** 現在の攻撃段階（1=レーザー, 2=星, 3=針, 4=複合）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Final")
	int32 FinalAttackStep = 0;

	virtual void BeginAttack(ADanmakuBoss* InBoss) override;
	virtual void ExecuteBurst() override;
	virtual float GetDuration() const override;
	virtual FString GetAttackName() const override;

protected:
	/** レーザー段階に使うバースト数。 */
	int32 GetLaserBursts() const;

	void SpawnAttackLaser(float InWidth, float InChargeTime, float InFireTime);
	void FireStarVolley(int32 VolleyIndex, int32 CountOverride = 0);
	void FireNeedleVolley(int32 VolleyIndex, int32 CountOverride = 0);
};
