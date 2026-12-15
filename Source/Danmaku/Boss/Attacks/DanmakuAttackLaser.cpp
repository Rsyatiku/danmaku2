#include "Boss/Attacks/DanmakuAttackLaser.h"

#include "Boss/DanmakuBoss.h"
#include "Boss/DanmakuLaser.h"
#include "Player/DanmakuCharacter.h"

UDanmakuAttackLaser::UDanmakuAttackLaser()
{
	// 5本を短い間隔で連続発射する
	Interval = 0.3f;
	BurstCount = 10;
	PostWait = 0.75f;
	Weight = 0.4f;
}

void UDanmakuAttackLaser::ExecuteBurst()
{
	if (!Boss)
	{
		return;
	}

	const FVector Origin = Boss->GetMuzzleLocation();
	FVector Direction = FVector::ForwardVector;
	if (ADanmakuCharacter* Player = Boss->GetPlayerCharacter())
	{
		Direction = Player->GetActorLocation() - Origin;
	}
	Direction.Z = 0.0f;
	if (Direction.IsNearlyZero())
	{
		Direction = FVector::ForwardVector;
	}

	// 各レーザーは生成（チャージ開始）時点のプレイヤー方向で固定
	ADanmakuLaser* Laser = Boss->SpawnLaser(Direction, ChargeTime, FireTime, LaserLength, LaserThickness, Damage, DamageInterval);
	if (Laser)
	{
		ActiveLasers.Add(Laser);
	}
}

void UDanmakuAttackLaser::EndAttack()
{
	for (TWeakObjectPtr<ADanmakuLaser>& Laser : ActiveLasers)
	{
		if (Laser.IsValid())
		{
			Laser->Destroy();
		}
	}
	ActiveLasers.Reset();
	Super::EndAttack();
}

float UDanmakuAttackLaser::GetDuration() const
{
	// 最後の1本がチャージ＋照射を終えるまで
	return FMath::Max(0.1f, (BurstCount - 1) * Interval + ChargeTime + FireTime);
}

FString UDanmakuAttackLaser::GetAttackName() const
{
	return TEXT("Laser");
}
