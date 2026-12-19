#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanmakuMagicCircle.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneComponent;

/**
 * 魔法陣。
 * - 同心円・放射線・外周ルーン（メイン）
 * - 五芒星（内側・逆回転）
 * - 外周エネルギーリング（紫白）
 *
 * フェードイン/アウトと回転に対応する。攻撃中はボスに追従させる。
 */
UCLASS()
class DANMAKU_API ADanmakuMagicCircle : public AActor
{
	GENERATED_BODY()

public:
	ADanmakuMagicCircle();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle")
	float Radius = 450.0f;

	/** ドットの間隔。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle")
	float DotSpacing = 70.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle")
	int32 RingCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle")
	int32 SpokeCount = 8;

	/** 外周リングの回転速度（度/秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle")
	float RotationSpeed = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle")
	FLinearColor CircleColor = FLinearColor(3.0f, 0.03f, 0.01f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle")
	float DotRadius = 8.0f;

	// ==== 五芒星 ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle|Pentagram")
	bool bDrawPentagram = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle|Pentagram")
	int32 PentagramPoints = 5;

	/** 半径に対する五芒星の大きさの割合。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle|Pentagram")
	float PentagramRadiusRatio = 0.62f;

	/** 五芒星の回転速度（度/秒・外側とは逆方向が正）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle|Pentagram")
	float PentagramRotationSpeed = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle|Pentagram")
	FLinearColor PentagramColor = FLinearColor(3.5f, 0.1f, 0.05f, 1.0f);

	// ==== 外周エネルギーリング ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle|Energy")
	bool bDrawEnergyRing = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle|Energy")
	float EnergyRingRadiusRatio = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle|Energy")
	float EnergyRingRotationSpeed = 65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle|Energy")
	FLinearColor EnergyRingColor = FLinearColor(0.9f, 0.35f, 2.2f, 1.0f);

	// ==== フェード ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle|Fade")
	float FadeInDuration = 0.6f;

	/** フェードアウトを開始する。終了後に自動消滅する。 */
	UFUNCTION(BlueprintCallable, Category = "MagicCircle")
	void StartFadeOut(float Duration = 0.8f);

	/** ボスの位置に追従させる（Zは固定オフセット）。 */
	UFUNCTION(BlueprintCallable, Category = "MagicCircle")
	void SetFollowTarget(AActor* InTarget, float InHeightOffset = -140.0f);

protected:
	void BuildCircle();
	void BuildPentagram();
	void BuildEnergyRing();
	void ApplyFade(float Alpha);

	UPROPERTY(VisibleAnywhere, Category = "MagicCircle")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "MagicCircle")
	TObjectPtr<UInstancedStaticMeshComponent> DotISM;

	UPROPERTY(VisibleAnywhere, Category = "MagicCircle")
	TObjectPtr<UInstancedStaticMeshComponent> PentagramISM;

	UPROPERTY(VisibleAnywhere, Category = "MagicCircle")
	TObjectPtr<UInstancedStaticMeshComponent> EnergyISM;

	UPROPERTY(VisibleAnywhere, Category = "MagicCircle")
	TObjectPtr<UPointLightComponent> GlowLight;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DotMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PentagramMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> EnergyMID;

	UPROPERTY()
	TWeakObjectPtr<AActor> FollowTarget;

	float FollowHeight = -140.0f;
	double SpawnRealTime = 0.0;
	double FadeOutStartTime = -1.0;
	float FadeOutDuration = 0.8f;
	float CurrentAlpha = 1.0f;
};

/**
 * 五芒星スタイルの魔法陣（第三形態用）。
 */
UCLASS()
class DANMAKU_API ADanmakuPentagramCircle : public ADanmakuMagicCircle
{
	GENERATED_BODY()

public:
	ADanmakuPentagramCircle();
};
