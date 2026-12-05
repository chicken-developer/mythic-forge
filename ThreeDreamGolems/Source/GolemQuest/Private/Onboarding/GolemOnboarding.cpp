#include "Onboarding/GolemOnboarding.h"

#include "Day/GolemDayActions.h"

const FName UGolemOnboardingDefinition::IntroFlag(TEXT("Story_IntroDream"));
const FName UGolemOnboardingDefinition::FirstDayFlag(TEXT("Story_FirstDay"));
const FName UGolemOnboardingDefinition::FirstNightFlag(TEXT("Story_FirstNight"));

namespace
{
	FGolemResult GolemOnboardingFailure(const TCHAR* Context)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, Context, FText::GetEmpty());
	}

	bool GolemIntroStepsValid(const TArray<FGolemIntroStep>& Steps)
	{
		if (Steps.IsEmpty())
		{
			return false;
		}
		for (const FGolemIntroStep& Step : Steps)
		{
			if (Step.StepId.IsNone() || Step.Required < 1)
			{
				return false;
			}
		}
		return true;
	}
}

UGolemOnboardingDefinition::UGolemOnboardingDefinition()
{
	DefinitionType = TEXT("GolemOnboarding");
}

FGolemResult UGolemOnboardingDefinition::TrySetIntro(const TArray<FGolemIntroStep>& InSteps, const FPrimaryAssetId& InPracticeXenon,
	const FPrimaryAssetId& InXeros, const float InXerosMinSeconds, const float InXerosMaxSeconds, const float InProtectHealthFraction)
{
	if (!GolemIntroStepsValid(InSteps) || !InPracticeXenon.IsValid() || !InXeros.IsValid() || !FMath::IsFinite(InXerosMinSeconds)
		|| !FMath::IsFinite(InXerosMaxSeconds) || InXerosMinSeconds < 1.0f || InXerosMaxSeconds <= InXerosMinSeconds
		|| !FMath::IsFinite(InProtectHealthFraction) || InProtectHealthFraction <= 0.0f || InProtectHealthFraction > 1.0f)
	{
		return GolemOnboardingFailure(TEXT("OnboardingIntro"));
	}
	IntroSteps = InSteps;
	PracticeXenonId = InPracticeXenon;
	XerosId = InXeros;
	XerosMinSeconds = InXerosMinSeconds;
	XerosMaxSeconds = InXerosMaxSeconds;
	ProtectHealthFraction = InProtectHealthFraction;
	return FGolemResult::Success();
}

FGolemResult UGolemOnboardingDefinition::TrySetFirstNight(const float InMixedVoidChance, const bool bInCardAtFirstArena)
{
	if (!FMath::IsFinite(InMixedVoidChance) || InMixedVoidChance < 0.0f || InMixedVoidChance > 1.0f)
	{
		return GolemOnboardingFailure(TEXT("OnboardingFirstNight"));
	}
	FirstNightMixedVoidChance = InMixedVoidChance;
	bCardAtFirstArena = bInCardAtFirstArena;
	return FGolemResult::Success();
}

FGolemResult UGolemOnboardingDefinition::TrySetConversations(const FPrimaryAssetId& InWakeConversation)
{
	if (!InWakeConversation.IsValid())
	{
		return GolemOnboardingFailure(TEXT("OnboardingConversation"));
	}
	WakeConversationId = InWakeConversation;
	return FGolemResult::Success();
}

FGolemResult UGolemOnboardingDefinition::ValidateOnboarding() const
{
	if (!GolemIntroStepsValid(IntroSteps) || !PracticeXenonId.IsValid() || !XerosId.IsValid() || XerosMinSeconds < 1.0f
		|| XerosMaxSeconds <= XerosMinSeconds || ProtectHealthFraction <= 0.0f || ProtectHealthFraction > 1.0f
		|| FirstNightMixedVoidChance < 0.0f || FirstNightMixedVoidChance > 1.0f || !WakeConversationId.IsValid())
	{
		return GolemOnboardingFailure(TEXT("OnboardingDefinition"));
	}
	return FGolemResult::Success();
}

