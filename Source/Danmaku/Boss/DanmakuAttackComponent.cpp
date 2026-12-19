#include "Boss/DanmakuAttackComponent.h"

#include "Boss/Attacks/DanmakuAttackBase.h"
#include "Boss/Attacks/DanmakuAttackCircle.h"
#include "Boss/Attacks/DanmakuAttackDiagonal.h"
#include "Boss/Attacks/DanmakuAttackFan.h"
#include "Boss/Attacks/DanmakuAttackFinal.h"
#include "Boss/Attacks/DanmakuAttackGrid.h"
#include "Boss/Attacks/DanmakuAttackLargeRing.h"
#include "Boss/Attacks/DanmakuAttackLaser.h"
#include "Boss/Attacks/DanmakuAttackPentagram.h"
#include "Boss/Attacks/DanmakuAttackSpiral.h"
#include "Boss/Attacks/DanmakuAttackSpecialSpiral.h"
#include "Boss/DanmakuBoss.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Projectile/DanmakuBullet.h"
#include "TimerManager.h"
#include "UObject/UObjectGlobals.h"
#include "World/DanmakuMagicCircle.h"

UDanmakuAttackComponent::UDanmakuAttackComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	UDanmakuAttackFan* DefaultFan = CreateDefaultSubobject<UDanmakuAttackFan>(TEXT("DefaultFan"));
	if (DefaultFan)
	{
		Attacks.Add(DefaultFan);
	}

	UDanmakuAttackLaser* DefaultLaser = CreateDefaultSubobject<UDanmakuAttackLaser>(TEXT("DefaultLaser"));
	if (DefaultLaser)
	{
		Attacks.Add(DefaultLaser);
	}

	UDanmakuAttackCircle* DefaultCircle = CreateDefaultSubobject<UDanmakuAttackCircle>(TEXT("DefaultCircle"));
	if (DefaultCircle)
	{
		Attacks.Add(DefaultCircle);
	}

	UDanmakuAttackSpiral* DefaultSpiral = CreateDefaultSubobject<UDanmakuAttackSpiral>(TEXT("DefaultSpiral"));
	if (DefaultSpiral)
	{
		Attacks.Add(DefaultSpiral);
	}

	// 段階スケジュール用テンプレート
	GridTemplate = CreateDefaultSubobject<UDanmakuAttackGrid>(TEXT("GridTemplate"));
	if (UDanmakuAttackGrid* WideGrid = CreateDefaultSubobject<UDanmakuAttackGrid>(TEXT("GridWideTemplate")))
	{
		// 第二形態以降は横20列の格子を使う
		WideGrid->Columns = 20;
		GridWideTemplate = WideGrid;
	}
	DiagonalTemplate = CreateDefaultSubobject<UDanmakuAttackDiagonal>(TEXT("DiagonalTemplate"));
	FanTemplate = CreateDefaultSubobject<UDanmakuAttackFan>(TEXT("FanTemplate"));
	CircleTemplate = CreateDefaultSubobject<UDanmakuAttackCircle>(TEXT("CircleTemplate"));
	LargeRingTemplate = CreateDefaultSubobject<UDanmakuAttackLargeRing>(TEXT("LargeRingTemplate"));
	LaserTemplate = CreateDefaultSubobject<UDanmakuAttackLaser>(TEXT("LaserTemplate"));
	SpiralTemplate = CreateDefaultSubobject<UDanmakuAttackSpiral>(TEXT("SpiralTemplate"));
	SpecialSpiralTemplate = CreateDefaultSubobject<UDanmakuAttackSpecialSpiral>(TEXT("SpecialSpiralTemplate"));
	PentagramTemplate = CreateDefaultSubobject<UDanmakuAttackPentagram>(TEXT("PentagramTemplate"));
	FinalAttackTemplate = CreateDefaultSubobject<UDanmakuAttackFinal>(TEXT("FinalAttackTemplate"));

	// 強化必殺技テンプレート（各形態の開幕攻撃終了後にループ）
	EnhancedSpiralTemplate = CreateDefaultSubobject<UDanmakuAttackSpecialSpiral>(TEXT("EnhancedSpiralTemplate"));
	if (UDanmakuAttackSpecialSpiral* EnhancedSpiral = Cast<UDanmakuAttackSpecialSpiral>(EnhancedSpiralTemplate))
	{
		EnhancedSpiral->SpiralArms = 8;
		EnhancedSpiral->SpiralRotationStep = 9.0f;
		EnhancedSpiral->ArmSpeedVariation = 0.15f;
		EnhancedSpiral->bAlternateRotation = true;
		EnhancedSpiral->RotationFlipBursts = 20;
		EnhancedSpiral->Interval = 0.04f;
		EnhancedSpiral->BurstCount = 100;
		EnhancedSpiral->CurvedPerBurst = 10;
		EnhancedSpiral->CurvedTurnRate = 70.0f;
		EnhancedSpiral->CurvedTurnPeriod = 0.6f;
	}

	EnhancedPentagramTemplate = CreateDefaultSubobject<UDanmakuAttackPentagram>(TEXT("EnhancedPentagramTemplate"));
	if (UDanmakuAttackPentagram* EnhancedPentagram = Cast<UDanmakuAttackPentagram>(EnhancedPentagramTemplate))
	{
		EnhancedPentagram->BladeBulletCount = 24;
		EnhancedPentagram->BladeRotationSpeed = 140.0f;
		EnhancedPentagram->bAlternateOrbitDirection = true;
		EnhancedPentagram->BladeOrbitDuration = 1.8f;
		EnhancedPentagram->BladeLaunchSpeed = 520.0f;
		EnhancedPentagram->Interval = 0.045f;
		EnhancedPentagram->BurstCount = 130;
		EnhancedPentagram->ContinuousArmsStart = 5;
		EnhancedPentagram->ContinuousArmsEnd = 10;
		EnhancedPentagram->ContinuousSpeedStart = 500.0f;
		EnhancedPentagram->ContinuousSpeedEnd = 800.0f;
	}

	EnhancedFinalTemplate = CreateDefaultSubobject<UDanmakuAttackFinal>(TEXT("EnhancedFinalTemplate"));
	if (UDanmakuAttackFinal* EnhancedFinal = Cast<UDanmakuAttackFinal>(EnhancedFinalTemplate))
	{
		EnhancedFinal->Interval = 0.08f;
		EnhancedFinal->LaserCount = 2;
		EnhancedFinal->LaserSpreadAngle = 70.0f;
		EnhancedFinal->LaserChargeTime = 1.4f;
		EnhancedFinal->LaserDuration = 1.6f;
		EnhancedFinal->StarVolleys = 14;
		EnhancedFinal->NeedleVolleys = 14;
		EnhancedFinal->ComboVolleys = 12;
		EnhancedFinal->StarBulletCount = 16;
		EnhancedFinal->NeedleBulletCount = 32;
	}

	MagicCircleClass = ADanmakuMagicCircle::StaticClass();
}

