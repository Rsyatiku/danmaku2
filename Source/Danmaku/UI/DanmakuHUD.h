#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DanmakuHUD.generated.h"

/**
 * ボスのHPゲージを画面に表示するHUD。
 */
UCLASS()
class DANMAKU_API ADanmakuHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|HUD")
	FLinearColor BarColor = FLinearColor(0.85f, 0.1f, 0.1f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|HUD")
	float BarWidthRatio = 0.6f;
};
