#include "Phase/GolemGamePhase.h"

namespace
{
	void GolemPhaseEnter(FGolemPhaseSnapshot& Phase, const EGolemGamePhase Next, const FGolemPhaseTuning& Tuning,
		const double Now)
	{
		Phase.Phase = Next;
		Phase.PhaseStartServerTime = Now;
		const float Timer = GolemPhaseFlow::TimerSeconds(Next, Tuning);
		Phase.PhaseEndServerTime = Timer > 0.0f ? Now + Timer : 0.0;
		++Phase.Revision;
	}
}

FGolemResult FGolemPhaseTuning::Validate() const
{
	if (!FMath::IsFinite(MorningSeconds) || MorningSeconds < 0.0f || !FMath::IsFinite(DreamGateSeconds)
		|| DreamGateSeconds < 0.0f || !FMath::IsFinite(WakeSeconds) || WakeSeconds < 0.0f
		|| !FMath::IsFinite(ArenaExitSeconds) || ArenaExitSeconds < 0.0f || ArenaCount < 1 || ArenaCount > 8)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("PhaseTuning"), FText::GetEmpty());
	}
	return FGolemResult::Success();
}

FGolemResult FGolemNightTuning::Validate() const
{
	const auto IsShare = [](const float Value)
	{
		return FMath::IsFinite(Value) && Value > 0.0f && Value <= 1.0f;
	};
	if (!FMath::IsFinite(BleedoutSeconds) || BleedoutSeconds < 0.1f || !FMath::IsFinite(ReviveHoldSeconds) || ReviveHoldSeconds < 0.1f
		|| !FMath::IsFinite(ReviveRange) || ReviveRange < 1.0f || !IsShare(ReviveHealthFraction) || !IsShare(RestReturnHealthFraction)
		|| !IsShare(PrincessRescueHealthFraction) || !IsShare(RestPointMinHealthFraction) || PrincessRescuesPerNight < 0
		|| !FMath::IsFinite(PrincessRescueStunSeconds) || PrincessRescueStunSeconds < 0.0f
		|| !FMath::IsFinite(PrincessRescueKnockback) || PrincessRescueKnockback < 0.0f)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("NightTuning"), FText::GetEmpty());
	}
	return FGolemResult::Success();
}

FGolemResult FGolemAssistTuning::Validate() const
{
	if (!FMath::IsFinite(PrincessBlendBelowSeconds) || PrincessBlendBelowSeconds < 0.0f || PrincessBlendsPerEncounter < 0
		|| PrincessReminderWrongHits < 1 || !FMath::IsFinite(PrincessReminderCooldownSeconds) || PrincessReminderCooldownSeconds < 0.0f
		|| !FMath::IsFinite(CompanionHealBelowFraction) || CompanionHealBelowFraction < 0.0f || CompanionHealBelowFraction > 1.0f
		|| !FMath::IsFinite(CompanionBookInterval) || CompanionBookInterval < 0.1f
		|| !FMath::IsFinite(PrincessDayPointInterval) || PrincessDayPointInterval < 1.0f
		|| !FMath::IsFinite(PrincessDayPointSeconds) || PrincessDayPointSeconds < 0.5f)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("AssistTuning"), FText::GetEmpty());
	}
	return FGolemResult::Success();
}

EGolemWipeOutcome FGolemWipeTracker::OnPartyDown(const FGolemNightTuning& Tuning)
{
	if (RescuesUsed < Tuning.PrincessRescuesPerNight)
	{
		++RescuesUsed;
		return EGolemWipeOutcome::PrincessRescue;
	}
	return EGolemWipeOutcome::NightLost;
}

bool GolemPhaseFlow::AllowsJoin(const EGolemGamePhase Phase)
{
	return Phase == EGolemGamePhase::Day || Phase == EGolemGamePhase::DreamHall || Phase == EGolemGamePhase::RestPoint;
}

bool GolemPhaseFlow::IsNightInProgress(const EGolemGamePhase Phase)
{
	return Phase == EGolemGamePhase::DreamGate || Phase == EGolemGamePhase::DreamHall || Phase == EGolemGamePhase::Arena
		|| Phase == EGolemGamePhase::RestPoint || Phase == EGolemGamePhase::Guardian;
}

bool GolemPhaseFlow::CanLose(const EGolemGamePhase Phase)
{
	return Phase == EGolemGamePhase::Arena || Phase == EGolemGamePhase::RestPoint || Phase == EGolemGamePhase::Guardian;
}

float GolemPhaseFlow::TimerSeconds(const EGolemGamePhase Phase, const FGolemPhaseTuning& Tuning)
{
	switch (Phase)
	{
	case EGolemGamePhase::Morning:
		return Tuning.MorningSeconds;
	case EGolemGamePhase::DreamGate:
		return Tuning.DreamGateSeconds;
	case EGolemGamePhase::Wake:
		return Tuning.WakeSeconds;
	default:
		return 0.0f;
	}
}

