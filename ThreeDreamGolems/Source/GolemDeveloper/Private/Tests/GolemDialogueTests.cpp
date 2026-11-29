#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Definitions/GolemConversationDefinition.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Runtime/GolemDialogueComponent.h"

namespace GolemDialogueTests
{
	class FWorld final
	{
	public:
		FWorld()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true,
				ERHIFeatureLevel::Num, &Values);
			Owner = World->SpawnActor<AActor>();
		}
		~FWorld()
		{
			World->DestroyWorld(false);
		}
		UWorld* World = nullptr;
		AActor* Owner = nullptr;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDialogueChoiceTest, "Golem.Dialogue.HostCancelAndDurableChoice",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FGolemDialogueChoiceTest::RunTest(const FString& Parameters)
{
	GolemDialogueTests::FWorld Fixture;
	UGolemDialogueComponent* Dialogue = NewObject<UGolemDialogueComponent>(Fixture.Owner);
	Fixture.Owner->AddInstanceComponent(Dialogue);
	Dialogue->RegisterComponent();
	UGolemConversationDefinition* Definition = NewObject<UGolemConversationDefinition>();
	Definition->TrySetIdentity(TEXT("ChoiceConversation"), TEXT("GolemConversation"));
	Definition->NpcId = TEXT("SyntheticNpc");
	Definition->FirstNodeId = TEXT("Choice");
	FGolemDialogueNode Choice;
	Choice.NodeId = TEXT("Choice");
	Choice.Text = FText::FromString(TEXT("Choose a route"));
	Choice.Choices.Add(TEXT("Left"), TEXT("End"));
	Choice.Choices.Add(TEXT("Right"), TEXT("End"));
	FGolemDialogueNode End;
	End.NodeId = TEXT("End");
	End.Text = FText::FromString(TEXT("Confirmed route"));
	Definition->Nodes = {Choice, End};
	TestTrue(TEXT("Choice graph validates"), Definition->ValidateConversation().IsSuccess());
	TestTrue(TEXT("Real conversation starts"), Dialogue->StartConversation(Definition).IsSuccess());
	bool bFinished = false;
	const int64 InitialRevision = Dialogue->GetSnapshot().Revision;
	TestFalse(TEXT("Guest cannot advance shared cursor"),
		Dialogue->AdvanceConversation(false, InitialRevision, TEXT("Left"), bFinished).IsSuccess());
	TestEqual(TEXT("Rejected guest intent retains cursor revision"), Dialogue->GetSnapshot().Revision, InitialRevision);
	TestFalse(TEXT("Unauthored choice rejected"),
		Dialogue->AdvanceConversation(true, InitialRevision, TEXT("Unknown"), bFinished).IsSuccess());
	Dialogue->CancelConversation();
	TestFalse(TEXT("Cancel has no completion"), bFinished);
	TestTrue(TEXT("Cancel allows re-entry"), Dialogue->StartConversation(Definition).IsSuccess());
	TestEqual(TEXT("Re-entry uses authored first node"), Dialogue->GetSnapshot().NodeId, Definition->FirstNodeId);
	TestTrue(TEXT("Host choice commits"),
		Dialogue->AdvanceConversation(true, Dialogue->GetSnapshot().Revision, TEXT("Left"), bFinished).IsSuccess());
	TestFalse(TEXT("Choice step is not final completion"), bFinished);
	TestTrue(TEXT("Final node completes"),
		Dialogue->AdvanceConversation(true, Dialogue->GetSnapshot().Revision, NAME_None, bFinished).IsSuccess() && bFinished);
	const FGolemDialogueSnapshot Saved = Dialogue->GetSnapshot();
	TestTrue(TEXT("Completed choice is retained independently of actor"),
		Saved.Choices.Find(TEXT("ChoiceConversation_Choice")) != nullptr
		&& *Saved.Choices.Find(TEXT("ChoiceConversation_Choice")) == TEXT("Left"));
	UGolemDialogueComponent* Restored = NewObject<UGolemDialogueComponent>(Fixture.Owner);
	Fixture.Owner->AddInstanceComponent(Restored);
	Restored->RegisterComponent();
	TestTrue(TEXT("New participant restores durable choice"), Restored->RestoreChoices(Saved).IsSuccess());
	TestTrue(TEXT("Restored conversation re-entry"), Restored->StartConversation(Definition).IsSuccess());
	TestFalse(TEXT("Re-entry cannot rewrite retained choice"),
		Restored->AdvanceConversation(true, Restored->GetSnapshot().Revision, TEXT("Right"), bFinished).IsSuccess());
	const FGolemDialogueNode Duplicate = Definition->Nodes[0];
	Definition->Nodes.Add(Duplicate);
	TestFalse(TEXT("Duplicate dialogue nodes rejected"), Definition->ValidateConversation().IsSuccess());
	return true;
}

#endif