void UDanmakuAttackComponent::BeginPlay()
{
	Super::BeginPlay();

	EnsureDefaultAttacks();
	EnsureDefaultPhases();
	SetComponentTickEnabled(bShowDebug);

	if (bAutoStart)
	{
		if (bUsePhaseSystem)
		{
			StartPhaseSystem();
		}
		else
		{
			StartAttackLoop();
		}
	}
}

void UDanmakuAttackComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopPhaseSystem();

	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(AttackTimer);
		TimerManager.ClearTimer(WaitTimer);
	}

	Super::EndPlay(EndPlayReason);
}

ADanmakuBoss* UDanmakuAttackComponent::GetBoss() const
{
	return Cast<ADanmakuBoss>(GetOwner());
}

// =====================================================================
// 従来のランダム攻撃ループ
// =====================================================================

void UDanmakuAttackComponent::EnsureDefaultAttacks()
{
	if (Attacks.Num() == 0)
	{
		UDanmakuAttackFan* Fan = NewObject<UDanmakuAttackFan>(this);
		if (Fan)
		{
			Attacks.Add(Fan);
		}
		UDanmakuAttackLaser* Laser = NewObject<UDanmakuAttackLaser>(this);
		if (Laser)
		{
			Attacks.Add(Laser);
		}
		UDanmakuAttackCircle* Circle = NewObject<UDanmakuAttackCircle>(this);
		if (Circle)
		{
			Attacks.Add(Circle);
		}
	}

	// 既存のBP配列に螺旋が無い場合も追加して、螺旋攻撃が必ず使われるようにする
	bool bHasSpiral = false;
	for (const TObjectPtr<UDanmakuAttackBase>& Attack : Attacks)
	{
		if (Cast<UDanmakuAttackSpiral>(Attack.Get()))
		{
			bHasSpiral = true;
			break;
		}
	}
	if (!bHasSpiral)
	{
		UDanmakuAttackSpiral* Spiral = NewObject<UDanmakuAttackSpiral>(this);
		if (Spiral)
		{
			Attacks.Add(Spiral);
		}
	}
}

int32 UDanmakuAttackComponent::SelectNextAttackIndex() const
{
	if (Attacks.Num() == 0)
	{
		return INDEX_NONE;
	}

	float TotalWeight = 0.0f;
	for (const TObjectPtr<UDanmakuAttackBase>& Attack : Attacks)
	{
		if (Attack)
		{
			TotalWeight += FMath::Max(0.0f, Attack->Weight);
		}
	}

	// 重みが全て0の場合は順番に実行
	if (TotalWeight <= 0.0f)
	{
		return (CurrentAttackIndex + 1) % Attacks.Num();
	}

	float Roll = FMath::FRandRange(0.0f, TotalWeight);
	for (int32 Index = 0; Index < Attacks.Num(); ++Index)
	{
		if (!Attacks[Index])
		{
			continue;
		}
		Roll -= FMath::Max(0.0f, Attacks[Index]->Weight);
		if (Roll <= 0.0f)
		{
			return Index;
		}
	}

	return Attacks.Num() - 1;
}

void UDanmakuAttackComponent::StartAttackLoop()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();
	TimerManager.ClearTimer(AttackTimer);
	TimerManager.ClearTimer(WaitTimer);

	CurrentAttackIndex = -1;
	bAttacking = false;

	if (InitialDelay > 0.0f)
	{
		TimerManager.SetTimer(WaitTimer, this, &UDanmakuAttackComponent::StartNextAttack, InitialDelay, false);
	}
	else
	{
		StartNextAttack();
	}
}

