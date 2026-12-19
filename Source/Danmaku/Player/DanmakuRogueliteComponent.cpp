#include "Player/DanmakuRogueliteComponent.h"

#include "Boss/DanmakuBoss.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Player/DanmakuCharacter.h"
#include "TimerManager.h"
#include "VFX/DanmakuVFXComponent.h"

UDanmakuRogueliteComponent::UDanmakuRogueliteComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	BuildDefaultCards();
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
	BaseFireInterval = Player->FireInterval;
	BaseHomingStrength = Player->HomingStrength;
	BaseDashSpeed = Player->DashSpeed;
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
	AutoRecoverPerFiveSeconds = 0.0f;
	FireIntervalOverride = -1.0f;
	DashSpeedMultiplier = 1.0f;
	HomingStrengthMultiplier = 1.0f;
	SandevistanInvincibilityBonus = 0.0f;
	SafetyNetLevel = 0;
	SafetyNetCooldownValue = 0.0f;
	SafetyNetReadyTime = 0.0f;
	bSafetyNetArmed = true;
	RegenAccumulator = 0.0f;

	// ダメージ累計・選択権もボス戦ごとに初期化
	AccumulatedBossDamage = 0.0f;
	CardSelectionsGranted = 0;
	PendingCardSelections = 0;
	LastBossHP = -1.0f;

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
	Player->FireInterval = (FireIntervalOverride > 0.0f) ? FireIntervalOverride : BaseFireInterval;
	Player->HomingStrength = BaseHomingStrength * FMath::Max(0.0f, HomingStrengthMultiplier);
	Player->DashSpeed = BaseDashSpeed * FMath::Max(0.0f, DashSpeedMultiplier);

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
	const int32 OldLevel = GetCardLevel(CardId);
	if (Level <= 0)
	{
		CardLevels.Remove(CardId);
	}
	else
	{
		CardLevels.Add(CardId, Level);
	}

	RecalculateCardEffects();

	// 新規取得・レベルアップ時のみ「取得時効果」を適用する（二重加算防止）
	if (Level > OldLevel)
	{
		ApplyAcquireEffects(CardId, Level);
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
// カード効果の適用
// =====================================================================

const FDanmakuCardDefinition* UDanmakuRogueliteComponent::FindCardDefinition(FName CardID) const
{
	return Cards.FindByPredicate([CardID](const FDanmakuCardDefinition& Definition)
	{
		return Definition.CardID == CardID;
	});
}

void UDanmakuRogueliteComponent::RecalculateCardEffects()
{
	// 基本値へ戻してからカード分を加算する（二重加算しない）
	NormalAttackMultiplier = 1.0f;
	BombMultiplier = 1.0f;
	BombCooldownOverride = -1.0f;
	SandevistanDurationOverride = -1.0f;
	SandevistanCooldownOverride = -1.0f;
	MaxHPBonus = 0.0f;
	FireIntervalOverride = -1.0f;
	DashSpeedMultiplier = 1.0f;
	HomingStrengthMultiplier = 1.0f;
	SandevistanInvincibilityBonus = 0.0f;
	AutoRecoverPerFiveSeconds = 0.0f;
	bAutoRecover = false;
	SafetyNetLevel = 0;
	SafetyNetCooldownValue = 0.0f;

	for (const TPair<FName, int32>& Pair : CardLevels)
	{
		const FDanmakuCardDefinition* Definition = FindCardDefinition(Pair.Key);
		if (!Definition)
		{
			continue;
		}

		const float Value = Definition->GetEffectValue(Pair.Value);
		switch (Definition->Effect)
		{
		case EDanmakuCardEffect::SandevistanDuration:
			SandevistanDurationOverride = Value;
			break;
		case EDanmakuCardEffect::SandevistanCooldown:
			// 未対応: 基本クールタイムが 0 のため効果なし
			break;
		case EDanmakuCardEffect::DashSpeed:
			DashSpeedMultiplier = 1.0f + Value;
			break;
		case EDanmakuCardEffect::SandevistanInvincibility:
			SandevistanInvincibilityBonus = Value;
			break;
		case EDanmakuCardEffect::SandevistanEfficiency:
			// 未対応: 消費システムが存在しない
			break;
		case EDanmakuCardEffect::NormalAttackDamage:
			NormalAttackMultiplier = Value / FMath::Max(0.01f, BaseBulletDamage);
			break;
		case EDanmakuCardEffect::FireRate:
			FireIntervalOverride = 1.0f / FMath::Max(1.0f, Value);
			break;
		case EDanmakuCardEffect::HomingStrength:
			HomingStrengthMultiplier = 1.0f + Value;
			break;
		case EDanmakuCardEffect::BombDamage:
			BombMultiplier = Value / FMath::Max(0.01f, BaseBombDamage);
			break;
		case EDanmakuCardEffect::BombCooldown:
			BombCooldownOverride = Value;
			break;
		case EDanmakuCardEffect::HealOnAcquire:
			break; // 取得時のみ
		case EDanmakuCardEffect::MaxHP:
			MaxHPBonus = BaseMaxHP * Value;
			break;
		case EDanmakuCardEffect::Shield:
			break; // 取得時のみ
		case EDanmakuCardEffect::AutoRecover:
			bAutoRecover = true;
			AutoRecoverPerFiveSeconds = Value;
			break;
		case EDanmakuCardEffect::SafetyNet:
			SafetyNetLevel = Pair.Value;
			SafetyNetCooldownValue = Value;
			break;
		default:
			break;
		}
	}

	ApplyUpgrades();
}

void UDanmakuRogueliteComponent::ApplyAcquireEffects(FName CardID, int32 Level)
{
	const FDanmakuCardDefinition* Definition = FindCardDefinition(CardID);
	ADanmakuCharacter* Player = GetPlayer();
	if (!Definition || !Player)
	{
		return;
	}

	const float Value = Definition->GetEffectValue(Level);
	switch (Definition->Effect)
	{
	case EDanmakuCardEffect::HealOnAcquire:
		Player->CurrentHP = FMath::Min(Player->MaxHP, Player->CurrentHP + Player->MaxHP * Value);
		PlayCardVFX(TEXT("Card_Heal"), FLinearColor(0.2f, 1.0f, 0.6f, 1.0f));
		break;
	case EDanmakuCardEffect::Shield:
		ShieldMax = Value;
		Shield = Value;
		PlayCardVFX(TEXT("Card_Shield"), FLinearColor(0.2f, 0.8f, 1.0f, 1.0f));
		break;
	case EDanmakuCardEffect::SafetyNet:
		bSafetyNetArmed = true;
		break;
	default:
		break;
	}

	PlayCardVFX(TEXT("Card_Upgrade"), FLinearColor(1.0f, 0.9f, 0.3f, 1.0f));
}

void UDanmakuRogueliteComponent::ApplyCardChoice(FName CardID)
{
	if (GetCardLevel(CardID) >= 5)
	{
		return;
	}

	PlayCardVFX(TEXT("Card_Select"), FLinearColor(1.0f, 0.95f, 0.5f, 1.0f));
	SetCardLevel(CardID, GetCardLevel(CardID) + 1);
	ConsumePendingSelection();
}

// =====================================================================
// カード定義・抽選
// =====================================================================

void UDanmakuRogueliteComponent::BuildDefaultCards()
{
	Cards.Reset();

	auto AddCard = [this](const TCHAR* CardId, const TCHAR* Name, EDanmakuCardCategory Category,
		const TCHAR* Description, EDanmakuCardEffect Effect, TArray<float> Values, bool bDisabled = false)
	{
		FDanmakuCardDefinition Definition;
		Definition.CardID = FName(CardId);
		Definition.CardName = Name;
		Definition.Category = Category;
		Definition.Description = Description;
		Definition.Effect = Effect;
		Definition.EffectValues = MoveTemp(Values);
		Definition.bDisabled = bDisabled;
		Cards.Add(Definition);
	};

	// ==== TECHNIQUE（黄） ====
	AddCard(TEXT("ClockAccel"), TEXT("クロック・アクセル"), EDanmakuCardCategory::Technique,
		TEXT("サンデヴィスタンの持続時間を延長"),
		EDanmakuCardEffect::SandevistanDuration, { 6.0f, 7.0f, 8.0f, 9.0f, 10.0f });

	// 基本クールタイムが 0 のため効果なし（未対応・抽選対象外）
	AddCard(TEXT("ClockRecovery"), TEXT("クロック・リカバリー"), EDanmakuCardCategory::Technique,
		TEXT("サンデヴィスタンのクールタイムを短縮（未対応）"),
		EDanmakuCardEffect::SandevistanCooldown, { 0.1f, 0.2f, 0.3f, 0.4f, 0.5f }, true);

	AddCard(TEXT("Overdrive"), TEXT("オーバードライブ"), EDanmakuCardCategory::Technique,
		TEXT("Shift高速移動の速度を上昇"),
		EDanmakuCardEffect::DashSpeed, { 0.05f, 0.10f, 0.15f, 0.20f, 0.25f });

	AddCard(TEXT("PhaseShift"), TEXT("フェイズシフト"), EDanmakuCardCategory::Technique,
		TEXT("サンデヴィスタン終了後の無敵時間を延長"),
		EDanmakuCardEffect::SandevistanInvincibility, { 0.1f, 0.2f, 0.3f, 0.4f, 0.5f });

	// 消費システムが存在しないため効果なし（未対応・抽選対象外）
	AddCard(TEXT("EnergyEfficiency"), TEXT("エネルギー効率化"), EDanmakuCardCategory::Technique,
		TEXT("サンデヴィスタンの使用負担を軽減（未対応）"),
		EDanmakuCardEffect::SandevistanEfficiency, { 0.1f, 0.2f, 0.3f, 0.4f, 0.5f }, true);

	// ==== ATTACK（赤） ====
	AddCard(TEXT("HomingBoost"), TEXT("ホーミング・ブースト"), EDanmakuCardCategory::Attack,
		TEXT("通常攻撃の1発あたりのダメージを増加"),
		EDanmakuCardEffect::NormalAttackDamage, { 2.4f, 2.8f, 3.2f, 3.6f, 4.0f });

	AddCard(TEXT("RapidFire"), TEXT("ラピッド・ファイア"), EDanmakuCardCategory::Attack,
		TEXT("通常攻撃の連射速度を上昇"),
		EDanmakuCardEffect::FireRate, { 21.0f, 22.0f, 23.0f, 24.0f, 25.0f });

	AddCard(TEXT("AimAssist"), TEXT("エイム・アシスト"), EDanmakuCardCategory::Attack,
		TEXT("通常攻撃の追尾性能を強化"),
		EDanmakuCardEffect::HomingStrength, { 0.1f, 0.2f, 0.3f, 0.4f, 0.5f });

	AddCard(TEXT("MasterBoost"), TEXT("マスター・ブースト"), EDanmakuCardCategory::Attack,
		TEXT("ボムのダメージを増加"),
		EDanmakuCardEffect::BombDamage, { 600.0f, 700.0f, 800.0f, 900.0f, 1000.0f });

	AddCard(TEXT("EnergyCompression"), TEXT("エネルギー圧縮"), EDanmakuCardCategory::Attack,
		TEXT("ボムのクールタイムを短縮"),
		EDanmakuCardEffect::BombCooldown, { 27.0f, 24.0f, 21.0f, 18.0f, 15.0f });

	// ==== HEAL（青緑） ====
	AddCard(TEXT("RepairKit"), TEXT("リペア・キット"), EDanmakuCardCategory::Heal,
		TEXT("取得時に最大HPの割合で即時回復"),
		EDanmakuCardEffect::HealOnAcquire, { 0.10f, 0.15f, 0.20f, 0.25f, 0.30f });

	AddCard(TEXT("LifeBoost"), TEXT("ライフ・ブースト"), EDanmakuCardCategory::Heal,
		TEXT("最大HPを増加"),
		EDanmakuCardEffect::MaxHP, { 0.10f, 0.20f, 0.30f, 0.40f, 0.50f });

	AddCard(TEXT("EnergyShield"), TEXT("エネルギーシールド"), EDanmakuCardCategory::Heal,
		TEXT("ダメージを吸収するシールドを付与"),
		EDanmakuCardEffect::Shield, { 100.0f, 150.0f, 200.0f, 250.0f, 300.0f });

	AddCard(TEXT("NanoRegen"), TEXT("ナノリジェネ"), EDanmakuCardCategory::Heal,
		TEXT("5秒ごとに最大HPの割合を自動回復"),
		EDanmakuCardEffect::AutoRecover, { 0.01f, 0.02f, 0.03f, 0.04f, 0.05f });

	AddCard(TEXT("SafetyNet"), TEXT("セーフティネット"), EDanmakuCardCategory::Heal,
		TEXT("HP30%以下で受けるダメージを1回無効化"),
		EDanmakuCardEffect::SafetyNet, { 0.0f, 60.0f, 50.0f, 40.0f, 30.0f });

	UE_LOG(LogTemp, Log, TEXT("Roguelite card pool built: %d cards"), Cards.Num());
}

FDanmakuCardChoice UDanmakuRogueliteComponent::MakeCardChoice(const FDanmakuCardDefinition& Definition) const
{
	FDanmakuCardChoice Choice;
	Choice.CardID = Definition.CardID;
	Choice.CardName = Definition.CardName;
	Choice.Category = Definition.Category;
	Choice.Description = Definition.Description;
	Choice.CurrentLevel = GetCardLevel(Definition.CardID);
	Choice.NextLevel = FMath::Min(Choice.CurrentLevel + 1, Definition.MaxLevel);
	Choice.CurrentValue = Definition.GetEffectValue(Choice.CurrentLevel);
	Choice.NextValue = Definition.GetEffectValue(Choice.NextLevel);
	Choice.bMaxLevel = Definition.IsMaxLevel(Choice.CurrentLevel);
	return Choice;
}

TArray<FDanmakuCardChoice> UDanmakuRogueliteComponent::DrawCardChoices(int32 Count)
{
	TArray<FDanmakuCardChoice> Choices;
	TArray<FName> UsedIds;

	const int32 Desired = FMath::Max(1, Count);
	int32 Guard = 0;

	while (Choices.Num() < Desired && Guard < 200)
	{
		++Guard;

		// カテゴリーは均等抽選（連続回避などの補正は入れない）
		const EDanmakuCardCategory Category =
			static_cast<EDanmakuCardCategory>(FMath::RandRange(0, 2));

		auto GatherCandidates = [this, &UsedIds](EDanmakuCardCategory InCategory,
			TArray<const FDanmakuCardDefinition*>& Out)
		{
			for (const FDanmakuCardDefinition& Definition : Cards)
			{
				if (Definition.bDisabled || Definition.Category != InCategory)
				{
					continue;
				}
				if (UsedIds.Contains(Definition.CardID))
				{
					continue; // 同一カードの重複表示を禁止
				}
				if (Definition.IsMaxLevel(GetCardLevel(Definition.CardID)))
				{
					continue; // Lv5 は抽選対象外
				}
				Out.Add(&Definition);
			}
		};

		TArray<const FDanmakuCardDefinition*> Candidates;
		GatherCandidates(Category, Candidates);

		// そのカテゴリーに候補が無ければ残りのカテゴリーから補完
		if (Candidates.Num() == 0)
		{
			for (uint8 Index = 0; Index < 3; ++Index)
			{
				GatherCandidates(static_cast<EDanmakuCardCategory>(Index), Candidates);
			}
		}

		if (Candidates.Num() == 0)
		{
			break; // 全カードが Lv5（または無効）
		}

		const FDanmakuCardDefinition* Pick = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
		UsedIds.Add(Pick->CardID);
		Choices.Add(MakeCardChoice(*Pick));
	}

	return Choices;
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

void UDanmakuRogueliteComponent::SetAutoRecover(bool bEnabled, float HealPerFiveSeconds)
{
	bAutoRecover = bEnabled;
	AutoRecoverPerFiveSeconds = FMath::Max(0.0f, HealPerFiveSeconds);
	RegenAccumulator = 0.0f;
	SetComponentTickEnabled(bRunActive && bAutoRecover);
}

float UDanmakuRogueliteComponent::AbsorbDamage(float DamageAmount)
{
	if (DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	// セーフティネット: HP30%以下なら1回だけ完全無効化
	if (TryTriggerSafetyNet())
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
		LastBossHP = Boss->GetCurrentHP();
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
		LastBossHP = CurrentHealth;
		EndRogueliteRun();
		return;
	}

	// HP の差分＝実際に与えたダメージのみを累計する
	if (LastBossHP >= 0.0f && CurrentHealth < LastBossHP)
	{
		AddBossDamage(LastBossHP - CurrentHealth);
	}
	LastBossHP = CurrentHealth;
}

void UDanmakuRogueliteComponent::AddBossDamage(float Damage)
{
	if (Damage <= 0.0f || !bRunActive || DamagePerSelection <= 0.0f)
	{
		return;
	}

	AccumulatedBossDamage += Damage;

	// 1,000 ごとに選択権を付与。1回の攻撃で複数閾値を超えても失わない。
	const int32 ThresholdsReached = FMath::FloorToInt(AccumulatedBossDamage / DamagePerSelection);
	bool bChanged = false;
	while (CardSelectionsGranted < ThresholdsReached)
	{
		++CardSelectionsGranted;
		++PendingCardSelections;
		bChanged = true;
	}

	if (bChanged)
	{
		OnCardSelectionsChanged.Broadcast();
		UE_LOG(LogTemp, Log, TEXT("Card selection granted (pending %d, accumulated %.0f)"),
			PendingCardSelections, AccumulatedBossDamage);
	}
}

void UDanmakuRogueliteComponent::ConsumePendingSelection()
{
	if (PendingCardSelections > 0)
	{
		--PendingCardSelections;
		OnCardSelectionsChanged.Broadcast();
	}
}

bool UDanmakuRogueliteComponent::HasDrawableCards() const
{
	for (const FDanmakuCardDefinition& Definition : Cards)
	{
		if (!Definition.bDisabled && !Definition.IsMaxLevel(GetCardLevel(Definition.CardID)))
		{
			return true;
		}
	}
	return false;
}

void UDanmakuRogueliteComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bRunActive || !bAutoRecover)
	{
		return;
	}

	ADanmakuCharacter* Player = GetPlayer();
	if (!Player)
	{
		return;
	}

	// 5秒ごとに最大HPの割合を回復（ポーズ中は DeltaTime が進まないため停止する）
	RegenAccumulator += DeltaTime;
	if (RegenAccumulator >= 5.0f)
	{
		RegenAccumulator -= 5.0f;
		if (Player->CurrentHP > 0.0f && Player->CurrentHP < Player->MaxHP)
		{
			Player->CurrentHP = FMath::Min(Player->MaxHP,
				Player->CurrentHP + Player->MaxHP * AutoRecoverPerFiveSeconds);
		}
	}
}

