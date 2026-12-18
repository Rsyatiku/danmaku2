#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DanmakuHUD.generated.h"

class UTexture2D;

/**
 * ボスHPゲージ（上部）と、プレイヤーのHPバー・ボムゲージ（左下）を表示するHUD。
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

protected:
	void DrawBossHP();
	void DrawPlayerStatus();
	void DrawSandevistanOverlay();

	/** 円形ゲージ用の白い円テクスチャを取得（初回生成してキャッシュ）。 */
	UTexture2D* GetCircleTexture();
	void DrawCircle(float CenterX, float CenterY, float Radius, FLinearColor Color);

	UPROPERTY()
	TObjectPtr<UTexture2D> CircleTexture;
};
