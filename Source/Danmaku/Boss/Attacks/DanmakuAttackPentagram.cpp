#include "Boss/Attacks/DanmakuAttackPentagram.h"

#include "Boss/DanmakuBoss.h"
#include "Projectile/DanmakuBladeBullet.h"
#include "Projectile/DanmakuBullet.h"

UDanmakuAttackPentagram::UDanmakuAttackPentagram()
{
	Interval = 0.05f;
	BurstCount = 150;
	PostWait = 0.5f;
	Weight = 0.0f;
	BladeBulletClass = ADanmakuBladeBullet::StaticClass();
}

void UDanmakuAttackPentagram::ExecuteBurst()
{
	if (!Boss)
	{
		return;
	}

	const int32 TotalBursts = FMath::Max(1, BurstCount);
	const int32 OrbitBursts = FMath::Clamp(
		FMath::RoundToInt(BladeOrbitDuration / FMath::Max(0.01f, Interval)), 1, TotalBursts);

	if (BurstsFired == 0)
	{
		// 第一段階: 刃状弾を円形に配置（回転は各弾が自力で行う）
		SpawnBlades();
	}
	else if (BurstsFired >= OrbitBursts)
	{
		// 第二段階（発射）は刃状弾側で自動。ここから第三段階の連続弾幕。
		FireContinuous(BurstsFired - OrbitBursts, FMath::Max(1, TotalBursts - OrbitBursts));
	}
}

void UDanmakuAttackPentagram::SpawnBlades()
{
	const FVector Center = Boss->GetMuzzleLocation();
	const int32 Count = FMath::Max(1, BladeBulletCount);

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float AngleDeg = 360.0f * static_cast<float>(Index) / static_cast<float>(Count);
		const float Rad = FMath::DegreesToRadians(AngleDeg);
		const FVector Position = Center + FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f) * BladeOrbitRadius;
		const FVector Direction(-FMath::Sin(Rad), FMath::Cos(Rad), 0.0f);

		ADanmakuBullet* Bullet = Boss->SpawnBulletAt(Position, Direction, 0.0f, BladeDamage, 0.0f, BladeBulletClass);
		if (!Bullet)
		{
			continue;
		}

		Bullet->ApplyBulletStyle(BladeColor, 0.0f, BladeCollisionRadius);
		Bullet->ApplyBulletShape(BladeScale);

		if (ADanmakuBladeBullet* Blade = Cast<ADanmakuBladeBullet>(Bullet))
		{
			// 強化時は刃ごとに回転方向を交互にして複雑な軌道を作る
			const float DirectionSign =
				(bAlternateOrbitDirection && (Index % 2 == 1)) ? -1.0f : 1.0f;
			Blade->InitBlade(Boss, BladeOrbitRadius, AngleDeg, BladeRotationSpeed * DirectionSign,
				BladeOrbitDuration, BladeLaunchSpeed, BladeMaxRange);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Pentagram: %d blade bullets placed (orbit %.1fs)"), Count, BladeOrbitDuration);
}

void UDanmakuAttackPentagram::FireContinuous(int32 StageIndex, int32 StageTotal)
{
	const FVector Origin = Boss->GetMuzzleLocation();
	const float Progress = (StageTotal > 1)
		? FMath::Clamp(static_cast<float>(StageIndex) / static_cast<float>(StageTotal - 1), 0.0f, 1.0f)
		: 1.0f;

	// 時間とともに方向数と弾速を上げて迫力を増す
	const int32 Arms = FMath::Max(1,
		FMath::RoundToInt(FMath::Lerp(static_cast<float>(ContinuousArmsStart), static_cast<float>(ContinuousArmsEnd), Progress)));
	const float Speed = FMath::Lerp(ContinuousSpeedStart, ContinuousSpeedEnd, Progress);
	const float RotationDeg = ContinuousRotationStep * static_cast<float>(StageIndex);
	const float StepDeg = 360.0f / static_cast<float>(Arms);

	for (int32 Arm = 0; Arm < Arms; ++Arm)
	{
		const float AngleRad = FMath::DegreesToRadians(RotationDeg + StepDeg * static_cast<float>(Arm));
		const FVector Direction(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f);

		ADanmakuBullet* Bullet = Boss->SpawnBulletAt(Origin, Direction, Speed, ContinuousDamage, ContinuousMaxRange);
		if (Bullet)
		{
			Bullet->ApplyBulletStyle(ContinuousColor);
			Bullet->ApplyBulletShape(ContinuousScale);
		}
	}
}

float UDanmakuAttackPentagram::GetDuration() const
{
	return FMath::Max(0.1f, (FMath::Max(1, BurstCount) - 1) * Interval + TailTime);
}

FString UDanmakuAttackPentagram::GetAttackName() const
{
	return TEXT("Pentagram");
}
