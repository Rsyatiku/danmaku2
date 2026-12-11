#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DanmakuCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
class UStaticMeshComponent;
struct FInputActionValue;

/**
 * 3D見下ろし弾幕用プレイヤーキャラクター
 * - WASD移動（Enhanced Input）
 * - Ctrl: 低速 / Shift: 高速（Ctrl優先）
 * - Space: ジャンプ
 * - SpringArm + Camera の見下ろしカメラ
 */
UCLASS(Blueprintable)
class DANMAKU_API ADanmakuCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ADanmakuCharacter();

	// ==== 速度設定（Blueprintで調整可能） ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Speed")
	float NormalSpeed = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Speed")
	float SlowSpeed = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Speed")
	float DashSpeed = 1000.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Speed")
	bool bIsSlow = false;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Speed")
	bool bIsDash = false;

	// ==== カメラ設定 ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Camera")
	float CameraArmLength = 1000.0f;

	/** 見下ろし角度（Pitch）。-60 で斜め上から見下ろし。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Camera")
	FRotator CameraAngle = FRotator(-60.0f, 0.0f, 0.0f);

	// ==== 移動/ジャンプ設定 ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Movement")
	float AirControl = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Movement")
	float JumpVelocity = 600.0f;

	// ==== HP / ダメージ ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Health")
	float MaxHP = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Health")
	float CurrentHP = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Health")
	float InvincibleTime = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Health")
	bool bInvincible = false;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Health")
	bool bDead = false;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Health")
	void ResetInvincibility();

	/** 現在の速度フラグに基づいて MaxWalkSpeed を更新する（Ctrl優先）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Speed")
	void UpdateMoveSpeed();

	/** Enhanced Input マッピングコンテキストをローカルプレイヤーに追加する。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|Input")
	void AddDefaultMappingContext();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void ApplyCameraSettings();

	void Move(const FInputActionValue& Value);
	void StartSlow(const FInputActionValue& Value);
	void StopSlow(const FInputActionValue& Value);
	void StartDash(const FInputActionValue& Value);
	void StopDash(const FInputActionValue& Value);
	void DoJumpStart(const FInputActionValue& Value);
	void DoJumpEnd(const FInputActionValue& Value);

	// ==== コンポーネント ====
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Camera")
	TObjectPtr<UCameraComponent> TopDownCamera;

	/** プレイヤーの視認用の簡易メッシュ（後でBPで差し替え可能）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Danmaku|Visual")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	// ==== Input（BP側でアセットを割り当て） ====
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Danmaku|Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Danmaku|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Danmaku|Input")
	TObjectPtr<UInputAction> SlowAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Danmaku|Input")
	TObjectPtr<UInputAction> DashAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Danmaku|Input")
	TObjectPtr<UInputAction> JumpAction;

private:
	bool bMappingContextAdded = false;
	FTimerHandle InvincibleTimer;
};
