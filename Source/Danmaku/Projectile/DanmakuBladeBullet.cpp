#include "Projectile/DanmakuBladeBullet.h"

#include "GameFramework/ProjectileMovementComponent.h"

ADanmakuBladeBullet::ADanmakuBladeBullet()
{
	// 回転中も Tick で位置を更新する
	PrimaryActorTick.bStartWithTickEnabled = true;

	if (ProjectileMovement)
	{
		// 発射されるまでは ProjectileMovement を使わない
		ProjectileMovement->SetComponentTickEnabled(false);
		ProjectileMovement->Velocity = FVector::ZeroVector;
	}
}

void ADanmakuBladeBullet::InitBlade(AActor* InOrbitCenter, float InOrbitRadius, float InStartAngleDeg,
	float InOrbitSpeedDeg, float InOrbitDuration, float InLaunchSpeed, float InLaunchMaxRange)
{
	OrbitCenter = InOrbitCenter;
	FallbackCenter = InOrbitCenter ? InOrbitCenter->GetActorLocation() : GetActorLocation();
	OrbitRadius = FMath::Max(0.0f, InOrbitRadius);
	OrbitAngle = InStartAngleDeg;
	OrbitSpeed = InOrbitSpeedDeg;
	OrbitDuration = FMath::Max(0.0f, InOrbitDuration);
	LaunchSpeed = InLaunchSpeed;
	LaunchMaxRange = InLaunchMaxRange;
	Age = 0.0f;
	bLaunched = false;

	// InitBullet で無効化された Tick を回転用に有効化
	SetActorTickEnabled(true);

	const FVector Center = OrbitCenter.IsValid() ? OrbitCenter->GetActorLocation() : FallbackCenter;
	const float Rad = FMath::DegreesToRadians(OrbitAngle);
	SetActorLocation(Center + FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f) * OrbitRadius);
}

void ADanmakuBladeBullet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bLaunched)
	{
		return;
	}

	Age += DeltaSeconds;

	const FVector Center = OrbitCenter.IsValid() ? OrbitCenter->GetActorLocation() : FallbackCenter;
	OrbitAngle += OrbitSpeed * DeltaSeconds;

	const float Rad = FMath::DegreesToRadians(OrbitAngle);
	const FVector Offset(FMath::Cos(Rad) * OrbitRadius, FMath::Sin(Rad) * OrbitRadius, 0.0f);
	SetActorLocation(Center + Offset);

	// 進行方向（接線）を向く
	const FVector Outward = Offset.GetSafeNormal();
	const FVector Tangent(-Outward.Y, Outward.X, 0.0f);
	SetActorRotation(Tangent.Rotation());

	if (Age >= OrbitDuration)
	{
		Launch();
	}
}

void ADanmakuBladeBullet::Launch()
{
	bLaunched = true;

	const FVector Center = OrbitCenter.IsValid() ? OrbitCenter->GetActorLocation() : FallbackCenter;
	FVector Outward = GetActorLocation() - Center;
	Outward.Z = 0.0f;
	Outward = Outward.GetSafeNormal();
	if (Outward.IsNearlyZero())
	{
		Outward = FVector::ForwardVector;
	}

	// 射程判定の基準を発射位置に更新
	SpawnLocation = GetActorLocation();
	MaxRange = LaunchMaxRange;

	SetActorRotation(Outward.Rotation());

	if (ProjectileMovement)
	{
		ProjectileMovement->SetComponentTickEnabled(true);
		ProjectileMovement->Activate(true);
		ProjectileMovement->InitialSpeed = LaunchSpeed;
		ProjectileMovement->MaxSpeed = LaunchSpeed;
		ProjectileMovement->Velocity = Outward * LaunchSpeed;
	}
}
