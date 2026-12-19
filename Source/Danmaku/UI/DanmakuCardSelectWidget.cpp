#include "UI/DanmakuCardSelectWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	const TCHAR* CategoryToString(EDanmakuCardCategory Category)
	{
		switch (Category)
		{
		case EDanmakuCardCategory::Technique: return TEXT("TECHNIQUE");
		case EDanmakuCardCategory::Attack: return TEXT("ATTACK");
		case EDanmakuCardCategory::Heal: return TEXT("HEAL");
		default: return TEXT("CARD");
		}
	}
}

UDanmakuCardSelectWidget::UDanmakuCardSelectWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FLinearColor UDanmakuCardSelectWidget::GetCategoryColor(EDanmakuCardCategory Category)
{
	switch (Category)
	{
	case EDanmakuCardCategory::Technique: return FLinearColor(1.0f, 0.85f, 0.1f, 1.0f);
	case EDanmakuCardCategory::Attack: return FLinearColor(1.0f, 0.15f, 0.15f, 1.0f);
	case EDanmakuCardCategory::Heal: return FLinearColor(0.1f, 1.0f, 0.7f, 1.0f);
	default: return FLinearColor::White;
	}
}

TSharedRef<SWidget> UDanmakuCardSelectWidget::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		RootPanel = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootPanel"));
		WidgetTree->RootWidget = RootPanel;

		// 日本語表示用フォント（無ければデフォルト）
		UObject* JapaneseFont = LoadObject<UObject>(nullptr, TEXT("/Engine/EngineFonts/DroidSansFallback.DroidSansFallback"));

		// ---- 暗い背景 ----
		UBorder* Dim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Dim"));
		Dim->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.02f, 0.78f));
		if (UCanvasPanelSlot* CanvasSlot = RootPanel->AddChildToCanvas(Dim))
		{
			CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			CanvasSlot->SetOffsets(FMargin(0.0f));
		}

		// ---- タイトル ----
		UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Title"));
		Title->SetText(FText::FromString(TEXT("カードを選択")));
		Title->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.9f, 0.3f, 1.0f)));
		Title->SetJustification(ETextJustify::Center);
		{
			FSlateFontInfo Font = Title->GetFont();
			Font.Size = 36;
			if (JapaneseFont)
			{
				Font.FontObject = JapaneseFont;
			}
			Title->SetFont(Font);
		}
		if (UCanvasPanelSlot* CanvasSlot = RootPanel->AddChildToCanvas(Title))
		{
			CanvasSlot->SetAnchors(FAnchors(0.5f, 0.14f));
			CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			CanvasSlot->SetAutoSize(true);
		}

		// ---- カード行 ----
		CardRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CardRow"));
		if (UCanvasPanelSlot* CanvasSlot = RootPanel->AddChildToCanvas(CardRow))
		{
			CanvasSlot->SetAnchors(FAnchors(0.5f, 0.56f));
			CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			CanvasSlot->SetAutoSize(true);
		}

		for (int32 Index = 0; Index < 3; ++Index)
		{
			UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),
				*FString::Printf(TEXT("Card%d"), Index));
			Button->SetBackgroundColor(FLinearColor(0.02f, 0.02f, 0.04f, 0.95f));

			USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),
				*FString::Printf(TEXT("CardSize%d"), Index));
			SizeBox->SetWidthOverride(320.0f);
			SizeBox->SetHeightOverride(360.0f);
			Button->AddChild(SizeBox);

			UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),
				*FString::Printf(TEXT("CardBox%d"), Index));
			SizeBox->AddChild(Box);

			auto AddText = [&](int32 FontSize, const FLinearColor& Color, bool bWrap) -> UTextBlock*
			{
				UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
				FSlateFontInfo Font = Text->GetFont();
				Font.Size = FontSize;
				if (JapaneseFont)
				{
					Font.FontObject = JapaneseFont;
				}
				Text->SetFont(Font);
				Text->SetColorAndOpacity(FSlateColor(Color));
				Text->SetAutoWrapText(bWrap);
				if (UVerticalBoxSlot* TextSlot = Box->AddChildToVerticalBox(Text))
				{
					TextSlot->SetPadding(FMargin(14.0f, 7.0f));
					TextSlot->SetHorizontalAlignment(HAlign_Fill);
				}
				return Text;
			};

			CardCategoryTexts.Add(AddText(16, FLinearColor::White, false));
			CardNameTexts.Add(AddText(24, FLinearColor::White, false));
			CardLevelTexts.Add(AddText(16, FLinearColor::White, false));
			CardDetailTexts.Add(AddText(14, FLinearColor(0.75f, 0.78f, 0.85f, 1.0f), true));

			if (UHorizontalBoxSlot* RowSlot = CardRow->AddChildToHorizontalBox(Button))
			{
				RowSlot->SetPadding(FMargin(14.0f));
				RowSlot->SetVerticalAlignment(VAlign_Center);
			}
			CardButtons.Add(Button);
		}

		if (CardButtons.IsValidIndex(0))
		{
			CardButtons[0]->OnClicked.AddDynamic(this, &UDanmakuCardSelectWidget::HandleCard0Clicked);
		}
		if (CardButtons.IsValidIndex(1))
		{
			CardButtons[1]->OnClicked.AddDynamic(this, &UDanmakuCardSelectWidget::HandleCard1Clicked);
		}
		if (CardButtons.IsValidIndex(2))
		{
			CardButtons[2]->OnClicked.AddDynamic(this, &UDanmakuCardSelectWidget::HandleCard2Clicked);
		}

		SetVisibility(ESlateVisibility::Collapsed);
	}

	return Super::RebuildWidget();
}

