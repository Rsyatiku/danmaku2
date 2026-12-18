#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanmakuPlayerLaser.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMeshComponent;

/**
 * プレイヤーの必殺技用の巨大レーザー。
 * チャージ表示 → 照射（敵ダメージ・敵弾消去）→ 終了 を管理する。
 * 1回の発動で TotalDamage を超えるダメージは与えない。
 */
UCLASS(Blueprintable)
class DANMAKU_API ADanmakuPlayerLaser : public AActor
{
	GENERATED_BODY()

public:
	ADanmakuPlayerLaser();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|PlayerLaser")
	void InitPlayerLaser(float InChargeTime, float InFireTime, float InLength, float InWidth,
		float InTotalDamage, float InDamageInterval, AActor* InInstigator);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|PlayerLaser")
	float ChargeTime = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|PlayerLaser")
	float FireTime = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|PlayerLaser")
	float Length = 5000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|PlayerLaser")
	float Width = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|PlayerLaser")
	float TotalDamage = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|PlayerLaser")
	float DamageInterval = 0.25f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void StartFiring();

	UFUNCTION()
	void StopFiring();

	UFUNCTION()
	void ApplyDamageTick();

	UFUNCTION()
	void OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void UpdateBeamTransform(float InWidth);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|PlayerLaser")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|PlayerLaser")
	TObjectPtr<UStaticMeshComponent> BeamMesh;

	// 外側のグロービーム（見た目を派手にする）
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|PlayerLaser")
	TObjectPtr<UStaticMeshComponent> OuterBeamMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|PlayerLaser")
	TObjectPtr<UBoxComponent> DamageBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|PlayerLaser")
	TObjectPtr<UStaticMeshComponent> ChargeMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BeamMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> OuterBeamMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ChargeMID;

	float RemainingDamage = 0.0f;
	float DamagePerTick = 0.0f;
	float FireElapsed = 0.0f;
	bool bCharging = true;

	FTimerHandle ChargeTimer;
	FTimerHandle FireTimer;
	FTimerHandle DamageTimer;
};
