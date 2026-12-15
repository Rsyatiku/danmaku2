#include "Boss/Attacks/DanmakuAttackGrid.h"

#include "Boss/DanmakuBoss.h"
#include "Player/DanmakuCharacter.h"
#include "Projectile/DanmakuBullet.h"

UDanmakuAttackGrid::UDanmakuAttackGrid()
{
	Interval = 1.5f;
	BurstCount = 3;
	PostWait = 1.0f;
	Weight = 0.3f;
}

void UDanmakuAttackGrid::ExecuteBurst()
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
	BaseDir.Normalize();

	// 発射ごとに格子全体を少し回転させ、単調な壁にならないようにする
	const float Rotation = FMath::DegreesToRadians(RotationStep * BurstsFired);
	const FVector Dir(
		BaseDir.X * FMath::Cos(Rotation) - BaseDir.Y * FMath::Sin(Rotation),
		BaseDir.X * FMath::Sin(Rotation) + BaseDir.Y * FMath::Cos(Rotation),
		0.0f);

	const FVector Perp(-Dir.Y, Dir.X, 0.0f);
	const int32 Cols = FMath::Max(1, Columns);
	const int32 RowCount = FMath::Max(1, Rows);
	const float SafeSpacing = FMath::Max(1.0f, Spacing);

	for (int32 Row = 0; Row < RowCount; ++Row)
	{
		// 奇数行を半間隔ずらして交点の重なりを防ぐ
		const float Stagger = (bStaggerRows && (Row % 2 == 1)) ? SafeSpacing * 0.5f : 0.0f;
		const float DepthOffset = (Row - (RowCount - 1) * 0.5f) * SafeSpacing;

		for (int32 Col = 0; Col < Cols; ++Col)
		{
			const float LateralOffset = (Col - (Cols - 1) * 0.5f) * SafeSpacing + Stagger;
			const FVector SpawnPos = Origin + Perp * LateralOffset + Dir * DepthOffset;

			ADanmakuBullet* Bullet = Boss->SpawnBulletAt(SpawnPos, Dir, BulletSpeed, Damage, BulletMaxRange);
			if (Bullet)
			{
				Bullet->ApplyBulletStyle(BulletColor, BulletMeshScale);
			}
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Grid shot: %dx%d bullets, speed %.0f"), Cols, RowCount, BulletSpeed);
}

FString UDanmakuAttackGrid::GetAttackName() const
{
	return TEXT("Grid");
}
