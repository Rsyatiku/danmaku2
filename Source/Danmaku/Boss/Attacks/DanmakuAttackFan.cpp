#include "Boss/Attacks/DanmakuAttackFan.h"

#include "Boss/DanmakuBoss.h"
#include "Player/DanmakuCharacter.h"

UDanmakuAttackFan::UDanmakuAttackFan()
{
	Interval = 1.0f;
	BurstCount = 3;
	PostWait = 0.75f;
	Weight = 0.3f;
}

void UDanmakuAttackFan::ExecuteBurst()
{
	if (!Boss)
	{
		return;
	}

	const FVector Origin = Boss->GetMuzzleLocation();
	FVector ToPlayer = FVector::ForwardVector;

	if (ADanmakuCharacter* Player = Boss->GetPlayerCharacter())
	{
		ToPlayer = Player->GetActorLocation() - Origin;
	}
	ToPlayer.Z = 0.0f;
	if (ToPlayer.IsNearlyZero())
	{
		ToPlayer = FVector::ForwardVector;
	}

	const float BaseAngle = FMath::Atan2(ToPlayer.Y, ToPlayer.X);
	const float HalfSpread = FMath::DegreesToRadians(SpreadAngle) * 0.5f;
	const int32 Count = FMath::Max(1, BulletCount);

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Alpha = (Count > 1) ? static_cast<float>(Index) / static_cast<float>(Count - 1) : 0.5f;
		const float Angle = BaseAngle - HalfSpread + (2.0f * HalfSpread * Alpha);
		const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		Boss->SpawnBullet(Direction, BulletSpeed, Damage);
	}

	UE_LOG(LogTemp, Log, TEXT("Fan shot: %d bullets, spread %.1f, speed %.0f"), Count, SpreadAngle, BulletSpeed);
}

FString UDanmakuAttackFan::GetAttackName() const
{
	return TEXT("Fan");
}