void UDanmakuAttackComponent::StopAttackLoop()
{
	if (bUsePhaseSystem)
	{
		StopPhaseSystem();
	}

	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(AttackTimer);
		TimerManager.ClearTimer(WaitTimer);
	}

	if (CurrentAttack)
	{
		CurrentAttack->EndAttack();
		CurrentAttack = nullptr;
	}
	bAttacking = false;
}

void UDanmakuAttackComponent::StartNextAttack()
{
	if (bAttacking || Attacks.Num() == 0)
	{
		return;
	}

	CurrentAttackIndex = SelectNextAttackIndex();
	CurrentAttack = Attacks[CurrentAttackIndex];
	if (!CurrentAttack)
	{
		return;
	}

	bAttacking = true;
	CurrentAttack->BeginAttack(GetBoss());

	if (UWorld* World = GetWorld())
	{
		const float Duration = FMath::Max(0.05f, CurrentAttack->GetDuration());
		World->GetTimerManager().SetTimer(AttackTimer, this, &UDanmakuAttackComponent::FinishCurrentAttack, Duration, false);
	}

	UE_LOG(LogTemp, Log, TEXT("Boss attack start: %s"), *CurrentAttack->GetAttackName());
}

void UDanmakuAttackComponent::FinishCurrentAttack()
{
	if (!CurrentAttack)
	{
		bAttacking = false;
		return;
	}

	const float PostWait = FMath::Max(0.05f, CurrentAttack->PostWait);
	UE_LOG(LogTemp, Log, TEXT("Boss attack end: %s"), *CurrentAttack->GetAttackName());

	CurrentAttack->EndAttack();
	CurrentAttack = nullptr;
	bAttacking = false;

	if (bLoop)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(WaitTimer, this, &UDanmakuAttackComponent::StartNextAttack, PostWait, false);
		}
	}
}

// =====================================================================
// HP段階システム
// =====================================================================