FGolemPhaseSnapshot GolemPhaseFlow::StartDay(const int32 DayNumber, const FGolemPhaseTuning& Tuning, const double Now,
	const int32 Revision)
{
	FGolemPhaseSnapshot Phase;
	Phase.DayNumber = FMath::Max(DayNumber, 1);
	Phase.Revision = Revision - 1;
	GolemPhaseEnter(Phase, EGolemGamePhase::Morning, Tuning, Now);
	return Phase;
}

FGolemPhaseSnapshot GolemPhaseFlow::StartIntro(const FGolemPhaseTuning& Tuning, const double Now, const int32 Revision)
{
	FGolemPhaseSnapshot Phase;
	Phase.DayNumber = 1;
	Phase.ArenaIndex = 0;
	Phase.bIntro = true;
	Phase.Revision = Revision - 1;
	GolemPhaseEnter(Phase, EGolemGamePhase::Arena, Tuning, Now);
	return Phase;
}

FGolemResult GolemPhaseFlow::TryAdvance(FGolemPhaseSnapshot& InOutPhase, const FGolemPhaseTuning& Tuning, const double Now)
{
	const FGolemResult TuningResult = Tuning.Validate();
	if (!TuningResult.IsSuccess())
	{
		return TuningResult;
	}
	FGolemPhaseSnapshot Next = InOutPhase;
	switch (InOutPhase.Phase)
	{
	case EGolemGamePhase::Morning:
		GolemPhaseEnter(Next, EGolemGamePhase::Day, Tuning, Now);
		break;
	case EGolemGamePhase::Day:
		Next.ArenaIndex = INDEX_NONE;
		Next.ArenasCleared = 0;
		Next.Outcome = EGolemNightOutcome::Pending;
		GolemPhaseEnter(Next, EGolemGamePhase::DreamGate, Tuning, Now);
		break;
	case EGolemGamePhase::DreamGate:
		GolemPhaseEnter(Next, EGolemGamePhase::DreamHall, Tuning, Now);
		break;
	case EGolemGamePhase::DreamHall:
		Next.ArenaIndex = 0;
		GolemPhaseEnter(Next, EGolemGamePhase::Arena, Tuning, Now);
		break;
	case EGolemGamePhase::Arena:
		if (InOutPhase.bIntro)
		{
			// The opening dream has one way out: the team falls.
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("PhaseIntro"), FText::GetEmpty());
		}
		if (InOutPhase.ArenaIndex < 0 || InOutPhase.ArenaIndex >= Tuning.ArenaCount)
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("PhaseArenaIndex"), FText::GetEmpty());
		}
		++Next.ArenasCleared;
		if (InOutPhase.ArenaIndex + 1 < Tuning.ArenaCount)
		{
			Next.ArenaIndex = InOutPhase.ArenaIndex + 1;
			GolemPhaseEnter(Next, EGolemGamePhase::Arena, Tuning, Now);
		}
		else
		{
			Next.ArenaIndex = INDEX_NONE;
			GolemPhaseEnter(Next, EGolemGamePhase::RestPoint, Tuning, Now);
		}
		break;
	case EGolemGamePhase::RestPoint:
		GolemPhaseEnter(Next, EGolemGamePhase::Guardian, Tuning, Now);
		break;
	case EGolemGamePhase::Guardian:
		Next.Outcome = EGolemNightOutcome::Won;
		GolemPhaseEnter(Next, EGolemGamePhase::Wake, Tuning, Now);
		break;
	case EGolemGamePhase::Wake:
		// Waking from the opening dream is the morning of the first day, not the day after it.
		Next.DayNumber += InOutPhase.bIntro ? 0 : 1;
		Next.bIntro = false;
		Next.ArenaIndex = INDEX_NONE;
		Next.ArenasCleared = 0;
		Next.Outcome = EGolemNightOutcome::Pending;
		Next.NightSeed = 0;
		GolemPhaseEnter(Next, EGolemGamePhase::Morning, Tuning, Now);
		break;
	default:
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("PhaseUnknown"), FText::GetEmpty());
	}
	InOutPhase = Next;
	return FGolemResult::Success();
}

FGolemResult GolemPhaseFlow::TryLose(FGolemPhaseSnapshot& InOutPhase, const FGolemPhaseTuning& Tuning, const double Now)
{
	if (!CanLose(InOutPhase.Phase))
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("PhaseCannotLose"), FText::GetEmpty());
	}
	InOutPhase.ArenaIndex = INDEX_NONE;
	InOutPhase.Outcome = EGolemNightOutcome::Lost;
	GolemPhaseEnter(InOutPhase, EGolemGamePhase::Wake, Tuning, Now);
	return FGolemResult::Success();
}

FGolemPhaseSnapshot GolemPhaseFlow::ResumeInterruptedNight(const int32 DayNumber, const int32 ArenasCleared,
	const FGolemPhaseTuning& Tuning, const double Now)
{
	FGolemPhaseSnapshot Phase;
	Phase.DayNumber = FMath::Max(DayNumber, 1);
	Phase.ArenasCleared = FMath::Clamp(ArenasCleared, 0, Tuning.ArenaCount);
	Phase.Outcome = EGolemNightOutcome::Lost;
	GolemPhaseEnter(Phase, EGolemGamePhase::Wake, Tuning, Now);
	return Phase;
}
