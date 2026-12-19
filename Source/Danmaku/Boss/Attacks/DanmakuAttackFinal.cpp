#include "Boss/Attacks/DanmakuAttackFinal.h"

#include "Boss/DanmakuBoss.h"
#include "Boss/DanmakuLaser.h"
#include "Player/DanmakuCharacter.h"
#include "Projectile/DanmakuBullet.h"

UDanmakuAttackFinal::UDanmakuAttackFinal()
{
	Interval = 0.1f;
	BurstCount = 100; // BeginAttack で段階構成から再計算される
	PostWait = 0.5f;
	Weight = 0.0f;
}

int32 UDanmakuAttackFinal::GetLaserBursts() const
{
	const float Total = LaserChargeTime + LaserDuration + 0.3f;
	return FMath::Max(1, FMath::CeilToInt(Total / FMath::Max(0.01f, Interval)));
}

void UDanmakuAttackFinal::BeginAttack(ADanmakuBoss* InBoss)
{
	// 段階構成からバースト総数を決める
	BurstCount = GetLaserBursts()
		+ FMath::Max(0, StarVolleys)
		+ FMath::Max(0, NeedleVolleys)
		+ FMath::Max(0, ComboVolleys);
	FinalAttackStep = 0;

	Super::BeginAttack(InBoss);
}

void UDanmakuAttackFinal::SpawnAttackLaser(float InWidth, float InChargeTime, float InFireTime)
{
	if (!Boss)
	{
		return;
	}

	FVector Direction = FVector::ForwardVector;
	if (bAimLaserAtPlayer)
	{
		if (ADanmakuCharacter* Player = Boss->GetPlayerCharacter())
		{
			Direction = Player->GetActorLocation() - Boss->GetMuzzleLocation();
		}
	}
	else
	{
		const float Rad = FMath::DegreesToRadians(LaserAngle);
		Direction = FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f);
	}
	Direction.Z = 0.0f;

	// 発射方向は生成時に固定される。複数本の場合は角度をずらして発射。
	const int32 Count = FMath::Max(1, LaserCount);
	const float BaseAngle = FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
	const float Step = (Count > 1) ? LaserSpreadAngle / static_cast<float>(Count - 1) : 0.0f;

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float AngleDeg = BaseAngle + (static_cast<float>(Index) - (Count - 1) * 0.5f) * Step;
		const float Rad = FMath::DegreesToRadians(AngleDeg);
		const FVector LaserDir(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f);

		ADanmakuLaser* Laser = Boss->SpawnLaser(LaserDir, InChargeTime, InFireTime,
			LaserLength, InWidth, LaserDamage, LaserDamageInterval);
		if (Laser)
		{
			// 三層（外・中・芯）の色を設定
			Laser->ApplyLayeredBeamColors(LaserColor, MidLaserColor, CoreLaserColor);
		}
	}
}

void UDanmakuAttackFinal::FireStarVolley(int32 VolleyIndex, int32 CountOverride)
{
	if (!Boss)
	{
		return;
	}

	const int32 Count = FMath::Max(1, CountOverride > 0 ? CountOverride : StarBulletCount);
	const float Step = 360.0f / static_cast<float>(Count);
	const float Rotation = StarRotationStep * static_cast<float>(VolleyIndex);
	const FVector Origin = Boss->GetMuzzleLocation();

	for (int32 Index = 0; Index < Count; ++Index)
	{
		// 2周ごとに半ステップずらして星状の網目を作る
		const float HalfShift = (VolleyIndex % 2 == 1) ? Step * 0.5f : 0.0f;
		const float AngleRad = FMath::DegreesToRadians(Rotation + Step * static_cast<float>(Index) + HalfShift);
		const FVector Direction(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f);

		ADanmakuBullet* Bullet = Boss->SpawnBulletAt(Origin, Direction, StarSpeed, StarDamage, StarMaxRange);
		if (Bullet)
		{
			Bullet->ApplyBulletStyle(StarColor);
			Bullet->ApplyBulletShape(StarScale);
		}
	}
}

void UDanmakuAttackFinal::FireNeedleVolley(int32 VolleyIndex, int32 CountOverride)
{
	if (!Boss)
	{
		return;
	}

	const int32 Count = FMath::Max(1, CountOverride > 0 ? CountOverride : NeedleBulletCount);
	const float Step = 360.0f / static_cast<float>(Count);
	const float Rotation = NeedleRotationStep * static_cast<float>(VolleyIndex);
	const FVector Origin = Boss->GetMuzzleLocation();

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float AngleRad = FMath::DegreesToRadians(Rotation + Step * static_cast<float>(Index));
		const FVector Direction(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f);

		ADanmakuBullet* Bullet = Boss->SpawnBulletAt(Origin, Direction, NeedleSpeed, NeedleDamage, NeedleMaxRange);
		if (Bullet)
		{
			Bullet->ApplyBulletStyle(NeedleColor);
			Bullet->ApplyBulletShape(NeedleScale);
		}
	}
}

void UDanmakuAttackFinal::ExecuteBurst()
{
	if (!Boss)
	{
		return;
	}

	const int32 LaserBursts = GetLaserBursts();
	const int32 StarStart = LaserBursts;
	const int32 NeedleStart = StarStart + FMath::Max(0, StarVolleys);
	const int32 ComboStart = NeedleStart + FMath::Max(0, NeedleVolleys);
	const int32 ComboEnd = ComboStart + FMath::Max(0, ComboVolleys);

	if (BurstsFired == 0)
	{
		// STEP 2: 極太レーザー（チャージ→照射→消滅はレーザーActorが管理）
		FinalAttackStep = 1;
		SpawnAttackLaser(LaserWidth, LaserChargeTime, LaserDuration);
		UE_LOG(LogTemp, Warning, TEXT("Final special: huge laser spawned (width %.0f)"), LaserWidth);
	}
	else if (BurstsFired == StarStart)
	{
		// STEP 3: 星型弾幕
		FinalAttackStep = 2;
		UE_LOG(LogTemp, Warning, TEXT("Final special: star bullet pattern"));
	}
	else if (BurstsFired == NeedleStart)
	{
		// STEP 4: 放射状高速弾
		FinalAttackStep = 3;
		UE_LOG(LogTemp, Warning, TEXT("Final special: radial needle pattern"));
	}
	else if (BurstsFired == ComboStart)
	{
		// STEP 5: 最終大規模複合攻撃（短い追撃レーザーつき）
		FinalAttackStep = 4;
		SpawnAttackLaser(ComboLaserWidth, ComboLaserChargeTime, ComboLaserDuration);
		UE_LOG(LogTemp, Warning, TEXT("Final special: combination attack"));
	}

	if (BurstsFired >= StarStart && BurstsFired < NeedleStart)
	{
		FireStarVolley(BurstsFired - StarStart);
	}
	else if (BurstsFired >= NeedleStart && BurstsFired < ComboStart)
	{
		FireNeedleVolley(BurstsFired - NeedleStart);
	}
	else if (BurstsFired >= ComboStart && BurstsFired < ComboEnd)
	{
		const int32 ComboIndex = BurstsFired - ComboStart;
		FireStarVolley(ComboIndex, FMath::Max(1, StarBulletCount / 2));
		FireNeedleVolley(ComboIndex, FMath::Max(1, NeedleBulletCount / 2));
	}
}

float UDanmakuAttackFinal::GetDuration() const
{
	return FMath::Max(0.1f, (FMath::Max(1, BurstCount) - 1) * Interval + TailTime);
}

FString UDanmakuAttackFinal::GetAttackName() const
{
	return TEXT("FinalCombination");
}