void UDanmakuAttackComponent::EnsureDefaultPhases()
{
	if (Phases.Num() > 0)
	{
		return;
	}

	// 既存 Attacks に同じ型の攻撃があれば、BPで調整済みのインスタンスをテンプレートとして流用する
	auto Resolve = [this](UDanmakuAttackBase* InTemplate) -> UDanmakuAttackBase*
	{
		if (!InTemplate)
		{
			return nullptr;
		}
		for (const TObjectPtr<UDanmakuAttackBase>& Existing : Attacks)
		{
			if (Existing && Existing->GetClass() == InTemplate->GetClass())
			{
				return Existing.Get();
			}
		}
		return InTemplate;
	};

	GridTemplate = Resolve(GridTemplate);
	DiagonalTemplate = Resolve(DiagonalTemplate);
	FanTemplate = Resolve(FanTemplate);
	CircleTemplate = Resolve(CircleTemplate);
	LargeRingTemplate = Resolve(LargeRingTemplate);
	LaserTemplate = Resolve(LaserTemplate);
	SpiralTemplate = Resolve(SpiralTemplate);

	auto AddEntryTo = [](TArray<FDanmakuScheduleEntry>& Entries, UDanmakuAttackBase* InTemplate, float Time)
	{
		if (!InTemplate)
		{
			return;
		}
		FDanmakuScheduleEntry Entry;
		Entry.AttackTemplate = InTemplate;
		Entry.StartTime = Time;
		Entries.Add(Entry);
	};
	auto AddEntry = [&AddEntryTo](FDanmakuPhaseConfig& Phase, UDanmakuAttackBase* InTemplate, float Time)
	{
		AddEntryTo(Phase.Schedule, InTemplate, Time);
	};
	auto AddEnhanced = [&AddEntryTo](FDanmakuPhaseConfig& Phase, UDanmakuAttackBase* InTemplate, float Time)
	{
		AddEntryTo(Phase.EnhancedSchedule, InTemplate, Time);
	};

	// ---- 第1段階: HP 10000〜7001 ----
	FDanmakuPhaseConfig Phase1;
	Phase1.PhaseName = TEXT("Phase 1 - Lattice");
	Phase1.EnterAtHPPercent = 1.0f;
	Phase1.CycleDuration = 9.0f;
	Phase1.RestTime = 3.0f;
	AddEntry(Phase1, GridTemplate, 0.0f);
	AddEntry(Phase1, SpiralTemplate, 1.5f);
	AddEntry(Phase1, FanTemplate, 3.0f);
	AddEntry(Phase1, GridTemplate, 6.0f);
	Phases.Add(Phase1);

	// ---- 第2段階: HP 7000〜5001 ----
	FDanmakuPhaseConfig Phase2;
	Phase2.PhaseName = TEXT("Phase 2 - Crossing");
	Phase2.EnterAtHPPercent = 0.70f;
	Phase2.CycleDuration = 12.0f;
	Phase2.RestTime = 3.0f;
	// 移行直後に特殊攻撃（螺旋＋湾曲）を2回行ってから通常弾幕へ
	Phase2.bSpecialSequence = true;
	Phase2.MaxSpecialAttackCount = 2;
	Phase2.SpecialAttackDelay = 1.2f;
	Phase2.SpecialAttackInterval = 0.8f;
	Phase2.SpecialAttackTemplates.Add(SpecialSpiralTemplate);
	AddEntry(Phase2, DiagonalTemplate, 0.0f);
	AddEntry(Phase2, CircleTemplate, 3.0f);
	AddEntry(Phase2, GridWideTemplate, 6.0f);
	AddEntry(Phase2, DiagonalTemplate, 9.0f);
	AddEntry(Phase2, CircleTemplate, 9.0f);
	// 開幕攻撃後は強化螺旋のみ（通常攻撃なし）
	Phase2.EnhancedCycleDuration = 8.0f;
	Phase2.EnhancedRestTime = 0.5f;
	AddEnhanced(Phase2, EnhancedSpiralTemplate, 0.0f);
	AddEnhanced(Phase2, EnhancedSpiralTemplate, 2.5f);
	Phases.Add(Phase2);

	// ---- 第3段階: HP 5000〜2501 ----
	FDanmakuPhaseConfig Phase3;
	Phase3.PhaseName = TEXT("Phase 3 - Heavy Orbs");
	Phase3.EnterAtHPPercent = 0.50f;
	Phase3.CycleDuration = 12.0f;
	Phase3.RestTime = 3.0f;
	// 移行直後に五芒星魔法陣の特殊攻撃を1回行ってから通常弾幕へ
	Phase3.bSpecialSequence = true;
	Phase3.MaxSpecialAttackCount = 1;
	Phase3.SpecialAttackDelay = 1.2f;
	Phase3.SpecialSequenceEndDelay = 1.4f;
	Phase3.MagicCircleClassOverride = ADanmakuPentagramCircle::StaticClass();
	Phase3.SpecialAttackTemplates.Add(PentagramTemplate);
	AddEntry(Phase3, LargeRingTemplate, 0.0f);
	AddEntry(Phase3, DiagonalTemplate, 3.0f);
	AddEntry(Phase3, LaserTemplate, 6.0f);
	AddEntry(Phase3, FanTemplate, 9.0f);
	AddEntry(Phase3, LargeRingTemplate, 9.0f);
	// 開幕攻撃後は強化五芒星のみ（通常攻撃なし）
	Phase3.MagicCircleRotationScale = 1.5f;
	Phase3.EnhancedCycleDuration = 7.5f;
	Phase3.EnhancedRestTime = 0.5f;
	AddEnhanced(Phase3, EnhancedPentagramTemplate, 0.0f);
	AddEnhanced(Phase3, EnhancedPentagramTemplate, 3.0f);
	Phases.Add(Phase3);

	// ---- 第4段階: HP 2500〜0 ----
	FDanmakuPhaseConfig Phase4;
	Phase4.PhaseName = TEXT("Phase 4 - Final");
	Phase4.EnterAtHPPercent = 0.25f;
	Phase4.CycleDuration = 12.0f;
	Phase4.RestTime = 2.0f;
	// 移行直後に最終形態の大規模複合弾幕を1回行ってから通常弾幕へ
	Phase4.bSpecialSequence = true;
	Phase4.MaxSpecialAttackCount = 1;
	Phase4.SpecialAttackDelay = 1.4f;
	Phase4.SpecialSequenceEndDelay = 1.6f;
	Phase4.MagicCircleClassOverride = ADanmakuPentagramCircle::StaticClass();
	Phase4.SpecialAttackTemplates.Add(FinalAttackTemplate);
	AddEntry(Phase4, GridWideTemplate, 0.0f);
	AddEntry(Phase4, DiagonalTemplate, 2.0f);
	AddEntry(Phase4, LargeRingTemplate, 4.0f);
	AddEntry(Phase4, CircleTemplate, 6.0f);
	AddEntry(Phase4, LaserTemplate, 8.0f);
	// 複合攻撃: 全パターン同時
	AddEntry(Phase4, GridWideTemplate, 10.0f);
	AddEntry(Phase4, DiagonalTemplate, 10.0f);
	AddEntry(Phase4, FanTemplate, 10.0f);
	AddEntry(Phase4, CircleTemplate, 10.0f);
	AddEntry(Phase4, LargeRingTemplate, 10.0f);
	AddEntry(Phase4, LaserTemplate, 10.0f);
	// 開幕攻撃後は強化複合必殺技のみ（通常攻撃なし）
	Phase4.MagicCircleRotationScale = 1.5f;
	Phase4.EnhancedCycleDuration = 9.0f;
	Phase4.EnhancedRestTime = 0.5f;
	AddEnhanced(Phase4, EnhancedFinalTemplate, 0.0f);
	AddEnhanced(Phase4, EnhancedFinalTemplate, 4.5f);
	Phases.Add(Phase4);
}

int32 UDanmakuAttackComponent::EvaluatePhaseIndex(float HPPercent) const
{
	// 配列はしきい値の降順を想定。後ろ（高段階）から見て最初に一致した段階を返す。
	for (int32 Index = Phases.Num() - 1; Index >= 0; --Index)
	{
		if (HPPercent <= Phases[Index].EnterAtHPPercent + KINDA_SMALL_NUMBER)
		{
			return Index;
		}
	}
	return 0;
}

