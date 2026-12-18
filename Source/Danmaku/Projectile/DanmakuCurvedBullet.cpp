#include "Projectile/DanmakuCurvedBullet.h"

#include "GameFramework/ProjectileMovementComponent.h"

ADanmakuCurvedBullet::ADanmakuCurvedBullet()
{
	Age = 0.0f;
}

void ADanmakuCurvedBullet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	if (Age < TurnDelay || !ProjectileMovement)
	{
		return;
	}

	// 周期ごとに旋回方向を反転させて S 字を描く
	float Direction = (TurnDirection >= 0.0f) ? 1.0f : -1.0f;
	if (TurnPeriod > KINDA_SMALL_NUMBER)
	{
		const int32 Flip = FMath::FloorToInt((Age - TurnDelay) / TurnPeriod);
		if (Flip % 2 == 1)
		{
			Direction = -Direction;
		}
	}

	const float Angle = FMath::DegreesToRadians(TurnRate * Direction * DeltaSeconds);
	const FVector Velocity = ProjectileMovement->Velocity;
	const float CurrentSpeed = Velocity.Size();
	const FVector NewVelocity(
		Velocity.X * FMath::Cos(Angle) - Velocity.Y * FMath::Sin(Angle),
		Velocity.X * FMath::Sin(Angle) + Velocity.Y * FMath::Cos(Angle),
		0.0f);

	ProjectileMovement->Velocity = NewVelocity.GetSafeNormal() * CurrentSpeed;
}
