#include "Boss/Attacks/DanmakuAttackLargeRing.h"

#include "Boss/DanmakuBoss.h"
#include "Player/DanmakuCharacter.h"

UDanmakuAttackLargeRing::UDanmakuAttackLargeRing()
{
	Interval = 2.0f;
	BurstCount = 3;
	PostWait = 1.0f;
	Weight = 0.25f;
}

void UDanmakuAttackLargeRing::ExecuteBurst()
{
	if (!Boss)
	{
		return;
	}

	const FVector Origin = Boss->GetMuzzleLocation();

	float BaseAngleDeg = AngleOffset;
	if (bAimAtPlayer)
	{
		if (ADanmakuCharacter* Player = Boss->GetPlayerCharacter())
		{
			const FVector ToPlayer = Player->GetActorLocation() - Origin;
			BaseAngleDeg += FMath::RadiansToDegrees(FMath::Atan2(ToPlayer.Y, ToPlayer.X));
		}
	}

	// 発射ごとにリングを回転
	BaseAngleDeg += RotationStep * BurstsFired;

	const int32 Count = FMath::Max(1, BulletCount);
	const float Step = (Count > 1) ? SpreadAngle / static_cast<float>(Count) : 0.0f;

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float AngleRad = FMath::DegreesToRadians(BaseAngleDeg + Step * static_cast<float>(Index));
		const FVector Direction(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f);
		Boss->SpawnLargeBullet(Direction, BulletSpeed, Damage, BulletMaxRange);
	}

	UE_LOG(LogTemp, Log, TEXT("LargeRing shot: %d large bullets, speed %.0f, base %.1f"),
		Count, BulletSpeed, BaseAngleDeg);
}

FString UDanmakuAttackLargeRing::GetAttackName() const
{
	return TEXT("LargeRing");
}