void UDanmakuAttackComponent::StartPhaseSystem()
{
	ADanmakuBoss* Boss = GetBoss();
	if (!Boss)
	{
		return;
	}

	bPhaseSystemActive = true;

	Boss->OnBossHealthChanged.RemoveDynamic(this, &UDanmakuAttackComponent::HandleBossHealthChanged);
	Boss->OnBossHealthChanged.AddDynamic(this, &UDanmakuAttackComponent::HandleBossHealthChanged);

	const float HPPercent = Boss->GetMaxHP() > 0.0f
		? FMath::Clamp(Boss->GetCurrentHP() / Boss->GetMaxHP(), 0.0f, 1.0f)
		: 1.0f;
	CurrentPhaseIndex = EvaluatePhaseIndex(HPPercent);
	NotifyPhaseChanged();

	UE_LOG(LogTemp, Log, TEXT("Phase system start: %s (HP %.1f%%)"), *GetCurrentPhaseName(), HPPercent * 100.0f);

	if (InitialDelay > 0.0f)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(PhasePauseTimer, this,
				&UDanmakuAttackComponent::StartCurrentPhaseSchedule, InitialDelay, false);
		}
	}
	else
	{
		StartCurrentPhaseSchedule();
	}
}

void UDanmakuAttackComponent::StopPhaseSystem()
{
	bPhaseSystemActive = false;
	ClearPhaseTimers();
	StopAllManagedAttacks();

	if (ADanmakuBoss* Boss = GetBoss())
	{
		Boss->OnBossHealthChanged.RemoveDynamic(this, &UDanmakuAttackComponent::HandleBossHealthChanged);
	}
}

void UDanmakuAttackComponent::HandleBossHealthChanged(float CurrentHealth, float MaxHealth)
{
	if (!bPhaseSystemActive || CurrentHealth <= 0.0f)
	{
		return;
	}

	ADanmakuBoss* Boss = GetBoss();
	if (Boss && Boss->IsDefeated())
	{
		return;
	}

	const float HPPercent = MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f;
	const int32 NewPhaseIndex = EvaluatePhaseIndex(HPPercent);

	// 同じ段階への重複移行を防止（段階は下がる一方）
	if (NewPhaseIndex > CurrentPhaseIndex)
	{
		TransitionToPhase(NewPhaseIndex);
	}
}

void UDanmakuAttackComponent::TransitionToPhase(int32 NewPhaseIndex, bool bForce)
{
	if (!Phases.IsValidIndex(NewPhaseIndex))
	{
		return;
	}
	if (!bForce && NewPhaseIndex <= CurrentPhaseIndex)
	{
		return;
	}

	CurrentPhaseIndex = NewPhaseIndex;
	bRunningEnhancedLoop = false;
	CurrentAttackMode = EDanmakuAttackMode::NormalAttack;
	ClearPhaseTimers();
	StopAllManagedAttacks();

	if (bClearBulletsOnPhaseChange)
	{
		if (ADanmakuBoss* Boss = GetBoss())
		{
			Boss->ClearAllEnemyProjectiles();
		}
	}

	NotifyPhaseChanged();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 第二形態・第三形態の特殊攻撃シーケンスはそれぞれ一度だけ開始する
	const FDanmakuPhaseConfig& Phase = Phases[CurrentPhaseIndex];
	const bool bAlreadyPlayed =
		(CurrentPhaseIndex == 1 && bHasStartedSecondPhase) ||
		(CurrentPhaseIndex == 2 && bHasStartedThirdPhase) ||
		(CurrentPhaseIndex == 3 && bHasStartedFinalPhase);
	const bool bRunSpecial = Phase.bSpecialSequence && !bAlreadyPlayed;
	if (bRunSpecial)
	{
		bHasStartedSecondPhase = true;
		if (PhaseTransitionPause > 0.0f)
		{
			World->GetTimerManager().SetTimer(PhasePauseTimer, this,
				&UDanmakuAttackComponent::StartSpecialSequence, PhaseTransitionPause, false);
		}
		else
		{
			StartSpecialSequence();
		}
	}
	else if (PhaseTransitionPause > 0.0f)
	{
		World->GetTimerManager().SetTimer(PhasePauseTimer, this,
			&UDanmakuAttackComponent::StartCurrentPhaseSchedule, PhaseTransitionPause, false);
	}
	else
	{
		StartCurrentPhaseSchedule();
	}
}