void UDanmakuCardSelectWidget::ShowChoices(const TArray<FDanmakuCardChoice>& InChoices)
{
	Choices = InChoices;
	for (int32 Index = 0; Index < CardButtons.Num(); ++Index)
	{
		const bool bValid = Choices.IsValidIndex(Index);
		if (CardButtons[Index])
		{
			CardButtons[Index]->SetVisibility(bValid ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}
		if (bValid)
		{
			UpdateCardContent(Index, Choices[Index]);
		}
	}

	SetVisibility(ESlateVisibility::Visible);
	bShowing = true;
	AnimTime = 0.0f;
}

void UDanmakuCardSelectWidget::HideChoices()
{
	SetVisibility(ESlateVisibility::Collapsed);
	bShowing = false;
	Choices.Reset();
}

void UDanmakuCardSelectWidget::UpdateCardContent(int32 Index, const FDanmakuCardChoice& Choice)
{
	const FLinearColor Color = GetCategoryColor(Choice.Category);

	if (CardCategoryTexts.IsValidIndex(Index) && CardCategoryTexts[Index])
	{
		CardCategoryTexts[Index]->SetText(FText::FromString(CategoryToString(Choice.Category)));
		CardCategoryTexts[Index]->SetColorAndOpacity(FSlateColor(Color));
	}
	if (CardNameTexts.IsValidIndex(Index) && CardNameTexts[Index])
	{
		CardNameTexts[Index]->SetText(FText::FromString(Choice.CardName));
	}
	if (CardLevelTexts.IsValidIndex(Index) && CardLevelTexts[Index])
	{
		CardLevelTexts[Index]->SetText(FText::FromString(
			FString::Printf(TEXT("Lv.%d → %d"), Choice.CurrentLevel, Choice.NextLevel)));
		CardLevelTexts[Index]->SetColorAndOpacity(FSlateColor(Color));
	}
	if (CardDetailTexts.IsValidIndex(Index) && CardDetailTexts[Index])
	{
		const FString ValueText = (Choice.CurrentLevel <= 0)
			? FString::Printf(TEXT("%.2f"), Choice.NextValue)
			: FString::Printf(TEXT("%.2f → %.2f"), Choice.CurrentValue, Choice.NextValue);
		CardDetailTexts[Index]->SetText(FText::FromString(Choice.Description + TEXT("\n") + ValueText));
	}
}

void UDanmakuCardSelectWidget::HandleCard0Clicked()
{
	HandleCardClicked(0);
}

void UDanmakuCardSelectWidget::HandleCard1Clicked()
{
	HandleCardClicked(1);
}

void UDanmakuCardSelectWidget::HandleCard2Clicked()
{
	HandleCardClicked(2);
}

void UDanmakuCardSelectWidget::HandleCardClicked(int32 Index)
{
	if (!Choices.IsValidIndex(Index))
	{
		return;
	}

	const FName CardId = Choices[Index].CardID;
	HideChoices();
	OnCardChosen.Broadcast(CardId);
}

void UDanmakuCardSelectWidget::ChooseCardByIndex(int32 Index)
{
	HandleCardClicked(Index);
}

void UDanmakuCardSelectWidget::UpdateHover()
{
	for (int32 Index = 0; Index < CardButtons.Num(); ++Index)
	{
		UButton* Button = CardButtons[Index];
		if (!Button || !Choices.IsValidIndex(Index))
		{
			continue;
		}

		const bool bHovered = Button->IsHovered();
		const FLinearColor CategoryColor = GetCategoryColor(Choices[Index].Category);
		FLinearColor Background = CategoryColor * 0.22f;
		Background.A = 0.95f;
		if (bHovered)
		{
			Background = CategoryColor * 0.55f;
			Background.A = 1.0f;
		}
		Button->SetBackgroundColor(Background);
		Button->SetRenderScale(bHovered ? FVector2D(1.05f, 1.05f) : FVector2D(1.0f, 1.0f));
	}
}

void UDanmakuCardSelectWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bShowing)
	{
		return;
	}

	// 下から浮かび上がる演出
	AnimTime += InDeltaTime;
	const float Alpha = FMath::Clamp(AnimTime / 0.3f, 0.0f, 1.0f);
	if (CardRow)
	{
		CardRow->SetRenderTranslation(FVector2D(0.0f, (1.0f - Alpha) * 200.0f));
		CardRow->SetRenderOpacity(FMath::Lerp(0.0f, 1.0f, Alpha));
	}

	UpdateHover();
}
