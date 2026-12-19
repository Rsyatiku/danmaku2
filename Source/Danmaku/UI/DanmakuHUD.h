#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DanmakuHUD.generated.h"

class UDanmakuCardSelectWidget;
class UDanmakuRogueliteComponent;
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

	/** 選択待ちがあればカードUIを開く。 */
	void CheckCardSelection(class ADanmakuCharacter* Player);

	/** カード選択UIを開き、戦闘を完全停止する。 */
	void OpenCardSelection(UDanmakuRogueliteComponent* Source);

	/** カード選択UIを閉じ、戦闘を再開する。 */
	void CloseCardSelection();

	UFUNCTION()
	void HandleCardChosen(FName CardID);

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|CardUI")
	TObjectPtr<UDanmakuCardSelectWidget> CardSelectWidget;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|CardUI")
	TObjectPtr<UDanmakuRogueliteComponent> CardSelectionSource;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|CardUI")
	bool bCardSelectionOpen = false;

	/** 円形ゲージ用の白い円テクスチャを取得（初回生成してキャッシュ）。 */
	UTexture2D* GetCircleTexture();
	void DrawCircle(float CenterX, float CenterY, float Radius, FLinearColor Color);

	UPROPERTY()
	TObjectPtr<UTexture2D> CircleTexture;
};
