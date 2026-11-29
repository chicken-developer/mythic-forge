#pragma once

#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace GolemWorldLabel
{
	/**
	 * Turns a label of the grey-box towards the local player's camera, upright. Text in the world has
	 * one readable side: seen from behind it is mirrored, so a label that keeps its map rotation reads
	 * backwards from half of the district.
	 */
	inline void FaceViewer(UTextRenderComponent* Label)
	{
		const UWorld* World = Label != nullptr ? Label->GetWorld() : nullptr;
		const APlayerController* Viewer = World != nullptr ? World->GetFirstPlayerController() : nullptr;
		if (Viewer == nullptr || Viewer->PlayerCameraManager == nullptr)
		{
			return;
		}
		const FVector ToViewer = Viewer->PlayerCameraManager->GetCameraLocation() - Label->GetComponentLocation();
		if (ToViewer.SizeSquared2D() > 1.0)
		{
			Label->SetWorldRotation(FRotator(0.0, ToViewer.Rotation().Yaw, 0.0));
		}
	}
}
