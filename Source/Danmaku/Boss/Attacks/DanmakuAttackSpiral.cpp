#include "Boss/Attacks/DanmakuAttackSpiral.h"

#include "Boss/DanmakuBoss.h"

UDanmakuAttackSpiral::UDanmakuAttackSpiral()
{
	// 0.08秒ごとに発射して弾が線状に連なるようにする
	Interval = 0.08f;
	BurstCount = 75;
	PostWait = 1.0f;
	Weight = 0.25f;
}

void UDanmakuAttackSpiral::BeginAttack(ADanmakuBoss* InBoss)
{
	// 攻撃開始時に螺旋の基準角度をリセット
	CurrentAngle = AngleOffset;
	Super::BeginAttack(InBoss);
}

void UDanmakuAttackSpiral::ExecuteBurst()
{
	if (!Boss)
	{
		return;
	}

	const int32 Count = FMath::Max(1, Directions);
	const float AngleStep = 360.0f / static_cast<float>(Count);

	// 同じ瞬間に複数方向へ発射し、次の発射で角度を回転させる
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float AngleDeg = CurrentAngle + AngleStep * static_cast<float>(Index);
		const float AngleRad = FMath::DegreesToRadians(AngleDeg);
		const FVector Direction(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f);

		// 射程を渡して画面外の弾を破棄させる
		Boss->SpawnBullet(Direction, BulletSpeed, Damage, BulletMaxRange);
	}

	// 次回の発射角度（渦を巻くように回転）
	CurrentAngle = FMath::Fmod(CurrentAngle + RotationStep, 360.0f);
}

FString UDanmakuAttackSpiral::GetAttackName() const
{
	return TEXT("Spiral");
}
