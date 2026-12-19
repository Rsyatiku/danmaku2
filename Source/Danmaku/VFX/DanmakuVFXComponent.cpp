#include "VFX/DanmakuVFXComponent.h"

#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "NiagaraCommon.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

namespace
{
	FName MakeUserParamName(FName ParameterName)
	{
		const FString Name = ParameterName.ToString();
		return Name.StartsWith(TEXT("User.")) ? ParameterName : FName(*FString::Printf(TEXT("User.%s"), *Name));
	}
}

UDanmakuVFXComponent::UDanmakuVFXComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
}

void UDanmakuVFXComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UDanmakuVFXComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopAllEffects(true);
	Super::EndPlay(EndPlayReason);
}

FDanmakuVFXEntry* UDanmakuVFXComponent::FindEntry(FName EffectId)
{
	return Effects.Find(EffectId);
}

UNiagaraSystem* UDanmakuVFXComponent::ResolveSystem(FName EffectId)
{
	// キャッシュ済み
	if (const TObjectPtr<UNiagaraSystem>* Cached = ResolvedSystemCache.Find(EffectId))
	{
		return Cached->Get();
	}

	UNiagaraSystem* System = nullptr;

	const FDanmakuVFXEntry* Entry = Effects.Find(EffectId);
	if (Entry && !Entry->System.IsNull())
	{
		System = Entry->System.LoadSynchronous();
	}

	// 未設定なら命名規則で検索: /Game/Danmaku/VFX/NS_{EffectId}
	if (!System)
	{
		const FString Name = EffectId.ToString();
		const FString Path = FString::Printf(TEXT("/Game/Danmaku/VFX/NS_%s.NS_%s"), *Name, *Name);
		System = LoadObject<UNiagaraSystem>(nullptr, *Path);
	}

	if (System)
	{
		ResolvedSystemCache.Add(EffectId, System);
	}
	return System;
}

void UDanmakuVFXComponent::RegisterEffect(FName EffectId, UNiagaraSystem* System, bool bLooping, int32 MaxInstances, float MaxLifetime)
{
	FDanmakuVFXEntry Entry;
	Entry.System = System;
	Entry.bLooping = bLooping;
	Entry.MaxInstances = FMath::Max(1, MaxInstances);
	Entry.MaxLifetime = MaxLifetime;
	Effects.Add(EffectId, Entry);
}

void UDanmakuVFXComponent::UnregisterEffect(FName EffectId)
{
	StopEffect(EffectId);
	Effects.Remove(EffectId);
}

UNiagaraComponent* UDanmakuVFXComponent::PlayEffect(FName EffectId, const FDanmakuVFXStyle& Style, bool bAttachToOwner, FName SocketName)
{
	return SpawnEffectInternal(EffectId, Style, bAttachToOwner, SocketName, FVector::ZeroVector, FRotator::ZeroRotator);
}

UNiagaraComponent* UDanmakuVFXComponent::PlayEffectWithColor(FName EffectId, FLinearColor Color, bool bAttachToOwner)
{
	FDanmakuVFXStyle Style;
	Style.Color = Color;
	return PlayEffect(EffectId, Style, bAttachToOwner);
}

UNiagaraComponent* UDanmakuVFXComponent::PlayEffectAt(FName EffectId, FVector Location, FRotator Rotation, const FDanmakuVFXStyle& Style)
{
	return SpawnEffectInternal(EffectId, Style, false, NAME_None, Location, Rotation);
}

