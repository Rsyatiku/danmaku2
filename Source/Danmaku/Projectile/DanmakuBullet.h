#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanmakuBullet.generated.h"

class UMaterialInstanceDynamic;
class UNiagaraSystem;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/**
 * 共通の弾Actor（プレイヤー弾/敵弾の基底）。
 * 発射方向・弾速・ダメージ・寿命を持ち、プレイヤーに当たるとダメージを与えて消える。
 */
UCLASS(Blueprintable)
class DANMAKU_API ADanmakuBullet : public AActor
{
	GENERATED_BODY()

public:
	ADanmakuBullet();

	/** 発射方向/弾速/ダメージ/発射元を設定する。SpawnActor 後に呼ぶ。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Bullet")
	void InitBullet(const FVector& InDirection, float InSpeed, float InDamage, AActor* InOwner);

	/**
	 * 生成後に見た目・当たり判定を調整する。
	 * InColor は A>0 のときのみ適用。MeshScale/CollisionRadius は 0 以下で変更しない。
	 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Bullet")
	void ApplyBulletStyle(FLinearColor InColor, float MeshScale = 0.0f, float CollisionRadius = 0.0f);

	/** メッシュを非等方に拡縮する（針状・槍状の弾を作る）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Bullet")
	void ApplyBulletShape(const FVector& MeshScale);

	/** 外周発光ハローのサイズ倍率（1.0以下で非表示）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bullet")
	float HaloScale = 1.8f;

	/** 外周発光ハローの明るさ（コア色に対する割合）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bullet")
	float HaloIntensity = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bullet")
	float Speed = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bullet")
	float Damage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bullet")
	float LifeSeconds = 16.0f;

	/** 敵弾の色（赤） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bullet")
	FLinearColor BulletColor = FLinearColor(1.0f, 0.05f, 0.05f, 1.0f);

	/** 発射地点からこの距離を超えたら破棄する（0で無効）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bullet")
	float MaxRange = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Bullet")
	FVector MoveDirection = FVector::ForwardVector;

	// ==== VFX（Niagara。未設定なら何も起きない） ====
	/** プレイヤー命中時のエフェクト。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	TObjectPtr<UNiagaraSystem> HitEffect;

	/** 射程切れ・ボム消去など、命中以外の消滅時エフェクト。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	TObjectPtr<UNiagaraSystem> DestroyEffect;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void Destroyed() override;

	/** 命中で消えたか（消滅演出の区別用）。 */
	UPROPERTY()
	bool bHitPlayer = false;

	UFUNCTION()
	void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Bullet")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Bullet")
	TObjectPtr<UStaticMeshComponent> BulletMesh;

	/** 外周発光（加算合成のハロー）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Bullet")
	TObjectPtr<UStaticMeshComponent> HaloMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> HaloMID;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Bullet")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BulletMID;

	/** 画面外判定の基準となる発射位置。 */
	FVector SpawnLocation = FVector::ZeroVector;
};