void UDanmakuAttackComponent::StartSpecialSequence()
{
	if (!bPhaseSystemActive || !Phases.IsValidIndex(CurrentPhaseIndex))
	{
		return;
	}

	ADanmakuBoss* Boss = GetBoss();
	UWorld* World = GetWorld();
	if (!Boss || !World)
	{
		return;
	}

	bSpecialSequenceActive = true;
	CurrentAttackMode = EDanmakuAttackMode::OpeningSpecialAttack;
	SpecialAttackCount = 0;

	// 形態ごとの管理フラグ（第二形態と第三形態を混同しない）
	if (CurrentPhaseIndex == 1)
	{
		bHasStartedSecondPhase = true;
	}
	else if (CurrentPhaseIndex == 2)
	{
		bHasStartedThirdPhase = true;
		bIsThirdPhaseSpecialActive = true;
		bHasFinishedThirdPhaseSpecial = false;
	}
	else if (CurrentPhaseIndex == 3)
	{
		bHasStartedFinalPhase = true;
		bIsFinalSpecialActive = true;
		bHasFinishedFinalSpecial = false;
	}

	// ボスの足元に魔法陣を表示（段階ごとにクラスを上書き可能）
	if (!ActiveMagicCircle)
	{
		const FDanmakuPhaseConfig& Phase = Phases[CurrentPhaseIndex];
		FActorSpawnParameters Params;
		Params.Owner = Boss;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector Location = Boss->GetActorLocation() - FVector(0.0f, 0.0f, 140.0f);
		UClass* ClassToSpawn = Phase.MagicCircleClassOverride
			? Phase.MagicCircleClassOverride.Get()
			: (MagicCircleClass ? MagicCircleClass.Get() : ADanmakuMagicCircle::StaticClass());
		ActiveMagicCircle = World->SpawnActor<ADanmakuMagicCircle>(
			ClassToSpawn, Location, FRotator::ZeroRotator, Params);
		if (ActiveMagicCircle)
		{
			ActiveMagicCircle->SetFollowTarget(Boss);

			// 段階ごとの回転速度倍率
			const float RotationScale = Phases[CurrentPhaseIndex].MagicCircleRotationScale;
			if (!FMath::IsNearlyEqual(RotationScale, 1.0f))
			{
				ActiveMagicCircle->RotationSpeed *= RotationScale;
				ActiveMagicCircle->PentagramRotationSpeed *= RotationScale;
				ActiveMagicCircle->EnergyRingRotationSpeed *= RotationScale;
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Special attack sequence start (%s)"), *GetCurrentPhaseName());

	const FDanmakuPhaseConfig& Phase = Phases[CurrentPhaseIndex];
	World->GetTimerManager().SetTimer(SpecialTimer, this,
		&UDanmakuAttackComponent::StartSpecialAttack, FMath::Max(0.05f, Phase.SpecialAttackDelay), false);
}

void UDanmakuAttackComponent::StartSpecialAttack()
{
	if (!bSpecialSequenceActive || !Phases.IsValidIndex(CurrentPhaseIndex))
	{
		return;
	}

	ADanmakuBoss* Boss = GetBoss();
	UWorld* World = GetWorld();
	const FDanmakuPhaseConfig& Phase = Phases[CurrentPhaseIndex];
	if (!Boss || !World || Phase.SpecialAttackTemplates.Num() == 0)
	{
		FinishSpecialAttack();
		return;
	}

	UDanmakuAttackBase* Template = Phase.SpecialAttackTemplates[SpecialAttackCount % Phase.SpecialAttackTemplates.Num()];
	UDanmakuAttackBase* Clone = Template ? DuplicateObject<UDanmakuAttackBase>(Template, this) : nullptr;
	if (!Clone)
	{
		FinishSpecialAttack();
		return;
	}

	ManagedAttacks.Add(Clone);
	ActiveSpecialAttack = Clone;
	Clone->BeginAttack(Boss);

	UE_LOG(LogTemp, Warning, TEXT("Special attack %d/%d start: %s"),
		SpecialAttackCount + 1, Phase.MaxSpecialAttackCount, *Clone->GetAttackName());

	World->GetTimerManager().SetTimer(SpecialTimer, this,
		&UDanmakuAttackComponent::FinishSpecialAttack, FMath::Max(0.1f, Clone->GetDuration()), false);
}

void UDanmakuAttackComponent::FinishSpecialAttack()
{
	if (!bSpecialSequenceActive || !Phases.IsValidIndex(CurrentPhaseIndex))
	{
		return;
	}

	if (ActiveSpecialAttack)
	{
		ActiveSpecialAttack->EndAttack();
		ManagedAttacks.Remove(ActiveSpecialAttack);
		ActiveSpecialAttack = nullptr;
	}

	// シーケンスが完全に終わった時点で回数を加算（二重加算しない）
	++SpecialAttackCount;

	const FDanmakuPhaseConfig& Phase = Phases[CurrentPhaseIndex];
	UE_LOG(LogTemp, Warning, TEXT("Special attack finished: %d/%d"), SpecialAttackCount, Phase.MaxSpecialAttackCount);

	if (SpecialAttackCount < Phase.MaxSpecialAttackCount)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(SpecialTimer, this,
				&UDanmakuAttackComponent::StartSpecialAttack, FMath::Max(0.05f, Phase.SpecialAttackInterval), false);
		}
	}
	else
	{
		// 規定回数を完了 → 管理状態を終了し、魔法陣をフェードアウトして次段階へ
		if (CurrentPhaseIndex == 2)
		{
			bIsThirdPhaseSpecialActive = false;
			bHasFinishedThirdPhaseSpecial = true;
		}
		else if (CurrentPhaseIndex == 3)
		{
			bIsFinalSpecialActive = false;
			bHasFinishedFinalSpecial = true;
		}

		// 開幕攻撃終了後: 強化必殺技ループがあればそちらへ移行する
		bRunningEnhancedLoop = Phase.bUseEnhancedLoop && Phase.EnhancedSchedule.Num() > 0;
		CurrentAttackMode = bRunningEnhancedLoop
			? EDanmakuAttackMode::EnhancedSpecialAttack
			: EDanmakuAttackMode::NormalAttack;

		if (ActiveMagicCircle)
		{
			// フェードアウト後は自壊するので参照を手放す
			ActiveMagicCircle->StartFadeOut(Phase.MagicCircleFadeOutDuration);
			ActiveMagicCircle = nullptr;
		}

		StopSpecialSequence();

		if (UWorld* World = GetWorld())
		{
			// 魔法陣のフェードと演出が終わってから通常攻撃を許可する
			World->GetTimerManager().SetTimer(PhasePauseTimer, this,
				&UDanmakuAttackComponent::StartCurrentPhaseSchedule,
				FMath::Max(0.05f, Phase.SpecialSequenceEndDelay), false);
		}
	}
}

void UDanmakuAttackComponent::StopSpecialSequence()
{
	bSpecialSequenceActive = false;
	bIsThirdPhaseSpecialActive = false;
	bIsFinalSpecialActive = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpecialTimer);
	}

	if (ActiveSpecialAttack)
	{
		ActiveSpecialAttack->EndAttack();
		ManagedAttacks.Remove(ActiveSpecialAttack);
		ActiveSpecialAttack = nullptr;
	}

	if (ActiveMagicCircle)
	{
		ActiveMagicCircle->Destroy();
		ActiveMagicCircle = nullptr;
	}
}

