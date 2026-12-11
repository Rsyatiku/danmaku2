#include "UI/DanmakuHUD.h"

#include "Boss/DanmakuBoss.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"

void ADanmakuHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	ADanmakuBoss* Boss = Cast<ADanmakuBoss>(UGameplayStatics::GetActorOfClass(this, ADanmakuBoss::StaticClass()));
	if (!Boss)
	{
		return;
	}

	const float BarWidth = Canvas->SizeX * FMath::Clamp(BarWidthRatio, 0.1f, 1.0f);
	const float BarHeight = 26.0f;
	const float BarX = (Canvas->SizeX - BarWidth) * 0.5f;
	const float BarY = 48.0f;
	const float Percent = Boss->GetHPPercent();

	// 枠・背景・ゲージ
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f), BarX - 4.0f, BarY - 4.0f, BarWidth + 8.0f, BarHeight + 8.0f);
	DrawRect(FLinearColor(0.12f, 0.12f, 0.12f, 1.0f), BarX, BarY, BarWidth, BarHeight);
	if (Percent > 0.0f)
	{
		DrawRect(BarColor, BarX, BarY, BarWidth * Percent, BarHeight);
	}

	// テキスト
	const FString HPText = FString::Printf(TEXT("BOSS  %.0f / %.0f"), Boss->GetCurrentHP(), Boss->GetMaxHP());
	DrawText(HPText, FLinearColor::White, BarX, BarY - 26.0f, GEngine ? GEngine->GetMediumFont() : nullptr, 1.2f, false);

	if (Boss->IsDefeated())
	{
		DrawText(TEXT("BOSS DEFEATED"), FLinearColor::Yellow, BarX + BarWidth * 0.5f - 70.0f, BarY + BarHeight + 8.0f,
			GEngine ? GEngine->GetMediumFont() : nullptr, 1.2f, false);
	}
}