bool GolemOnboarding::ShouldPlayIntro(const FGolemWorldProgress& Progress)
{
	// A world with days behind it was made before the opening dream existed: it is not sent back to the start.
	return !Progress.bNightInProgress && Progress.DayNumber <= 1 && !GolemDayActions::HasStoryFlag(Progress, UGolemOnboardingDefinition::IntroFlag)
		&& !GolemDayActions::HasStoryFlag(Progress, UGolemOnboardingDefinition::FirstNightFlag);
}

FGolemIntroState GolemOnboarding::StartIntro(const TArray<FGolemIntroStep>& Steps)
{
	FGolemIntroState State;
	State.bActive = true;
	if (!Steps.IsEmpty())
	{
		State.StepId = Steps[0].StepId;
		State.Required = Steps[0].Required;
	}
	return State;
}

bool GolemOnboarding::CountIntroAction(FGolemIntroState& State, const TArray<FGolemIntroStep>& Steps, const FName ActionId)
{
	if (!State.bActive || State.bXeros || !Steps.IsValidIndex(State.StepIndex) || Steps[State.StepIndex].StepId != ActionId)
	{
		return false;
	}
	++State.Done;
	if (State.Done >= Steps[State.StepIndex].Required)
	{
		++State.StepIndex;
		State.Done = 0;
		State.StepId = Steps.IsValidIndex(State.StepIndex) ? Steps[State.StepIndex].StepId : FName();
		State.Required = Steps.IsValidIndex(State.StepIndex) ? Steps[State.StepIndex].Required : 0;
	}
	return true;
}

bool GolemOnboarding::IsXerosDue(const FGolemIntroState& State, const TArray<FGolemIntroStep>& Steps)
{
	return State.bActive && !State.bXeros && State.StepIndex >= Steps.Num();
}

int32 GolemOnboarding::GolemsXerosTakes(const double Seconds, const float MinSeconds, const float MaxSeconds, const int32 PartySize)
{
	if (PartySize <= 0 || Seconds < MinSeconds)
	{
		return 0;
	}
	if (Seconds >= MaxSeconds || MaxSeconds <= MinSeconds)
	{
		return PartySize;
	}
	// The first falls at the minimum, the last at the maximum, the others evenly in between.
	const double Share = (Seconds - MinSeconds) / (MaxSeconds - MinSeconds);
	return FMath::Clamp(1 + FMath::FloorToInt32(Share * (PartySize - 1) + KINDA_SMALL_NUMBER), 1, PartySize);
}

bool GolemOnboarding::IsFirstDayGuided(const FGolemWorldProgress& Progress)
{
	return GolemDayActions::HasStoryFlag(Progress, UGolemOnboardingDefinition::IntroFlag)
		&& !GolemDayActions::HasStoryFlag(Progress, UGolemOnboardingDefinition::FirstDayFlag);
}

EGolemGuideStep GolemOnboarding::FirstDayStep(const FGolemWorldProgress& Progress, const FName SuggestedDistrict, const TConstArrayView<FName> StoryFlags)
{
	if (!IsFirstDayGuided(Progress))
	{
		return EGolemGuideStep::None;
	}
	if (Progress.HoursLeft <= 0)
	{
		return EGolemGuideStep::Gate;
	}
	if (!SuggestedDistrict.IsNone() && Progress.FindGuardian(SuggestedDistrict) != nullptr && Progress.GetCluesKnown(SuggestedDistrict) == 0)
	{
		return EGolemGuideStep::Investigate;
	}
	bool bHeardOne = StoryFlags.IsEmpty();
	for (const FName Flag : StoryFlags)
	{
		bHeardOne |= GolemDayActions::HasStoryFlag(Progress, Flag);
	}
	return bHeardOne ? EGolemGuideStep::Gate : EGolemGuideStep::Talk;
}

bool GolemOnboarding::IsFirstNight(const FGolemWorldProgress& Progress)
{
	return GolemDayActions::HasStoryFlag(Progress, UGolemOnboardingDefinition::IntroFlag)
		&& !GolemDayActions::HasStoryFlag(Progress, UGolemOnboardingDefinition::FirstNightFlag);
}
