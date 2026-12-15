#include "Projectile/DanmakuLargeBullet.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"

ADanmakuLargeBullet::ADanmakuLargeBullet()
{
	// 通常弾より遅く、大きく、黄色い弾
	Speed = 300.0f;
	Damage = 15.0f;
	BulletColor = FLinearColor(1.0f, 0.85f, 0.05f, 1.0f);
	LifeSeconds = 16.0f;
	InitialLifeSpan = LifeSeconds;

	if (Collision)
	{
		Collision->InitSphereRadius(40.0f);
	}
	if (BulletMesh)
	{
		BulletMesh->SetRelativeScale3D(FVector(0.7f));
	}
}
