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

	/** ビームの色（発光マテリアルに適用）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Laser")
	FLinearColor BeamColor = FLinearColor(1.0f, 0.0f, 0.0f, 1.0f);

	/** 生成後にビーム色を変更する。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Laser")
	void ApplyBeamColor(const FLinearColor& InColor);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void StartFiring();

	UFUNCTION()
	void StopFiring();

	UFUNCTION()
	void ApplyLaserDamage();

	void UpdateBeamTransform(float InThickness);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Laser")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Laser")
	TObjectPtr<UStaticMeshComponent> BeamMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Laser")
	TObjectPtr<UBoxComponent> DamageBox;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BeamMID;

	FTimerHandle ChargeTimer;
	FTimerHandle FireTimer;
	FTimerHandle DamageTimer;
};
