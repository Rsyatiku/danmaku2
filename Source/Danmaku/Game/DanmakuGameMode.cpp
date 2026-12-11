#include "Game/DanmakuGameMode.h"
#include "Player/DanmakuCharacter.h"
#include "UI/DanmakuHUD.h"

ADanmakuGameMode::ADanmakuGameMode()
{
	DefaultPawnClass = ADanmakuCharacter::StaticClass();
	HUDClass = ADanmakuHUD::StaticClass();
}
