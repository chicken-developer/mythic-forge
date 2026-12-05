#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GolemFrontendHUD.generated.h"

/** Grey-box drawing of the room screen: the rooms found, the choice, what is going on. Text from the text table. */
UCLASS()
class THREEDREAMGOLEMS_API AGolemFrontendHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** The lines the screen shows, top to bottom; tests read them. */
	TArray<FString> BuildLines() const;
};
