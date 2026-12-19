#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Player/DanmakuRogueliteComponent.h"
#include "DanmakuCardSelectWidget.generated.h"

class UButton;
class UCanvasPanel;
class UHorizontalBox;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardChosen, FName, CardID);

/**
 * カード選択画面（UMG / C++ 構築）。
 *
 * Widget Blueprint を使わず、C++ の WidgetTree でレイアウトを構築する。
 * 暗い背景・ネオン発光・カテゴリー別の色分け・3枚横並び・
 * 下から浮かび上がる演出・ホバー時の発光を実装する。
 */
UCLASS()
class DANMAKU_API UDanmakuCardSelectWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UDanmakuCardSelectWidget(const FObjectInitializer& ObjectInitializer);

	/** 候補を表示する。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|CardUI")
	void ShowChoices(const TArray<FDanmakuCardChoice>& InChoices);

	/** 表示を閉じる。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|CardUI")
	void HideChoices();

	UFUNCTION(BlueprintPure, Category = "Danmaku|CardUI")
	bool IsShowingChoices() const { return bShowing; }

	/** 表示中のカードをインデックスで選択する（UIクリックと同じ処理）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|CardUI")
	void ChooseCardByIndex(int32 Index);

	/** 選択確定時にカードIDを通知する。 */
	UPROPERTY(BlueprintAssignable, Category = "Danmaku|CardUI")
	FOnCardChosen OnCardChosen;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void HandleCard0Clicked();

	UFUNCTION()
	void HandleCard1Clicked();

	UFUNCTION()
	void HandleCard2Clicked();

	void HandleCardClicked(int32 Index);
	void UpdateHover();
	void UpdateCardContent(int32 Index, const FDanmakuCardChoice& Choice);

	static FLinearColor GetCategoryColor(EDanmakuCardCategory Category);

	UPROPERTY()
	TObjectPtr<UCanvasPanel> RootPanel;

	UPROPERTY()
	TObjectPtr<UHorizontalBox> CardRow;

	UPROPERTY()
	TArray<TObjectPtr<UButton>> CardButtons;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> CardCategoryTexts;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> CardNameTexts;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> CardLevelTexts;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> CardDetailTexts;

	TArray<FDanmakuCardChoice> Choices;

	bool bShowing = false;
	float AnimTime = 0.0f;
};
