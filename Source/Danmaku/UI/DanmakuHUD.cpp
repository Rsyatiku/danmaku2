#include "UI/DanmakuHUD.h"

#include "Blueprint/UserWidget.h"
#include "Boss/DanmakuAttackComponent.h"
#include "Boss/DanmakuBoss.h"
#include "GameFramework/PlayerController.h"
#include "Player/DanmakuRogueliteComponent.h"
#include "UI/DanmakuCardSelectWidget.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Player/DanmakuCharacter.h"

void ADanmakuHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	DrawSandevistanOverlay();
	DrawBossHP();
	DrawPlayerStatus();

	CheckCardSelection(Cast<ADanmakuCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)));
}

void ADanmakuHUD::CheckCardSelection(ADanmakuCharacter* Player)
{
	if (!Player || bCardSelectionOpen || Player->bDead)
	{
		return;
	}

	UDanmakuRogueliteComponent* Roguelite = Player->GetRogueliteComponent();
	if (!Roguelite || Roguelite->GetPendingCardSelections() <= 0 || !Roguelite->HasDrawableCards())
	{
		return;
	}

	// 他の理由でポーズ中の場合は開かない
	if (UGameplayStatics::IsGamePaused(this))
	{
		return;
	}

	OpenCardSelection(Roguelite);
}

void ADanmakuHUD::OpenCardSelection(UDanmakuRogueliteComponent* Source)
{
	if (!Source)
	{
		return;
	}

	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}

	if (!CardSelectWidget)
	{
		CardSelectWidget = CreateWidget<UDanmakuCardSelectWidget>(PC, UDanmakuCardSelectWidget::StaticClass());
		if (!CardSelectWidget)
		{
			return;
		}
		CardSelectWidget->OnCardChosen.AddDynamic(this, &ADanmakuHUD::HandleCardChosen);
		CardSelectWidget->AddToViewport(100);
	}

	const TArray<FDanmakuCardChoice> Choices = Source->DrawCardChoices(3);
	if (Choices.Num() == 0)
	{
		return;
	}

	CardSelectionSource = Source;
	CardSelectWidget->ShowChoices(Choices);
	bCardSelectionOpen = true;

	// UI 操作を優先しつつ、マウスを表示
	PC->SetShowMouseCursor(true);
	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(CardSelectWidget->TakeWidget());
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(InputMode);

	// 戦闘を完全停止（UI は動作し続ける）
	UGameplayStatics::SetGamePaused(this, true);

	UE_LOG(LogTemp, Log, TEXT("Card selection opened"));
}

void ADanmakuHUD::CloseCardSelection()
{
	CardSelectionSource = nullptr;
	bCardSelectionOpen = false;

	if (CardSelectWidget)
	{
		CardSelectWidget->HideChoices();
	}

	if (APlayerController* PC = GetOwningPlayerController())
	{
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
	}

	UGameplayStatics::SetGamePaused(this, false);

	UE_LOG(LogTemp, Log, TEXT("Card selection closed"));
}

void ADanmakuHUD::HandleCardChosen(FName CardID)
{
	if (!CardSelectionSource)
	{
		return;
	}

	// カード効果を適用し、選択権を1つ消費
	CardSelectionSource->ApplyCardChoice(CardID);

	// まだ未処理の選択が残っていれば続けて表示
	if (CardSelectionSource->GetPendingCardSelections() > 0 && CardSelectionSource->HasDrawableCards())
	{
		const TArray<FDanmakuCardChoice> Choices = CardSelectionSource->DrawCardChoices(3);
		if (Choices.Num() > 0 && CardSelectWidget)
		{
			CardSelectWidget->ShowChoices(Choices);
			return;
		}
	}

	CloseCardSelection();
}

void ADanmakuHUD::DrawSandevistanOverlay()
{
	ADanmakuCharacter* Player = Cast<ADanmakuCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player)
	{
		return;
	}

	// 発動中は画面全体に薄い黄色の色調
	if (Player->IsSandevistanActive())
	{
		DrawRect(FLinearColor(1.0f, 0.85f, 0.1f, 0.05f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
	}

	// 発動時・終了時の短いフラッシュ
	const float Flash = Player->GetSandevistanFlashAlpha();
	if (Flash > 0.0f)
	{
		DrawRect(FLinearColor(1.0f, 0.9f, 0.25f, Flash), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
	}
}

void ADanmakuHUD::DrawBossHP()
{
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

	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f), BarX - 4.0f, BarY - 4.0f, BarWidth + 8.0f, BarHeight + 8.0f);
	DrawRect(FLinearColor(0.12f, 0.12f, 0.12f, 1.0f), BarX, BarY, BarWidth, BarHeight);
	if (Percent > 0.0f)
	{
		DrawRect(BarColor, BarX, BarY, BarWidth * Percent, BarHeight);
	}

	const FString HPText = FString::Printf(TEXT("BOSS  %.0f / %.0f"), Boss->GetCurrentHP(), Boss->GetMaxHP());
	DrawText(HPText, FLinearColor::White, BarX, BarY - 26.0f, GEngine ? GEngine->GetMediumFont() : nullptr, 1.2f, false);

	// 現在の攻撃段階
	if (Boss->AttackComponent)
	{
		const FString PhaseName = Boss->AttackComponent->GetCurrentPhaseName();
		if (!PhaseName.IsEmpty())
		{
			DrawText(PhaseName, FLinearColor(1.0f, 0.8f, 0.2f), BarX + BarWidth - 190.0f, BarY - 26.0f,
				GEngine ? GEngine->GetMediumFont() : nullptr, 1.1f, false);
		}
	}

	if (Boss->IsDefeated())
	{
		DrawText(TEXT("BOSS DEFEATED"), FLinearColor::Yellow, BarX + BarWidth * 0.5f - 70.0f, BarY + BarHeight + 8.0f,
			GEngine ? GEngine->GetMediumFont() : nullptr, 1.2f, false);
	}
}

