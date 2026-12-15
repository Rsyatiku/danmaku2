#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Boss/DanmakuLaser.h"
#include "Projectile/DanmakuBullet.h"
#include "DanmakuBoss.generated.h"

class ADanmakuCharacter;
class UDanmakuAttackComponent;
class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossHealthChanged, float, CurrentHealth, float, MaxHealth);

/**
 * ボス本体。攻撃管理コンポーネントを持ち、
 * 弾・レーザーの生成ヘルパーを提供する。
 */
UCLASS(Blueprintable)
class DANMAKU_API ADanmakuBoss : public AActor
{
	GENERATED_BODY()

public:
	ADanmakuBoss();

	// ==== HP ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Health")
	float MaxHP = 10000.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Health")
	float CurrentHP = 10000.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Health")
	bool bDefeated = false;

	UPROPERTY(BlueprintAssignable, Category = "Danmaku|Health")
	FOnBossHealthChanged OnBossHealthChanged;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Danmaku|Health")
	float GetHPPercent() const;

	UFUNCTION(BlueprintPure, Category = "Danmaku|Health")
	float GetCurrentHP() const { return CurrentHP; }

	UFUNCTION(BlueprintPure, Category = "Danmaku|Health")
	float GetMaxHP() const { return MaxHP; }

	UFUNCTION(BlueprintPure, Category = "Danmaku|Health")
	bool IsDefeated() const { return bDefeated; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Boss")
	TSubclassOf<ADanmakuBullet> BulletClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Boss")
	TSubclassOf<ADanmakuLaser> LaserClass;

	/** 発射位置をボス中心からどれだけ前にずらすか。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Boss")
	float MuzzleOffset = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Boss")
	TObjectPtr<UDanmakuAttackComponent> AttackComponent;

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Boss")
	ADanmakuCharacter* GetPlayerCharacter() const;

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Boss")
	FVector GetMuzzleLocation() const;

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Boss")
	ADanmakuBullet* SpawnBullet(const FVector& Direction, float Speed, float Damage, float MaxRange = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Boss")
	ADanmakuLaser* SpawnLaser(const FVector& Direction, float ChargeTime, float FireTime,
		float Length, float Thickness, float Damage, float DamageInterval);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Boss")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Boss")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** プレイヤー弾・レーザーを受け付ける当たり判定。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Boss")
	TObjectPtr<USphereComponent> Hitbox;
};
