#include "Player/DanmakuRogueliteComponent.h"

#include "Boss/DanmakuBoss.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Player/DanmakuCharacter.h"
#include "TimerManager.h"

UDanmakuRogueliteComponent::UDanmakuRogueliteComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

ADanmakuCharacter* UDanmakuRogueliteComponent::GetPlayer() const
{
	return Cast<ADanmakuCharacter>(GetOwner());
}

void UDanmakuRogueliteComponent::BeginPlay()
{
	Super::BeginPlay();
	// 初期化はプレイヤーの BeginPlay から行う（基本値の取得順を保証するため）
}

void UDanmakuRogueliteComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindBossEvents();
	Super::EndPlay(EndPlayReason);
}

void UDanmakuRogueliteComponent::CaptureBaseStats()
{
	ADanmakuCharacter* Player = GetPlayer();
	if (!Player)
	{
		return;
	}

	// 既存の基本仕様から初期ステータスを取得
	BaseMaxHP = Player->MaxHP;
	BaseBombCooldown = Player->BombCooldown;
	BaseSandevistanDuration = Player->SandevistanDuration;
	BaseSandevistanCooldown = Player->SandevistanCooldown;
	BaseBulletDamage = Player->BulletDamage;
	BaseBombDamage = Player->BombTotalDamage;
	bBaseCaptured = true;
}

void UDanmakuRogueliteComponent::InitializeRogueliteRun()
{
	if (bRunActive)
	{
		return;
	}

	if (!bBaseCaptured)
	{
		CaptureBaseStats();
	}

	bRunActive = true;
	bCardSelectionActive = true;

	// 全カード・全強化を初期化し、HPを初期値へ
	ResetRogueliteUpgrades();
	if (ADanmakuCharacter* Player = GetPlayer())
	{
		Player->CurrentHP = Player->MaxHP;
	}

	BindBossEvents();

	UE_LOG(LogTemp, Log, TEXT("Roguelite run initialized"));
}

void UDanmakuRogueliteComponent::ResetRogueliteUpgrades()
{
	CardLevels.Reset();

	NormalAttackMultiplier = 1.0f;
	BombMultiplier = 1.0f;
	BombCooldownOverride = -1.0f;
	SandevistanDurationOverride = -1.0f;
	SandevistanCooldownOverride = -1.0f;
	MaxHPBonus = 0.0f;
	Shield = 0.0f;
	ShieldMax = 0.0f;
	bAutoRecover = false;
	AutoRecoverPerSecond = 0.0f;

	ApplyUpgrades();

	UE_LOG(LogTemp, Log, TEXT("Roguelite upgrades reset"));
}

void UDanmakuRogueliteComponent::EndRogueliteRun()
{
	if (!bRunActive)
	{
		return;
	}

	CloseCardSelection();
	ResetRogueliteUpgrades();

	bRunActive = false;
	SetComponentTickEnabled(false);
	UnbindBossEvents();

	OnRunEnded.Broadcast();
	UE_LOG(LogTemp, Log, TEXT("Roguelite run ended"));
}

void UDanmakuRogueliteComponent::ApplyUpgrades()
{
	ADanmakuCharacter* Player = GetPlayer();
	if (!Player || !bBaseCaptured)
	{
		return;
	}

	Player->BulletDamage = BaseBulletDamage * FMath::Max(0.0f, NormalAttackMultiplier);
	Player->BombTotalDamage = BaseBombDamage * FMath::Max(0.0f, BombMultiplier);
	Player->BombCooldown = (BombCooldownOverride >= 0.0f) ? BombCooldownOverride : BaseBombCooldown;
	Player->SandevistanDuration =
		(SandevistanDurationOverride >= 0.0f) ? SandevistanDurationOverride : BaseSandevistanDuration;
	Player->SandevistanCooldown =
		(SandevistanCooldownOverride >= 0.0f) ? SandevistanCooldownOverride : BaseSandevistanCooldown;

	const float NewMaxHP = FMath::Max(1.0f, BaseMaxHP + MaxHPBonus);
	Player->MaxHP = NewMaxHP;
	Player->CurrentHP = FMath::Clamp(Player->CurrentHP, 0.0f, NewMaxHP);

	SetComponentTickEnabled(bRunActive && bAutoRecover);
}

// =====================================================================
// カード
// =====================================================================

void UDanmakuRogueliteComponent::SetCardLevel(FName CardId, int32 Level)
{
	if (Level <= 0)
	{
		CardLevels.Remove(CardId);
	}
	else
	{
		CardLevels.Add(CardId, Level);
	}
}

