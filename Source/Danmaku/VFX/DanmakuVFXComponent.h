#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DanmakuVFXComponent.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

/** VFX 1件分の登録内容。 */
USTRUCT(BlueprintType)
struct FDanmakuVFXEntry
{
	GENERATED_BODY()

	/** 再生する Niagara System。未設定なら安全にスキップされる。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	TSoftObjectPtr<UNiagaraSystem> System;

	/** ループ再生（オーラ・移動など）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	bool bLooping = false;

	/** 同時に存在できる最大数。超えた分は古いものから破棄。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	int32 MaxInstances = 8;

	/** 自動破棄までの時間（秒）。0以下で無効。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	float MaxLifetime = 0.0f;
};

/** 色・サイズ・発生量などの共通パラメータ。Niagara 側は User.* で受け取る。 */
USTRUCT(BlueprintType)
struct FDanmakuVFXStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	FLinearColor Color = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	FLinearColor SecondaryColor = FLinearColor(0.0f, 0.0f, 0.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	float ParticleScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	float SpawnRate = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	float ParticleLifetime = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	float Speed = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	float Intensity = 1.0f;
};

/** 再生中のインスタンス管理用。 */
USTRUCT()
struct FDanmakuVFXActiveInstance
{
	GENERATED_BODY()

	UPROPERTY()
	FName EffectId;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> Component;

	UPROPERTY()
	bool bLooping = false;

	UPROPERTY()
	float MaxLifetime = 0.0f;

	UPROPERTY()
	double StartRealTime = 0.0;
};

/**
 * Niagara 演出の統合レイヤー。
 *
 * - エフェクトの登録・再生・停止・一時停止・再生位置の制御
 * - 色・サイズ・発生量・寿命・速度などの User Parameter 設定
 * - 不要になったエフェクトの自動停止・破棄（実時間ベース）
 * - Niagara アセット未設定時は何もせず安全にスキップ
 *
 * ダメージ判定などのゲーム処理は一切持たず、演出のみを担当する。
 * 任意のアクター（プレイヤー・ボス・弾・背景・UI など）に追加できる。
 */
UCLASS(ClassGroup = (Danmaku), meta = (BlueprintSpawnableComponent))
class DANMAKU_API UDanmakuVFXComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDanmakuVFXComponent();

	/** エフェクト登録。BP の Details で System を割り当てる。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	TMap<FName, FDanmakuVFXEntry> Effects;

	/** 移動速度に応じて Move エフェクトを自動で出し入れする。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	bool bAutoMoveEffect = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	FName MoveEffectId = TEXT("Player_Move");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Danmaku|VFX")
	float MoveSpeedThreshold = 50.0f;

	// ==== 登録 ====
	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	void RegisterEffect(FName EffectId, UNiagaraSystem* System, bool bLooping = false, int32 MaxInstances = 8, float MaxLifetime = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	void UnregisterEffect(FName EffectId);

	// ==== 再生制御 ====
	/** エフェクトを再生する。未登録・未設定なら nullptr を返して何もしない。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	UNiagaraComponent* PlayEffect(FName EffectId, const FDanmakuVFXStyle& Style, bool bAttachToOwner = true, FName SocketName = NAME_None);

	/** 色だけ指定して再生する簡易版。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	UNiagaraComponent* PlayEffectWithColor(FName EffectId, FLinearColor Color, bool bAttachToOwner = true);

	/** 指定位置で再生する（所有者に追従しない）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	UNiagaraComponent* PlayEffectAt(FName EffectId, FVector Location, FRotator Rotation, const FDanmakuVFXStyle& Style);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	void StopEffect(FName EffectId, bool bImmediate = false);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	void StopAllEffects(bool bImmediate = false);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	void SetEffectPaused(FName EffectId, bool bPaused);

	/** 再生位置を秒で指定する（DesiredAge モード）。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	void SetEffectAge(FName EffectId, float AgeSeconds);

	// ==== パラメータ ====
	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	void SetEffectFloat(FName EffectId, FName ParameterName, float Value);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	void SetEffectColor(FName EffectId, FName ParameterName, FLinearColor Value);

	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	void SetEffectVector(FName EffectId, FName ParameterName, FVector Value);

	/** 共通パラメータ（User.Color 等）を一括設定する。 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX")
	static void ApplyStyleToComponent(UNiagaraComponent* Component, const FDanmakuVFXStyle& Style);

	/**
	 * 任意の場所に一発だけ再生する（弾の命中・消滅など）。
	 * System が未設定なら何もしない。
	 */
	UFUNCTION(BlueprintCallable, Category = "Danmaku|VFX", meta = (WorldContext = "WorldContextObject"))
	static UNiagaraComponent* SpawnOneShotAt(const UObject* WorldContextObject, UNiagaraSystem* System,
		FVector Location, FRotator Rotation, const FDanmakuVFXStyle& Style);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	FDanmakuVFXEntry* FindEntry(FName EffectId);
	UNiagaraSystem* ResolveSystem(FName EffectId);

	UNiagaraComponent* SpawnEffectInternal(FName EffectId, const FDanmakuVFXStyle& Style,
		bool bAttachToOwner, FName SocketName, const FVector& Location, const FRotator& Rotation);

	void RemoveInstance(int32 Index, bool bImmediate);
	void TrimInstances(FName EffectId, int32 MaxInstances);
	void UpdateMoveEffect();

	UPROPERTY()
	TArray<FDanmakuVFXActiveInstance> ActiveInstances;

	/** 解決済みシステムのキャッシュ。 */
	UPROPERTY()
	TMap<FName, TObjectPtr<UNiagaraSystem>> ResolvedSystemCache;

	bool bMoveEffectPlaying = false;
};
