#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanmakuShockwave.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class USceneComponent;

/**
 * ボム発動時に広がる円形エネルギー波。
 * 加算合成の発光ドットを円形に並べ、半径を広げながらフェードアウトする。
 * 演出専用で当たり判定は持たない。
 */
UCLASS()
class DANMAKU_API ADanmakuShockwave : public AActor
{
	GENERATED_BODY()

public:
	ADanmakuShockwave();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** 円周上のドット数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Shockwave")
	int32 DotCount = 128;

	/** 発生時の半径。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Shockwave")
	float StartRadius = 120.0f;

	/** 最大半径。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Shockwave")
	float MaxRadius = 1800.0f;

	/** 広がりきるまでの時間（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Shockwave")
	float Duration = 1.5f;

	/** 波の色（HDR可）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Shockwave")
	FLinearColor WaveColor = FLinearColor(0.3f, 1.5f, 3.5f, 1.0f);

	/** ドット1個の大きさ。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Shockwave")
	float DotScale = 0.6f;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Danmaku|Shockwave")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Danmaku|Shockwave")
	TObjectPtr<UInstancedStaticMeshComponent> RingISM;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RingMID;

	/** 各インスタンスの円周方向（単位ベクトル）。 */
	TArray<FVector> Directions;

	float Elapsed = 0.0f;
};
