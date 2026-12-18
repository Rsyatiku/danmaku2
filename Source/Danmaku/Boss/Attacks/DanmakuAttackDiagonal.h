#pragma once

#include "CoreMinimal.h"
#include "Boss/Attacks/DanmakuAttackBase.h"
#include "DanmakuAttackDiagonal.generated.h"

/**
 * 斜線状弾幕。
 * 基準方向から左右に角度を振った直線を、左右交互に連続発射する。
 * 複数列の弾を同時に並べることで線状の弾幕になる。
 */
UCLASS(EditInlineNew, DefaultToInstanced, BlueprintType)
class DANMAKU_API UDanmakuAttackDiagonal : public UDanmakuAttackBase
{
	GENERATED_BODY()

public:
	UDanmakuAttackDiagonal();

	/** 1本の斜線あたりの弾数（列数）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	int32 Columns = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	float ColumnSpacing = 80.0f;

	/** true: 360度に放射状へ展開する / false: 従来の左右交互の単線。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	bool bFullCircle = true;

	/** 放射するライン数（360度を等分）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	int32 LineCount = 10;

	/** パターン全体の初期角度オフセット（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	float AngleOffset = 0.0f;

	/** 1回の発射ごとにパターン全体を回転させる角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	float RadialRotationStep = 4.0f;

	/** 基準方向から左右へ振る角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	float DiagonalAngle = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	float BulletSpeed = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	float Damage = 10.0f;

	/** true: 左右交互に発射 / false: 常に左（+角度）側。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	bool bAlternateSides = true;

	/** true: 基準方向をプレイヤー方向にする / false: FixedAngle。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	bool bAimAtPlayer = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	float FixedAngle = 270.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	FLinearColor BulletColor = FLinearColor(0.05f, 1.0f, 0.1f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	float BulletMeshScale = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Diagonal")
	float BulletMaxRange = 2600.0f;

	virtual void ExecuteBurst() override;
	virtual FString GetAttackName() const override;
};
