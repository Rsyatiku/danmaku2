#pragma once

#include "CoreMinimal.h"
#include "Boss/Attacks/DanmakuAttackBase.h"
#include "DanmakuAttackGrid.generated.h"

/**
 * 格子状弾幕。
 * ボスを基準に縦横の格子を組み、すべての弾を同じ方向へ流す。
 * 奇数行を半間隔ずらすことで弾が不自然に重ならない。
 */
UCLASS(EditInlineNew, DefaultToInstanced, BlueprintType)
class DANMAKU_API UDanmakuAttackGrid : public UDanmakuAttackBase
{
	GENERATED_BODY()

public:
	UDanmakuAttackGrid();

	/** 横方向の弾数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	int32 Columns = 12;

	/** 縦方向の弾数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	int32 Rows = 8;

	/** 弾の間隔。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	float Spacing = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	float BulletSpeed = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	float Damage = 10.0f;

	/** true: プレイヤー方向へ流す / false: FixedAngle 方向へ流す。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	bool bAimAtPlayer = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	float FixedAngle = 270.0f;

	/** 奇数行を半間隔ずらす。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	bool bStaggerRows = true;

	/** 発射ごとに回転させる角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	float RotationStep = 7.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	FLinearColor BulletColor = FLinearColor(0.05f, 1.0f, 0.1f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	float BulletMeshScale = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Grid")
	float BulletMaxRange = 2600.0f;

	virtual void ExecuteBurst() override;
	virtual FString GetAttackName() const override;
};
