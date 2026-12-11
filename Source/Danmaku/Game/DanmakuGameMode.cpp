#include "Game/DanmakuGameMode.h"
#include "Player/DanmakuCharacter.h"

ADanmakuGameMode::ADanmakuGameMode()
{
	DefaultPawnClass = ADanmakuCharacter::StaticClass();
}
