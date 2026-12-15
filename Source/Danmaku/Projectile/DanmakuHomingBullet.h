#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanmakuHomingBullet.generated.h"

class UMaterialInstanceDynamic;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/**
 * プレイヤーのホーミング弾。
 * 最寄りの敵を追尾し、命中時に1回だけダメージを与えて消滅する。
 */
UCLASS(Blueprintable)
class DANMAKU_API ADanmakuHomingBullet : public AActor
{
	GENERATED_BODY()

public:
	ADanmakuHomingBullet();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Homing")
	void InitHomingBullet(AActor* InTarget, float InSpeed, float InDamage, float InHomingStrength, float InHomingRange, AActor* InInstigator);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Homing")
	float Speed = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Homing")
	float Damage = 2.0f;

	/** 1秒あたりの最大旋回角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Homing")
	float HomingStrength = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Homing")
	float HomingRange = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Homing")
	float LifeSeconds = 3.0f;

	/** 自弾の色（青） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Homing")
	FLinearColor BulletColor = FLinearColor(0.05f, 0.4f, 1.0f, 1.0f);

	UFUNCTION(BlueprintPure, Category = "Danmaku|Homing")
	AActor* GetTarget() const;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void RetargetIfNeeded();
	AActor* FindNearestEnemy() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Homing")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Homing")
	TObjectPtr<UStaticMeshComponent> BulletMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Homing")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY()
	TWeakObjectPtr<AActor> Target;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BulletMID;
};