UNiagaraComponent* UDanmakuVFXComponent::SpawnEffectInternal(FName EffectId, const FDanmakuVFXStyle& Style,
	bool bAttachToOwner, FName SocketName, const FVector& Location, const FRotator& Rotation)
{
	UNiagaraSystem* System = ResolveSystem(EffectId);
	UWorld* World = GetWorld();
	if (!System || !World)
	{
		// アセット未設定: 何もしない（ゲーム処理には影響なし）
		return nullptr;
	}

	AActor* Owner = GetOwner();
	FDanmakuVFXEntry* Entry = FindEntry(EffectId);
	TrimInstances(EffectId, FMath::Max(1, Entry ? Entry->MaxInstances : 8));

	UNiagaraComponent* Component = NewObject<UNiagaraComponent>(Owner ? static_cast<UObject*>(Owner) : static_cast<UObject*>(this));
	if (!Component)
	{
		return nullptr;
	}

	Component->bAutoActivate = false;
	Component->RegisterComponent();
	Component->SetAsset(System);

	if (Owner && bAttachToOwner && Owner->GetRootComponent())
	{
		Component->AttachToComponent(Owner->GetRootComponent(),
			FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
		Component->SetRelativeLocation(FVector::ZeroVector);
	}
	else
	{
		Component->SetWorldLocationAndRotation(Location, Rotation);
	}

	ApplyStyleToComponent(Component, Style);
	Component->Activate(true);

	FDanmakuVFXActiveInstance Instance;
	Instance.EffectId = EffectId;
	Instance.Component = Component;
	Instance.bLooping = Entry ? Entry->bLooping : false;
	Instance.MaxLifetime = Entry ? Entry->MaxLifetime : 0.0f;
	Instance.StartRealTime = FPlatformTime::Seconds();
	ActiveInstances.Add(Instance);

	return Component;
}

void UDanmakuVFXComponent::TrimInstances(FName EffectId, int32 MaxInstances)
{
	int32 Matching = 0;
	for (const FDanmakuVFXActiveInstance& Instance : ActiveInstances)
	{
		if (Instance.EffectId == EffectId)
		{
			++Matching;
		}
	}

	int32 ToRemove = Matching - MaxInstances + 1;
	for (int32 Index = 0; Index < ActiveInstances.Num() && ToRemove > 0;)
	{
		if (ActiveInstances[Index].EffectId == EffectId)
		{
			RemoveInstance(Index, false);
			--ToRemove;
		}
		else
		{
			++Index;
		}
	}
}

void UDanmakuVFXComponent::RemoveInstance(int32 Index, bool bImmediate)
{
	if (!ActiveInstances.IsValidIndex(Index))
	{
		return;
	}

	if (UNiagaraComponent* Component = ActiveInstances[Index].Component)
	{
		if (bImmediate)
		{
			Component->DeactivateImmediate();
		}
		else
		{
			Component->Deactivate();
		}
		Component->DestroyComponent();
	}
	ActiveInstances.RemoveAt(Index);
}

void UDanmakuVFXComponent::StopEffect(FName EffectId, bool bImmediate)
{
	for (int32 Index = ActiveInstances.Num() - 1; Index >= 0; --Index)
	{
		if (ActiveInstances[Index].EffectId == EffectId)
		{
			RemoveInstance(Index, bImmediate);
		}
	}
}

void UDanmakuVFXComponent::StopAllEffects(bool bImmediate)
{
	for (int32 Index = ActiveInstances.Num() - 1; Index >= 0; --Index)
	{
		RemoveInstance(Index, bImmediate);
	}
	bMoveEffectPlaying = false;
}

void UDanmakuVFXComponent::SetEffectPaused(FName EffectId, bool bPaused)
{
	for (FDanmakuVFXActiveInstance& Instance : ActiveInstances)
	{
		if (Instance.EffectId == EffectId && Instance.Component)
		{
			Instance.Component->SetPaused(bPaused);
		}
	}
}

void UDanmakuVFXComponent::SetEffectAge(FName EffectId, float AgeSeconds)
{
	for (FDanmakuVFXActiveInstance& Instance : ActiveInstances)
	{
		if (Instance.EffectId == EffectId && Instance.Component)
		{
			Instance.Component->SetDesiredAge(FMath::Max(0.0f, AgeSeconds));
			Instance.Component->SeekToDesiredAge(FMath::Max(0.0f, AgeSeconds));
		}
	}
}

void UDanmakuVFXComponent::SetEffectFloat(FName EffectId, FName ParameterName, float Value)
{
	const FName Param = MakeUserParamName(ParameterName);
	for (FDanmakuVFXActiveInstance& Instance : ActiveInstances)
	{
		if (Instance.EffectId == EffectId && Instance.Component)
		{
			Instance.Component->SetVariableFloat(Param, Value);
		}
	}
}

void UDanmakuVFXComponent::SetEffectColor(FName EffectId, FName ParameterName, FLinearColor Value)
{
	const FName Param = MakeUserParamName(ParameterName);
	for (FDanmakuVFXActiveInstance& Instance : ActiveInstances)
	{
		if (Instance.EffectId == EffectId && Instance.Component)
		{
			Instance.Component->SetVariableLinearColor(Param, Value);
		}
	}
}

void UDanmakuVFXComponent::SetEffectVector(FName EffectId, FName ParameterName, FVector Value)
{
	const FName Param = MakeUserParamName(ParameterName);
	for (FDanmakuVFXActiveInstance& Instance : ActiveInstances)
	{
		if (Instance.EffectId == EffectId && Instance.Component)
		{
			Instance.Component->SetVariableVec3(Param, Value);
		}
	}
}

void UDanmakuVFXComponent::ApplyStyleToComponent(UNiagaraComponent* Component, const FDanmakuVFXStyle& Style)
{
	if (!Component)
	{
		return;
	}

	Component->SetVariableLinearColor(MakeUserParamName(FName(TEXT("Color"))), Style.Color);
	Component->SetVariableLinearColor(MakeUserParamName(FName(TEXT("SecondaryColor"))), Style.SecondaryColor);
	Component->SetVariableFloat(MakeUserParamName(FName(TEXT("ParticleScale"))), Style.ParticleScale);
	Component->SetVariableFloat(MakeUserParamName(FName(TEXT("SpawnRate"))), Style.SpawnRate);
	Component->SetVariableFloat(MakeUserParamName(FName(TEXT("ParticleLifetime"))), Style.ParticleLifetime);
	Component->SetVariableFloat(MakeUserParamName(FName(TEXT("Speed"))), Style.Speed);
	Component->SetVariableFloat(MakeUserParamName(FName(TEXT("Intensity"))), Style.Intensity);
}

UNiagaraComponent* UDanmakuVFXComponent::SpawnOneShotAt(const UObject* WorldContextObject, UNiagaraSystem* System,
	FVector Location, FRotator Rotation, const FDanmakuVFXStyle& Style)
{
	if (!System || !WorldContextObject)
	{
		return nullptr;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	// 弾の命中・消滅など、所有者を持たない一発演出。自動破棄はエンジンに任せる。
	UNiagaraComponent* Component = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		World, System, Location, Rotation, FVector(1.0f), /*bAutoDestroy=*/true, /*bAutoActivate=*/true);
	if (Component)
	{
		ApplyStyleToComponent(Component, Style);
	}
	return Component;
}

void UDanmakuVFXComponent::UpdateMoveEffect()
{
	if (!bAutoMoveEffect)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	const float Speed = Owner->GetVelocity().Size2D();
	if (Speed > MoveSpeedThreshold)
	{
		if (!bMoveEffectPlaying)
		{
			// 速度に応じて発生量を調整
			FDanmakuVFXStyle Style;
			Style.SpawnRate = FMath::Clamp(Speed / 600.0f, 0.25f, 2.0f);
			Style.Intensity = Style.SpawnRate;
			bMoveEffectPlaying = (PlayEffect(MoveEffectId, Style, /*bAttachToOwner=*/true) != nullptr);
		}
	}
	else if (bMoveEffectPlaying)
	{
		StopEffect(MoveEffectId);
		bMoveEffectPlaying = false;
	}
}

void UDanmakuVFXComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateMoveEffect();

	// 寿命切れ・再生終了したエフェクトの自動破棄
	const double Now = FPlatformTime::Seconds();
	for (int32 Index = ActiveInstances.Num() - 1; Index >= 0; --Index)
	{
		FDanmakuVFXActiveInstance& Instance = ActiveInstances[Index];
		UNiagaraComponent* Component = Instance.Component;

		bool bRemove = false;
		if (!Component)
		{
			bRemove = true;
		}
		else
		{
			const double Age = Now - Instance.StartRealTime;
			if (Instance.MaxLifetime > 0.0f && Age >= Instance.MaxLifetime)
			{
				bRemove = true;
			}
			else if (!Instance.bLooping && Age > 0.2 && !Component->IsActive())
			{
				// 一発エフェクトが自然終了
				bRemove = true;
			}
		}

		if (bRemove)
		{
			RemoveInstance(Index, false);
		}
	}

	// 移動エフェクトが自然終了していたら状態をリセット
	if (bMoveEffectPlaying)
	{
		bool bFound = false;
		for (const FDanmakuVFXActiveInstance& Instance : ActiveInstances)
		{
			if (Instance.EffectId == MoveEffectId)
			{
				bFound = true;
				break;
			}
		}
		if (!bFound)
		{
			bMoveEffectPlaying = false;
		}
	}
}
