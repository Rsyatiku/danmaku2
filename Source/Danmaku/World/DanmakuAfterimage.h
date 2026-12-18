#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanmakuAfterimage.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * サンデヴィスタン中の虹色残像。
 * 実時間でフェードアウトし、寿命が来たら自動で消滅する軽量アクター。
 */
UCLASS()
class DANMAKU_API ADanmakuAfterimage : public AActor
{
	GENERATED_BODY()

public:
	ADanmakuAfterimage();

	/** 色・寿命・初期サイズを設定する。SpawnActor 直後に呼ぶ。 */
	void InitAfterimage(const FLinearColor& InColor, float InLifetime, float InScale);

protected:
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category = "Afterimage")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MID;

	FLinearColor BaseColor = FLinearColor::White;
	float Lifetime = 0.45f;
	float StartScale = 0.4f;
	double StartRealTime = 0.0;
};
