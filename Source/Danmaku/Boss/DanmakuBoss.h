#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Boss/DanmakuLaser.h"
#include "Projectile/DanmakuBullet.h"
#include "DanmakuBoss.generated.h"

class ADanmakuCharacter;
class UDanmakuAttackComponent;
class UDanmakuVFXComponent;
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

	/** 大型弾のクラス（未設定なら通常弾クラスを使用）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Boss")
	TSubclassOf<ADanmakuBullet> LargeBulletClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Boss")
	TSubclassOf<ADanmakuLaser> LaserClass;

	/** 発射位置をボス中心からどれだけ前にずらすか。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Boss")
	float MuzzleOffset = 100.0f;

	/** ボス本体の発光色（Unlit 発光マテリアルに適用）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Boss")
	FLinearColor BodyGlowColor = FLinearColor(2.2f, 0.012f, 0.006f, 1.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Boss")
	TObjectPtr<UDanmakuAttackComponent> AttackComponent;

	/** Niagara 演出の統合コンポーネント。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|VFX")
	TObjectPtr<UDanmakuVFXComponent> VFXComponent;

	/** 形態ごとのオーラ色（第1〜第4形態）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	TArray<FLinearColor> PhaseAuraColors;

	/** 形態変化の演出（オーラ色変更・変化エフェクト）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	void NotifyPhaseVisual(int32 PhaseIndex);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Boss")
	ADanmakuCharacter* GetPlayerCharacter() const;

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Boss")
	FVector GetMuzzleLocation() const;

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Boss")
	ADanmakuBullet* SpawnBullet(const FVector& Direction, float Speed, float Damage, float MaxRange = 0.0f);

	/** マズルオフセットを適用せず、指定位置から弾を生成する（格子弾幕などで使用）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Boss")
	ADanmakuBullet* SpawnBulletAt(const FVector& SpawnLocation, const FVector& Direction, float Speed, float Damage,
		float MaxRange = 0.0f, TSubclassOf<ADanmakuBullet> ClassOverride = nullptr);

	/** 大型の黄色い弾を生成する。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Boss")
	ADanmakuBullet* SpawnLargeBullet(const FVector& Direction, float Speed, float Damage, float MaxRange = 0.0f);

	/** ボスが生成した弾とレーザーをすべて消去する（段階移行・撃破時）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Boss")
	void ClearAllEnemyProjectiles();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Boss")
	ADanmakuLaser* SpawnLaser(const FVector& Direction, float ChargeTime, float FireTime,
		float Length, float Thickness, float Damage, float DamageInterval);

	UFUNCTION(BlueprintPure, Category = "Danmaku|Boss")
	UDanmakuAttackComponent* GetAttackComponent() const { return AttackComponent; }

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
