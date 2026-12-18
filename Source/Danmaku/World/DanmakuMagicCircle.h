#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanmakuMagicCircle.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USceneComponent;

/**
 * 赤い魔法陣。同心円・放射線・外周ルーンをドットで描き、ゆっくり回転する。
 * ボスの特殊攻撃のチャージ演出として使う。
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

	/** 回転速度（度/秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle")
	float RotationSpeed = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle")
	FLinearColor CircleColor = FLinearColor(3.0f, 0.03f, 0.01f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle")
	float DotRadius = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicCircle")
	bool bPulseLight = true;

protected:
	void BuildCircle();

	UPROPERTY(VisibleAnywhere, Category = "MagicCircle")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "MagicCircle")
	TObjectPtr<UInstancedStaticMeshComponent> DotISM;

	UPROPERTY(VisibleAnywhere, Category = "MagicCircle")
	TObjectPtr<UPointLightComponent> GlowLight;
};