float UDanmakuRogueliteComponent::GetSafetyNetCooldownRemaining() const
{
	if (SafetyNetLevel <= 0 || bSafetyNetArmed)
	{
		return 0.0f;
	}
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}
	return FMath::Max(0.0f, SafetyNetReadyTime - static_cast<float>(World->GetTimeSeconds()));
}

bool UDanmakuRogueliteComponent::TryTriggerSafetyNet()
{
	if (SafetyNetLevel <= 0 || !bRunActive)
	{
		return false;
	}

	ADanmakuCharacter* Player = GetPlayer();
	UWorld* World = GetWorld();
	if (!Player || !World || Player->MaxHP <= 0.0f)
	{
		return false;
	}

	// HP が最大HPの30%以下のときのみ発動
	if (Player->CurrentHP > Player->MaxHP * 0.3f)
	{
		return false;
	}

	const double Now = World->GetTimeSeconds();

	// クールタイム経過後に再装填（Lv1 は一度きりなので再装填しない）
	if (!bSafetyNetArmed)
	{
		if (SafetyNetCooldownValue > 0.0f && Now >= SafetyNetReadyTime)
		{
			bSafetyNetArmed = true;
		}
		else
		{
			return false;
		}
	}

	// 発動: ダメージを完全無効化（HP・シールドは減らさない）
	bSafetyNetArmed = false;
	if (SafetyNetCooldownValue > 0.0f)
	{
		SafetyNetReadyTime = Now + SafetyNetCooldownValue;
	}

	PlayCardVFX(TEXT("Card_SafetyNet"), FLinearColor(0.3f, 1.0f, 0.9f, 1.0f));
	UE_LOG(LogTemp, Log, TEXT("Safety net triggered (cooldown %.0fs)"), SafetyNetCooldownValue);
	return true;
}

void UDanmakuRogueliteComponent::PlayCardVFX(const TCHAR* EffectId, const FLinearColor& Color)
{
	ADanmakuCharacter* Player = GetPlayer();
	if (!Player)
	{
		return;
	}
	if (UDanmakuVFXComponent* VFX = Player->GetVFXComponent())
	{
		VFX->PlayEffectWithColor(FName(EffectId), Color);
	}
}