void UDanmakuAttackComponent::NotifyPhaseChanged()
{
	const FString PhaseName = GetCurrentPhaseName();
	UE_LOG(LogTemp, Warning, TEXT("Boss phase changed: %s"), *PhaseName);

	// ボス本体の形態変化演出（オーラ色・変化エフェクト）
	if (ADanmakuBoss* Boss = GetBoss())
	{
		Boss->NotifyPhaseVisual(CurrentPhaseIndex);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.5f, FColor::Orange,
			FString::Printf(TEXT("BOSS PHASE %d: %s"), CurrentPhaseIndex + 1, *PhaseName));
	}
}

FString UDanmakuAttackComponent::GetCurrentPhaseName() const
{
	return Phases.IsValidIndex(CurrentPhaseIndex) ? Phases[CurrentPhaseIndex].PhaseName : FString();
}

void UDanmakuAttackComponent::StartCurrentPhaseSchedule()
{
	if (!bPhaseSystemActive || !Phases.IsValidIndex(CurrentPhaseIndex))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FDanmakuPhaseConfig& Phase = Phases[CurrentPhaseIndex];

	// 強化必殺技ループ中は強化スケジュールのみを実行する
	const bool bEnhanced = bRunningEnhancedLoop && Phase.EnhancedSchedule.Num() > 0;
	const TArray<FDanmakuScheduleEntry>& Entries = bEnhanced ? Phase.EnhancedSchedule : Phase.Schedule;

	for (const FDanmakuScheduleEntry& Entry : Entries)
	{
		UDanmakuAttackBase* Template = Entry.AttackTemplate.Get();
		if (!Template)
		{
			continue;
		}

		const int32 Repeats = (Entry.RepeatInterval > 0.0f) ? FMath::Max(1, Entry.RepeatCount) : 1;
		for (int32 Repeat = 0; Repeat < Repeats; ++Repeat)
		{
			// テンプレートを複製して内部状態（タイマー・連射回数）の衝突を防ぐ
			UDanmakuAttackBase* Clone = DuplicateObject<UDanmakuAttackBase>(Template, this);
			if (!Clone)
			{
				continue;
			}
			ManagedAttacks.Add(Clone);

			const float Delay = FMath::Max(0.0f, Entry.StartTime + Repeat * Entry.RepeatInterval);
			FTimerHandle Handle;
			FTimerDelegate Delegate = FTimerDelegate::CreateWeakLambda(this, [this, Clone]()
			{
				StartManagedAttack(Clone);
			});
			World->GetTimerManager().SetTimer(Handle, Delegate, FMath::Max(0.01f, Delay), false);
			ScheduleTimers.Add(Handle);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Phase schedule started: %s%s (%d entries)"),
		*Phase.PhaseName, bEnhanced ? TEXT(" [enhanced]") : TEXT(""), Entries.Num());

	const float Cycle = bEnhanced ? Phase.EnhancedCycleDuration : Phase.CycleDuration;
	const float Rest = bEnhanced ? Phase.EnhancedRestTime : Phase.RestTime;
	World->GetTimerManager().SetTimer(CycleTimer, this, &UDanmakuAttackComponent::RepeatPhaseSchedule,
		FMath::Max(1.0f, Cycle + Rest), false);
}

void UDanmakuAttackComponent::RepeatPhaseSchedule()
{
	if (!bPhaseSystemActive)
	{
		return;
	}

	// 前の周のスケジュール用タイマーはすべて発火済みなので破棄してよい
	ScheduleTimers.Reset();
	StartCurrentPhaseSchedule();
}

void UDanmakuAttackComponent::TriggerAttackTemplate(UDanmakuAttackBase* AttackTemplate)
{
	if (!AttackTemplate || !GetBoss())
	{
		return;
	}

	UDanmakuAttackBase* Clone = DuplicateObject<UDanmakuAttackBase>(AttackTemplate, this);
	if (!Clone)
	{
		return;
	}
	ManagedAttacks.Add(Clone);
	StartManagedAttack(Clone);
}

void UDanmakuAttackComponent::StartManagedAttack(UDanmakuAttackBase* Attack)
{
	if (!bPhaseSystemActive || !Attack)
	{
		return;
	}

	ADanmakuBoss* Boss = GetBoss();
	UWorld* World = GetWorld();
	if (!Boss || !World)
	{
		return;
	}

	Attack->BeginAttack(Boss);
	ActiveAttacks.Add(Attack);

	UE_LOG(LogTemp, Log, TEXT("Phase attack start: %s (%s)"), *Attack->GetAttackName(), *GetCurrentPhaseName());

	FTimerHandle Handle;
	FTimerDelegate Delegate = FTimerDelegate::CreateWeakLambda(this, [this, Attack]()
	{
		FinishManagedAttack(Attack);
	});
	World->GetTimerManager().SetTimer(Handle, Delegate, FMath::Max(0.05f, Attack->GetDuration()), false);
	ActiveAttackTimers.Add(Attack, Handle);
}

void UDanmakuAttackComponent::FinishManagedAttack(UDanmakuAttackBase* Attack)
{
	if (!Attack)
	{
		return;
	}

	Attack->EndAttack();

	if (UWorld* World = GetWorld())
	{
		if (FTimerHandle* Handle = ActiveAttackTimers.Find(Attack))
		{
			World->GetTimerManager().ClearTimer(*Handle);
		}
	}
	ActiveAttackTimers.Remove(Attack);
	ActiveAttacks.Remove(Attack);
	ManagedAttacks.Remove(Attack);

	UE_LOG(LogTemp, Log, TEXT("Phase attack end: %s (%s)"), *Attack->GetAttackName(), *GetCurrentPhaseName());
}

void UDanmakuAttackComponent::StopAllManagedAttacks()
{
	StopSpecialSequence();

	if (UWorld* World = GetWorld())
	{
		for (TPair<UDanmakuAttackBase*, FTimerHandle>& Pair : ActiveAttackTimers)
		{
			World->GetTimerManager().ClearTimer(Pair.Value);
		}
	}
	ActiveAttackTimers.Reset();

	for (const TObjectPtr<UDanmakuAttackBase>& Attack : ActiveAttacks)
	{
		if (Attack)
		{
			Attack->EndAttack();
		}
	}
	ActiveAttacks.Reset();
	ManagedAttacks.Reset();
}

void UDanmakuAttackComponent::ClearPhaseTimers()
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(CycleTimer);
		TimerManager.ClearTimer(PhasePauseTimer);
		TimerManager.ClearTimer(SpecialTimer);
		for (FTimerHandle& Handle : ScheduleTimers)
		{
			TimerManager.ClearTimer(Handle);
		}
	}
	ScheduleTimers.Reset();
}