void UDanmakuRogueliteComponent::AddCardLevel(FName CardId, int32 Delta)
{
	const int32 NewLevel = GetCardLevel(CardId) + Delta;
	SetCardLevel(CardId, NewLevel);
}

int32 UDanmakuRogueliteComponent::GetCardLevel(FName CardId) const
{
	const int32* Level = CardLevels.Find(CardId);
	return Level ? *Level : 0;
}

int32 UDanmakuRogueliteComponent::GetTotalCardLevels() const
{
	int32 Total = 0;
	for (const TPair<FName, int32>& Pair : CardLevels)
	{
		Total += Pair.Value;
	}
	return Total;
}

// =====================================================================
// 強化値
// =====================================================================

void UDanmakuRogueliteComponent::SetNormalAttackMultiplier(float InMultiplier)
{
	NormalAttackMultiplier = FMath::Max(0.0f, InMultiplier);
	ApplyUpgrades();
}

void UDanmakuRogueliteComponent::SetBombMultiplier(float InMultiplier)
{
	BombMultiplier = FMath::Max(0.0f, InMultiplier);
	ApplyUpgrades();
}

void UDanmakuRogueliteComponent::SetBombCooldownOverride(float InCooldown)
{
	BombCooldownOverride = InCooldown;
	ApplyUpgrades();
}

void UDanmakuRogueliteComponent::SetSandevistanDurationOverride(float InDuration)
{
	SandevistanDurationOverride = InDuration;
	ApplyUpgrades();
}

void UDanmakuRogueliteComponent::SetSandevistanCooldownOverride(float InCooldown)
{
	SandevistanCooldownOverride = InCooldown;
	ApplyUpgrades();
}

void UDanmakuRogueliteComponent::SetMaxHPBonus(float InBonus)
{
	MaxHPBonus = InBonus;
	ApplyUpgrades();
}

void UDanmakuRogueliteComponent::SetShield(float InShield, float InShieldMax)
{
	ShieldMax = FMath::Max(0.0f, InShieldMax);
	Shield = FMath::Clamp(InShield, 0.0f, FMath::Max(ShieldMax, InShield));
}

void UDanmakuRogueliteComponent::SetAutoRecover(bool bEnabled, float HealPerSecond)
{
	bAutoRecover = bEnabled;
	AutoRecoverPerSecond = FMath::Max(0.0f, HealPerSecond);
	SetComponentTickEnabled(bRunActive && bAutoRecover);
}

float UDanmakuRogueliteComponent::AbsorbDamage(float DamageAmount)
{
	if (DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	// シールドがある分だけ吸収し、残りを本体へ
	if (Shield > 0.0f)
	{
		const float Absorbed = FMath::Min(Shield, DamageAmount);
		Shield -= Absorbed;
		return DamageAmount - Absorbed;
	}
	return DamageAmount;
}

void UDanmakuRogueliteComponent::CloseCardSelection()
{
	bCardSelectionActive = false;
}

// =====================================================================
// ボス連携・自動回復
// =====================================================================

void UDanmakuRogueliteComponent::BindBossEvents()
{
	UnbindBossEvents();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	ADanmakuBoss* Boss = Cast<ADanmakuBoss>(UGameplayStatics::GetActorOfClass(this, ADanmakuBoss::StaticClass()));
	if (Boss)
	{
		BoundBoss = Boss;
		Boss->OnBossHealthChanged.AddDynamic(this, &UDanmakuRogueliteComponent::HandleBossHealthChanged);
	}
}

void UDanmakuRogueliteComponent::UnbindBossEvents()
{
	if (ADanmakuBoss* Boss = BoundBoss.Get())
	{
		Boss->OnBossHealthChanged.RemoveDynamic(this, &UDanmakuRogueliteComponent::HandleBossHealthChanged);
	}
	BoundBoss.Reset();
}

void UDanmakuRogueliteComponent::HandleBossHealthChanged(float CurrentHealth, float MaxHealth)
{
	// ボス撃破でボス戦終了 → カード・強化をすべてリセット
	if (CurrentHealth <= 0.0f)
	{
		EndRogueliteRun();
	}
}

void UDanmakuRogueliteComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bRunActive || !bAutoRecover)
	{
		return;
	}

	// 自動回復
	if (ADanmakuCharacter* Player = GetPlayer())
	{
		if (Player->CurrentHP > 0.0f && Player->CurrentHP < Player->MaxHP)
		{
			Player->CurrentHP = FMath::Min(Player->MaxHP, Player->CurrentHP + AutoRecoverPerSecond * DeltaTime);
		}
	}
}
