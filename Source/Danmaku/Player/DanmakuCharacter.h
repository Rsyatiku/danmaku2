#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DanmakuCharacter.generated.h"

class ADanmakuBoss;
class ADanmakuHomingBullet;
class ADanmakuPlayerLaser;
class UCameraComponent;
class UInputAction;
class UMaterialInstanceDynamic;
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
	float ViewDistance = 1500.0f;

	/** 見下ろし角度（Pitch）。-38 で奥行きを確認しやすい斜め視点。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Camera")
	FRotator ViewAngle = FRotator(-38.0f, 0.0f, 0.0f);

	/** カメラがプレイヤーを滑らかに追従する（バネのような遅れ）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Camera")
	bool bEnableCameraFollowLag = true;

	/** 追従の速さ。大きいほど機敏に、小さいほど遅れて追う。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Camera")
	float CameraFollowLagSpeed = 10.0f;

	// ==== 移動/ジャンプ設定 ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Movement")
	float AirControl = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Movement")
	float JumpVelocity = 600.0f;

	// ==== 見た目 ====
	/** 通常時の発光色（青）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Visual")
	FLinearColor PlayerGlowColor = FLinearColor(0.01f, 0.25f, 1.6f, 1.0f);

	/** 無敵中の発光色（金）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Visual")
	FLinearColor InvincibleGlowColor = FLinearColor(1.6f, 0.9f, 0.03f, 1.0f);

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

	// ==== 通常攻撃（ホーミングショット） ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	TSubclassOf<ADanmakuHomingBullet> HomingBulletClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	float FireInterval = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	float BulletSpeed = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	float BulletDamage = 2.0f;

	/** 1秒あたりの最大旋回角度（度）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	float HomingStrength = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Attack")
	float HomingRange = 3000.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Attack")
	int32 ShotsFired = 0;

	// ==== 必殺技（巨大レーザー） ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bomb")
	TSubclassOf<ADanmakuPlayerLaser> PlayerLaserClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bomb")
	float BombChargeTime = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bomb")
	float BombLaserDuration = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bomb")
	float BombLaserLength = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bomb")
	float BombLaserWidth = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bomb")
	float BombTotalDamage = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bomb")
	float BombDamageInterval = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|Bomb")
	float BombCooldown = 30.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Danmaku|Bomb")
	bool bBombActive = false;

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Attack")
	void StartFire();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Attack")
	void StopFire();

	UFUNCTION(BlueprintCallable, Category = "Danmaku|Bomb")
	void ActivateBomb();

	UFUNCTION(BlueprintPure, Category = "Danmaku|Bomb")
	bool CanActivateBomb() const;

	UFUNCTION(BlueprintPure, Category = "Danmaku|Bomb")
	float GetBombCooldownRemaining() const;

	UFUNCTION(BlueprintPure, Category = "Danmaku|Attack")
	ADanmakuBoss* FindNearestEnemy() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void ApplyCameraSettings();
	void ApplyPlayerVisual();

	/** 無敵中は金色、それ以外は青色にプレイヤーの色を更新する。 */
	void UpdatePlayerVisualColor();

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Danmaku|Input")
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Danmaku|Input")
	TObjectPtr<UInputAction> BombAction;

private:
	void FireOneShot();
	void EndBomb();

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BodyMID;

	bool bMappingContextAdded = false;
	FTimerHandle InvincibleTimer;
	FTimerHandle FireTimer;
	FTimerHandle BombTimer;
	float BombReadyTime = 0.0f;
	TWeakObjectPtr<ADanmakuPlayerLaser> ActiveBombLaser;
};