// =====================================================================
// デバッグ
// =====================================================================

void UDanmakuAttackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bShowDebug)
	{
		return;
	}

	DebugAccum += DeltaTime;
	if (DebugAccum < 0.25f)
	{
		return;
	}
	DebugAccum = 0.0f;

	ADanmakuBoss* Boss = GetBoss();

	int32 BulletCount = 0;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADanmakuBullet> It(World); It; ++It)
		{
			ADanmakuBullet* Bullet = *It;
			if (IsValid(Bullet) && (!Boss || Bullet->GetOwner() == Boss))
			{
				++BulletCount;
			}
		}
	}

	FString ActiveNames;
	for (const TObjectPtr<UDanmakuAttackBase>& Attack : ActiveAttacks)
	{
		if (Attack)
		{
			if (!ActiveNames.IsEmpty())
			{
				ActiveNames += TEXT(", ");
			}
			ActiveNames += Attack->GetAttackName();
		}
	}

	if (GEngine && Boss)
	{
		GEngine->AddOnScreenDebugMessage(101, 0.3f, FColor::Cyan,
			FString::Printf(TEXT("[Boss] HP %.0f / %.0f   Phase %d (%s)   Dead=%s"),
				Boss->GetCurrentHP(), Boss->GetMaxHP(), CurrentPhaseIndex + 1, *GetCurrentPhaseName(),
				Boss->IsDefeated() ? TEXT("YES") : TEXT("NO")));
		GEngine->AddOnScreenDebugMessage(102, 0.3f, FColor::Green,
			FString::Printf(TEXT("[Danmaku] Active: %s   Bullets: %d   Special: %s (%d)"),
				ActiveNames.IsEmpty() ? TEXT("-") : *ActiveNames, BulletCount,
				bSpecialSequenceActive ? TEXT("ON") : TEXT("off"), SpecialAttackCount));
	}
}
