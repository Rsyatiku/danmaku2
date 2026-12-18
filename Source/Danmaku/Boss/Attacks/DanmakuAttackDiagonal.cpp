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
	const int32 Count = FMath::Max(1, Columns);

	// 指定角度へ、列数分の弾を並べて発射する
	auto FireLine = [&](float AngleDeg)
	{
		const float AngleRad = FMath::DegreesToRadians(AngleDeg);
		const FVector Dir(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f);
		const FVector Perp(-Dir.Y, Dir.X, 0.0f);

		for (int32 Col = 0; Col < Count; ++Col)
		{
			const FVector Offset = Perp * ((Col - (Count - 1) * 0.5f) * ColumnSpacing);
			ADanmakuBullet* Bullet = Boss->SpawnBulletAt(Origin + Offset, Dir, BulletSpeed, Damage, BulletMaxRange);
			if (Bullet)
			{
				Bullet->ApplyBulletStyle(BulletColor, BulletMeshScale);
			}
		}
	};

	if (bFullCircle)
	{
		// 360度を LineCount 本に等分し、発射ごとに回転させる
		const int32 Lines = FMath::Max(1, LineCount);
		const float Step = 360.0f / static_cast<float>(Lines);
		const float Rotation = RadialRotationStep * static_cast<float>(BurstsFired);

		for (int32 Line = 0; Line < Lines; ++Line)
		{
			FireLine(BaseAngleDeg + AngleOffset + Rotation + Step * static_cast<float>(Line));
		}
	}
	else
	{
		// 従来: 左右交互の単線
		const int32 Side = (bAlternateSides && (BurstsFired % 2 == 1)) ? -1 : 1;
		FireLine(BaseAngleDeg + Side * DiagonalAngle);
	}
}

FString UDanmakuAttackDiagonal::GetAttackName() const
{
	return TEXT("Diagonal");
}
