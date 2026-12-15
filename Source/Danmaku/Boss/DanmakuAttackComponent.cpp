#include "Boss/DanmakuAttackComponent.h"

#include "Boss/Attacks/DanmakuAttackBase.h"
#include "Boss/Attacks/DanmakuAttackCircle.h"
#include "Boss/Attacks/DanmakuAttackFan.h"
#include "Boss/Attacks/DanmakuAttackLaser.h"
#include "Boss/Attacks/DanmakuAttackSpiral.h"
#include "Boss/DanmakuBoss.h"
#include "Engine/World.h"
#include "TimerManager.h"

UDanmakuAttackComponent::UDanmakuAttackComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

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
}

void UDanmakuAttackComponent::BeginPlay()
{
	Super::BeginPlay();

	EnsureDefaultAttacks();

	if (bAutoStart)
	{
		StartAttackLoop();
	}
}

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
	for (const UDanmakuAttackBase* Attack : Attacks)
	{
		if (Cast<UDanmakuAttackSpiral>(Attack))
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

ADanmakuBoss* UDanmakuAttackComponent::GetBoss() const
{
	return Cast<ADanmakuBoss>(GetOwner());
}

int32 UDanmakuAttackComponent::SelectNextAttackIndex() const
{
	if (Attacks.Num() == 0)
	{
		return INDEX_NONE;
	}

	float TotalWeight = 0.0f;
	for (const UDanmakuAttackBase* Attack : Attacks)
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
	UWorld* World = GetWorld();
	if (World)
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