void ADanmakuHUD::DrawPlayerStatus()
{
	ADanmakuCharacter* Player = Cast<ADanmakuCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player)
	{
		return;
	}

	const float Margin = 36.0f;
	const float BarWidth = 320.0f;
	const float BarHeight = 22.0f;
	const float BarX = Margin;
	const float BarY = Canvas->SizeY - Margin - BarHeight;

	const float HPRatio = Player->MaxHP > 0.0f ? FMath::Clamp(Player->CurrentHP / Player->MaxHP, 0.0f, 1.0f) : 0.0f;
	const FLinearColor HPColor = HPRatio > 0.5f
		? FLinearColor(0.1f, 0.9f, 0.2f)
		: (HPRatio > 0.25f ? FLinearColor(1.0f, 0.8f, 0.05f) : FLinearColor(0.9f, 0.1f, 0.1f));

	// HPバー
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f), BarX - 3.0f, BarY - 3.0f, BarWidth + 6.0f, BarHeight + 6.0f);
	DrawRect(FLinearColor(0.12f, 0.12f, 0.12f, 1.0f), BarX, BarY, BarWidth, BarHeight);
	if (HPRatio > 0.0f)
	{
		DrawRect(HPColor, BarX, BarY, BarWidth * HPRatio, BarHeight);
	}
	DrawText(FString::Printf(TEXT("HP  %.0f / %.0f"), Player->CurrentHP, Player->MaxHP),
		FLinearColor::White, BarX, BarY - 24.0f, GEngine ? GEngine->GetMediumFont() : nullptr, 1.1f, false);

	// ボムゲージ（HPバーの上に球体で表示）
	const float SphereRadius = 34.0f;
	const float SphereCenterX = BarX + SphereRadius;
	const float SphereCenterY = BarY - 30.0f - SphereRadius;

	const float Remaining = Player->GetBombCooldownRemaining();
	const float Readiness = Player->BombCooldown > 0.0f
		? 1.0f - FMath::Clamp(Remaining / Player->BombCooldown, 0.0f, 1.0f)
		: 1.0f;

	FLinearColor BombColor;
	if (Player->bBombActive)
	{
		BombColor = FLinearColor(0.2f, 0.9f, 1.0f);
	}
	else if (Remaining <= 0.0f)
	{
		BombColor = FLinearColor(0.1f, 1.0f, 0.4f);
	}
	else
	{
		const FLinearColor Red(0.9f, 0.05f, 0.05f);
		const FLinearColor Yellow(1.0f, 0.8f, 0.05f);
		const FLinearColor Green(0.1f, 1.0f, 0.4f);
		BombColor = Readiness < 0.5f
			? FMath::Lerp(Red, Yellow, Readiness * 2.0f)
			: FMath::Lerp(Yellow, Green, (Readiness - 0.5f) * 2.0f);
	}

	// 外側のグロー → 球体 → ハイライト
	DrawCircle(SphereCenterX, SphereCenterY, SphereRadius + 6.0f, FLinearColor(BombColor.R, BombColor.G, BombColor.B, 0.25f));
	DrawCircle(SphereCenterX, SphereCenterY, SphereRadius, BombColor);
	DrawCircle(SphereCenterX - SphereRadius * 0.3f, SphereCenterY - SphereRadius * 0.3f, SphereRadius * 0.35f, FLinearColor(1.0f, 1.0f, 1.0f, 0.35f));

	const FString BombText = Player->bBombActive
		? TEXT("BOMB!")
		: (Remaining <= 0.0f ? TEXT("BOMB READY") : FString::Printf(TEXT("BOMB  %.1fs"), Remaining));
	DrawText(BombText, FLinearColor::White, SphereCenterX + SphereRadius + 12.0f, SphereCenterY - 8.0f,
		GEngine ? GEngine->GetMediumFont() : nullptr, 1.0f, false);
}

UTexture2D* ADanmakuHUD::GetCircleTexture()
{
	if (CircleTexture)
	{
		return CircleTexture;
	}

	const int32 Size = 64;
	UTexture2D* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
	if (!Texture)
	{
		return nullptr;
	}

	Texture->SRGB = true;
	Texture->Filter = TF_Bilinear;

	FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
	void* Data = Mip.BulkData.Lock(LOCK_READ_WRITE);
	FColor* Pixels = static_cast<FColor*>(Data);

	const float Center = (Size - 1) * 0.5f;
	const float Radius = Size * 0.5f - 1.0f;
	for (int32 Y = 0; Y < Size; ++Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			const float DeltaX = X - Center;
			const float DeltaY = Y - Center;
			const float Distance = FMath::Sqrt(DeltaX * DeltaX + DeltaY * DeltaY);
			const float Alpha = FMath::Clamp(Radius - Distance, 0.0f, 1.0f);
			Pixels[Y * Size + X] = FColor(255, 255, 255, static_cast<uint8>(Alpha * 255.0f));
		}
	}

	Mip.BulkData.Unlock();
	Texture->UpdateResource();

	CircleTexture = Texture;
	return Texture;
}

void ADanmakuHUD::DrawCircle(float CenterX, float CenterY, float Radius, FLinearColor Color)
{
	UTexture2D* Texture = GetCircleTexture();
	if (!Texture || !Canvas)
	{
		return;
	}

	FCanvasTileItem TileItem(
		FVector2D(CenterX - Radius, CenterY - Radius),
		Texture->GetResource(),
		FVector2D(Radius * 2.0f, Radius * 2.0f),
		Color);
	TileItem.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(TileItem);
}
