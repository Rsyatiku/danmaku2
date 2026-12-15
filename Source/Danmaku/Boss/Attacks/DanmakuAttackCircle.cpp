#include "Boss/Attacks/DanmakuAttackCircle.h"

#include "Boss/DanmakuBoss.h"

UDanmakuAttackCircle::UDanmakuAttackCircle()
{
	Interval = 1.5f;
	BurstCount = 3;
	PostWait = 0.75f;
	Weight = 0.3f;
}

void UDanmakuAttackCircle::ExecuteBurst()
{
	if (!Boss)
	{
		return;
	}

	const int32 Count = FMath::Max(1, BulletCount);
	const float BaseAngle = FMath::DegreesToRadians(AngleOffset);

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Angle = BaseAngle + (2.0f * PI * static_cast<float>(Index) / static_cast<float>(Count));
		const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		Boss->SpawnBullet(Direction, BulletSpeed, Damage);
	}

	UE_LOG(LogTemp, Log, TEXT("Circle shot: %d bullets, speed %.0f, offset %.1f"), Count, BulletSpeed, AngleOffset);
}

FString UDanmakuAttackCircle::GetAttackName() const
{
	return TEXT("Circle");
}
