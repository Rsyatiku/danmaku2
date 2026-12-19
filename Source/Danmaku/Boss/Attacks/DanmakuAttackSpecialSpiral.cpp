#include "Boss/Attacks/DanmakuAttackSpecialSpiral.h"

#include "Boss/DanmakuBoss.h"
#include "Player/DanmakuCharacter.h"
#include "Projectile/DanmakuBullet.h"
#include "Projectile/DanmakuCurvedBullet.h"

UDanmakuAttackSpecialSpiral::UDanmakuAttackSpecialSpiral()
{
	// 0.05秒ごとに連射。75バーストのうち 80% が螺旋、残りが湾曲。
	Interval = 0.05f;
	BurstCount = 75;
	PostWait = 0.5f;
	Weight = 0.0f;
	CurvedBulletClass = ADanmakuCurvedBullet::StaticClass();
}

void UDanmakuAttackSpecialSpiral::BeginAttack(ADanmakuBoss* InBoss)
{
	SpiralBaseAngle = AngleOffset;
	CurrentSpiralAngle = AngleOffset;
	Super::BeginAttack(InBoss);
}

void UDanmakuAttackSpecialSpiral::ExecuteBurst()
{
	if (!Boss)
	{
		return;
	}

	const int32 SpiralBursts = FMath::Clamp(
		FMath::RoundToInt(BurstCount * FMath::Clamp(SpiralRatio, 0.0f, 1.0f)), 0, BurstCount);

	if (BurstsFired < SpiralBursts)
	{
		FireSpiralBurst();
	}
	else
	{
		FireCurvedBurst(BurstsFired - SpiralBursts);
	}
}

void UDanmakuAttackSpecialSpiral::FireSpiralBurst()
{
	const FVector Origin = Boss->GetMuzzleLocation();
	const int32 Arms = FMath::Max(1, SpiralArms);
	const float Step = 360.0f / static_cast<float>(Arms);
	const FLinearColor Colors[3] = { ColorA, ColorB, ColorC };

	// 回転方向を周期的に反転させる
	float Direction = 1.0f;
	if (bAlternateRotation && RotationFlipBursts > 0 && (BurstsFired / RotationFlipBursts) % 2 == 1)
	{
		Direction = -1.0f;
	}
	CurrentSpiralAngle += SpiralRotationStep * Direction;

	for (int32 Arm = 0; Arm < Arms; ++Arm)
	{
		// 腕ごとに回転速度を少し変えて渦に変化を付ける
		const float SpeedScale = 1.0f + ArmSpeedVariation * static_cast<float>(Arm % 3);
		const float AngleDeg =
			SpiralBaseAngle + Step * static_cast<float>(Arm) + CurrentSpiralAngle * SpeedScale;
		const float Rad = FMath::DegreesToRadians(AngleDeg);
		const FVector Dir(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f);

		ADanmakuBullet* Bullet = Boss->SpawnBulletAt(Origin, Dir, BulletSpeed, Damage, BulletMaxRange);
		if (Bullet)
		{
			Bullet->ApplyBulletStyle(Colors[Arm % 3]);
			Bullet->ApplyBulletShape(NeedleScale);
		}
	}
}

void UDanmakuAttackSpecialSpiral::FireCurvedBurst(int32 CurvedIndex)
{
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
	const float BaseAngle = FMath::RadiansToDegrees(FMath::Atan2(ToPlayer.Y, ToPlayer.X));

	const int32 Count = FMath::Max(1, CurvedPerBurst);
	const float Half = CurvedSpreadAngle * 0.5f;
	// 発射ごとに扇を左右へ振り、流れるような S 字を作る
	const float Sweep = FMath::Sin(static_cast<float>(CurvedIndex) * 0.5f) * 20.0f;

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Alpha = (Count > 1) ? static_cast<float>(Index) / static_cast<float>(Count - 1) : 0.5f;
		const float AngleDeg = BaseAngle - Half + 2.0f * Half * Alpha + Sweep;
		const float Rad = FMath::DegreesToRadians(AngleDeg);
		const FVector Dir(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f);

		ADanmakuBullet* Bullet = Boss->SpawnBulletAt(Origin, Dir, CurvedSpeed, CurvedDamage, CurvedMaxRange, CurvedBulletClass);
		if (!Bullet)
		{
			continue;
		}

		if (ADanmakuCurvedBullet* Curved = Cast<ADanmakuCurvedBullet>(Bullet))
		{
			Curved->TurnRate = CurvedTurnRate;
			Curved->TurnPeriod = CurvedTurnPeriod;
			Curved->TurnDirection = (Index % 2 == 0) ? 1.0f : -1.0f;
			Curved->TurnDelay = 0.1f + 0.05f * static_cast<float>(Index);
		}
		Bullet->ApplyBulletStyle(ColorC, 0.3f);
	}
}

float UDanmakuAttackSpecialSpiral::GetDuration() const
{
	return FMath::Max(0.1f, (BurstCount - 1) * Interval + TailTime);
}

FString UDanmakuAttackSpecialSpiral::GetAttackName() const
{
	return TEXT("SpecialSpiral");
}
