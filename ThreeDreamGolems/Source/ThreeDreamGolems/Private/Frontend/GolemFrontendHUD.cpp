#include "Frontend/GolemFrontendHUD.h"

#include "Engine/Canvas.h"
#include "Frontend/GolemFrontendPlayerController.h"
#include "Rooms/GolemRoomModel.h"
#include "Text/GolemText.h"

TArray<FString> AGolemFrontendHUD::BuildLines() const
{
	TArray<FString> Lines;
	const AGolemFrontendPlayerController* Player = Cast<AGolemFrontendPlayerController>(PlayerOwner);
	const UGolemRoomModel* Model = Player != nullptr ? Player->GetRoomModel() : nullptr;
	Lines.Add(GolemText::GetString(TEXT("Room.Title")));
	Lines.Add(GolemText::GetString(TEXT("Room.Help")));
	if (Model == nullptr)
	{
		return Lines;
	}
	if (!Model->GetNotice().IsEmpty())
	{
		Lines.Add(Model->GetNotice().ToText().ToString());
	}
	Lines.Add(FString());
	for (int32 Index = 0; Index < Model->GetRooms().Num(); ++Index)
	{
		const FGolemSessionInfo& Room = Model->GetRooms()[Index];
		FGolemLine Why;
		FString Line = FString(Index == Model->GetSelectedRoom() ? TEXT("> ") : TEXT("  ")) + UGolemRoomModel::DescribeRoom(Room).ToText().ToString();
		if (!UGolemRoomModel::CanEnter(Room, &Why))
		{
			Line += TEXT("  (") + Why.ToText().ToString() + TEXT(")");
		}
		Lines.Add(Line);
	}
	if (Model->GetRooms().IsValidIndex(Model->GetSelectedRoom()))
	{
		const FString Golem = Model->GetSelectedGolem() == INDEX_NONE ? GolemText::GetString(TEXT("Room.Golem.Any"))
			: GolemText::GetString(FName(*FString::Printf(TEXT("Room.Golem.%d"), Model->GetSelectedGolem())));
		Lines.Add(GolemText::Format(TEXT("Room.GolemChoice"), { Golem }).ToString());
	}
	if (!Model->GetStatusLine().IsEmpty())
	{
		Lines.Add(Model->GetStatusLine().ToText().ToString());
	}
	return Lines;
}

void AGolemFrontendHUD::DrawHUD()
{
	Super::DrawHUD();
	if (Canvas == nullptr)
	{
		return;
	}
	const float Unit = FMath::Clamp(Canvas->SizeY / 800.0f, 1.0f, 3.0f);
	float Y = 60.0f * Unit;
	bool bTitle = true;
	for (const FString& Line : BuildLines())
	{
		if (!Line.IsEmpty())
		{
			DrawText(Line, bTitle ? FLinearColor(1.0f, 0.85f, 0.3f) : FLinearColor::White, 60.0f * Unit, Y, nullptr, (bTitle ? 2.0f : 1.3f) * Unit);
		}
		Y += (bTitle ? 56.0f : 30.0f) * Unit;
		bTitle = false;
	}
}
