#include "Boss/Attacks/DanmakuAttackBase.h"

#include "Boss/DanmakuBoss.h"
#include "TimerManager.h"

void UDanmakuAttackBase::BeginAttack(ADanmakuBoss* InBoss)
{
	Boss = InBoss;
	BurstsFired = 0;
	FireBurst();
}

void UDanmakuAttackBase::FireBurst()
{
	if (!Boss)
	{
		return;
	}

	ExecuteBurst();
	++BurstsFired;

	if (BurstsFired < BurstCount)
	{
		Boss->GetWorldTimerManager().SetTimer(BurstTimer, this, &UDanmakuAttackBase::FireBurst, FMath::Max(0.01f, Interval), false);
	}
}

void UDanmakuAttackBase::EndAttack()
{
	if (Boss)
	{
		Boss->GetWorldTimerManager().ClearTimer(BurstTimer);
	}
	BurstTimer.Invalidate();
	Boss = nullptr;
	BurstsFired = 0;
}

void UDanmakuAttackBase::ExecuteBurst()
{
	// サブクラスで実装
}

float UDanmakuAttackBase::GetDuration() const
{
	return FMath::Max(0.1f, (BurstCount - 1) * Interval + 0.1f);
}

FString UDanmakuAttackBase::GetAttackName() const
{
	return TEXT("Base");
}
