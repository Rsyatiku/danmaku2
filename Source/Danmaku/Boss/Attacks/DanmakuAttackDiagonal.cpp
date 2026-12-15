#include "Boss/Attacks/DanmakuAttackDiagonal.h"

#include "Boss/DanmakuBoss.h"
#include "Player/DanmakuCharacter.h"
#include "Projectile/DanmakuBullet.h"

UDanmakuAttackDiagonal::UDanmakuAttackDiagonal()
{
	// 斜め方向へ細かく連射する
	Interval = 0.15f;
	BurstCount = 30;
	PostWait = 1.0f;
	Weight = 0.3f;
}

void UDanmakuAttackDiagonal::ExecuteBurst()
{
	if (!Boss)
	{
		return;
	}

	const FVector Origin = Boss->GetMuzzleLocation();

	FVector BaseDir = FVector::ForwardVector;
	if (bAimAtPlayer)
	{
		if (ADanmakuCharacter* Player = Boss->GetPlayerCharacter())
		{
			BaseDir = Player->GetActorLocation() - Origin;
		}
	}
	else
	{
		const float Rad = FMath::DegreesToRadians(FixedAngle);
		BaseDir = FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f);
	}
	BaseDir.Z = 0.0f;
	if (BaseDir.IsNearlyZero())
	{
		BaseDir = FVector::ForwardVector;
	}

	const float BaseAngleDeg = FMath::RadiansToDegrees(FMath::Atan2(BaseDir.Y, BaseDir.X));

	// 左右交互。Alternate 無効時は常に + 側。
	const int32 Side = (bAlternateSides && (BurstsFired % 2 == 1)) ? -1 : 1;
	const float AngleDeg = BaseAngleDeg + Side * DiagonalAngle;
	const float AngleRad = FMath::DegreesToRadians(AngleDeg);

	const FVector Dir(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f);
	const FVector Perp(-Dir.Y, Dir.X, 0.0f);
	const int32 Count = FMath::Max(1, Columns);

	for (int32 Col = 0; Col < Count; ++Col)
	{
		const FVector Offset = Perp * ((Col - (Count - 1) * 0.5f) * ColumnSpacing);
		ADanmakuBullet* Bullet = Boss->SpawnBulletAt(Origin + Offset, Dir, BulletSpeed, Damage, BulletMaxRange);
		if (Bullet)
		{
			Bullet->ApplyBulletStyle(BulletColor, BulletMeshScale);
		}
	}
}

FString UDanmakuAttackDiagonal::GetAttackName() const
{
	return TEXT("Diagonal");
}
