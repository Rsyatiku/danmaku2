#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DanmakuGameMode.generated.h"

/**
 * 弾幕ゲーム用 GameMode。
 * DefaultPawn は ADanmakuCharacter（BP 子クラスで上書き推奨）。
 */
UCLASS()
class DANMAKU_API ADanmakuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADanmakuGameMode();
};
