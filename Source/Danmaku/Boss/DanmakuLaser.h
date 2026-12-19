#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanmakuLaser.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMeshComponent;

/**
 * レーザーActor。
 * チャージ（予告・判定なし） → 照射（判定あり） → 終了 を自分で管理する。
 * 見た目のメッシュとダメージ用Boxは同じサイズ・位置に設定する。
 */
UCLASS(Blueprintable)
class DANMAKU_API ADanmakuLaser : public AActor
{
	GENERATED_BODY()

public:
	ADanmakuLaser();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Laser")
	void InitLaser(float InChargeTime, float InFireTime, float InLength, float InThickness, float InDamage, float InDamageInterval);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float ChargeTime = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float FireTime = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float Length = 4000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float Thickness = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float Damage = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float DamageInterval = 0.5f;

	/** ビームの色（外層）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	FLinearColor BeamColor = FLinearColor(1.0f, 0.0f, 0.0f, 1.0f);

	/** 中間層の色（薄青）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	FLinearColor MidBeamColor = FLinearColor(1.0f, 0.15f, 0.1f, 1.0f);

	/** 中心層の色（白）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	FLinearColor CoreBeamColor = FLinearColor(2.5f, 2.2f, 2.2f, 1.0f);

	/** 照射終了後のフェードアウト時間（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	float FadeOutTime = 0.35f;

	/** 生成後にビーム色を変更する（外層）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Laser")
	void ApplyBeamColor(const FLinearColor& InColor);

	/** 三層（外・中・芯）の色をまとめて設定する。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Laser")
	void ApplyLayeredBeamColors(const FLinearColor& Outer, const FLinearColor& Mid, const FLinearColor& Core);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void StartFiring();

	UFUNCTION()
	void StopFiring();

	UFUNCTION()
	void ApplyLaserDamage();

	void UpdateBeamTransform(float InThickness);

	/** 照射後の縮小フェードアウト。 */
	void StartFadeOut();

	UFUNCTION()
	void TickFadeOut();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Laser")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Laser")
	TObjectPtr<UStaticMeshComponent> BeamMesh;

	/** 中間層（薄青）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Laser")
	TObjectPtr<UStaticMeshComponent> MidBeamMesh;

	/** 中心層（白）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Laser")
	TObjectPtr<UStaticMeshComponent> CoreBeamMesh;

	/** チャージ中に表示する発光球（プレイヤーのボムと同じ動き）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Laser")
	TObjectPtr<UStaticMeshComponent> ChargeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Laser")
	TObjectPtr<UBoxComponent> DamageBox;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BeamMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MidBeamMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CoreBeamMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ChargeMID;

	FTimerHandle ChargeTimer;
	FTimerHandle FireTimer;
	FTimerHandle DamageTimer;
	FTimerHandle FadeTimer;

	float FadeElapsed = 0.0f;
	bool bCharging = true;
	bool bFiring = false;
};
