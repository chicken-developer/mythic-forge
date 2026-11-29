#include "Xenon/GolemXenonBrainComponent.h"

#include "AbilitySystemGlobals.h"
#include "Attributes/GolemAttributeSet.h"
#include "Components/GolemAbilitySystemComponent.h"
#include "Components/GolemCombatComponent.h"
#include "Components/GolemLifeComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Status/GolemStatusComponent.h"
#include "Tags/GolemGameplayTags.h"
#include "UObject/UObjectIterator.h"
#include "Voids/GolemVoidHostComponent.h"

namespace
{
	/** A Xenon starts an attack only when it faces its target this closely. */
	constexpr float GolemXenonAttackFacingDegrees = 25.0f;
}

UGolemXenonBrainComponent::UGolemXenonBrainComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
}

void UGolemXenonBrainComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UGolemXenonBrainComponent, Action);
	DOREPLIFETIME(UGolemXenonBrainComponent, ActionEnd);
	DOREPLIFETIME(UGolemXenonBrainComponent, ZoneRange);
	DOREPLIFETIME(UGolemXenonBrainComponent, ZoneHalfAngle);
	DOREPLIFETIME(UGolemXenonBrainComponent, ZoneYaw);
}

FGolemResult UGolemXenonBrainComponent::InitializeBrain(UGolemAbilitySystemComponent* InAbilitySystem,
	UGolemVoidHostComponent* InHost, const FGolemXenonBehavior& InBehavior)
{
	if (GetOwner() == nullptr || !GetOwner()->HasAuthority())
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("InitializeXenonBrain"), FText::GetEmpty());
	}
	if (bInitialized || InAbilitySystem == nullptr || InAbilitySystem->GetOwner() != GetOwner()
		|| InHost == nullptr || InHost->GetOwner() != GetOwner())
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("XenonBrainComposition"), FText::GetEmpty());
	}
	const FGolemResult Result = InBehavior.Validate();
	if (!Result.IsSuccess())
	{
		return Result;
	}
	AbilitySystem = InAbilitySystem;
	Host = InHost;
	Behavior = InBehavior;
	bInitialized = true;
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = Behavior.MoveSpeed;
		// A Xenon has no controller; its brain feeds movement input directly.
		Character->GetCharacterMovement()->bRunPhysicsWithNoController = true;
		if (Character->GetCharacterMovement()->MovementMode == MOVE_None)
		{
			Character->GetCharacterMovement()->SetDefaultMovementMode();
		}
		Character->GetCharacterMovement()->bOrientRotationToMovement = false;
		Character->bUseControllerRotationYaw = false;
	}
	return FGolemResult::Success();
}

FGolemResult UGolemXenonBrainComponent::SetPhaseTwoMove(const FGolemXenonMove& InMove, const int32 InEvery)
{
	if (!bInitialized || GetOwner() == nullptr || !GetOwner()->HasAuthority() || InEvery < 1)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("XenonPhaseTwoMove"), FText::GetEmpty());
	}
	const FGolemResult Result = InMove.Validate();
	if (Result.IsSuccess())
	{
		PhaseTwoMove = InMove;
		PhaseTwoEvery = InEvery;
	}
	return Result;
}

void UGolemXenonBrainComponent::SetBrainEnabled(const bool bEnabled)
{
	bBrainEnabled = bEnabled;
	if (!bEnabled && GetOwner() != nullptr && GetOwner()->HasAuthority()
		&& Action != EGolemXenonAction::Restored && Action != EGolemXenonAction::Staggered)
	{
		SetAction(EGolemXenonAction::Idle, 0.0);
	}
}

void UGolemXenonBrainComponent::TickComponent(const float DeltaTime, const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const UWorld* World = GetWorld();
	if (World != nullptr && GetOwner() != nullptr && GetOwner()->HasAuthority())
	{
		Step(DeltaTime, World->GetTimeSeconds());
	}
}

void UGolemXenonBrainComponent::SetAction(const EGolemXenonAction NewAction, const double NewEnd)
{
	if (Action == NewAction && ActionEnd == NewEnd)
	{
		return;
	}
	Action = NewAction;
	ActionEnd = NewEnd;
	if (AActor* Owner = GetOwner())
	{
		Owner->ForceNetUpdate();
	}
	OnActionChanged.Broadcast();
}

void UGolemXenonBrainComponent::OnRep_Action()
{
	OnActionChanged.Broadcast();
}

float UGolemXenonBrainComponent::GetSpeedFactor() const
{
	return 1.0f + Behavior.SpeedGainPerFill * (Host.IsValid() ? Host->GetFilledCount() : 0);
}

bool UGolemXenonBrainComponent::IsPhaseTwo() const
{
	return PhaseTwoEvery > 0 && Host.IsValid() && Host->IsWhiteCoreRevealed();
}

AActor* UGolemXenonBrainComponent::FindTarget() const
{
	const UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	AActor* Best = nullptr;
	bool bBestTaunts = false;
	double BestDistance = FMath::Square(static_cast<double>(Behavior.AggroRange));
	if (World == nullptr || Owner == nullptr)
	{
		return nullptr;
	}
	// Every living party Golem has an ability system with a life component; the nearest one is the target.
	for (TObjectIterator<UGolemAbilitySystemComponent> It; It; ++It)
	{
		const UGolemAbilitySystemComponent* Candidate = *It;
		AActor* Actor = IsValid(Candidate) ? Candidate->GetOwner() : nullptr;
		if (!IsValid(Actor) || Actor->GetWorld() != World || !UGolemCombatComponent::AreHostile(Owner, Actor)
			|| UGolemStatusComponent::ActorHas(Actor, EGolemStatus::Untargetable))
		{
			continue;
		}
		const double Distance = FVector::DistSquared2D(Owner->GetActorLocation(), Actor->GetActorLocation());
		if (Distance > FMath::Square(static_cast<double>(Behavior.AggroRange)))
		{
			continue;
		}
		// A taunting Golem is chosen before any other; among equals the nearest wins, then the lower
		// path name so host runs repeat.
		const bool bTaunts = UGolemStatusComponent::ActorHas(Actor, EGolemStatus::Taunting);
		const bool bBetter = Best == nullptr || (bTaunts && !bBestTaunts)
			|| (bTaunts == bBestTaunts && (Distance < BestDistance
				|| (Distance == BestDistance && Actor->GetPathName() < Best->GetPathName())));
		if (bBetter)
		{
			BestDistance = Distance;
			Best = Actor;
			bBestTaunts = bTaunts;
		}
	}
	return Best;
}

bool UGolemXenonBrainComponent::IsInsideZone(const FVector& Location) const
{
	const AActor* Owner = GetOwner();
	if (Owner == nullptr || ZoneRange <= 0.0f)
	{
		return false;
	}
	const FVector Offset = Location - Owner->GetActorLocation();
	if (Offset.SizeSquared2D() > FMath::Square(ZoneRange))
	{
		return false;
	}
	const FVector Forward = FRotator(0.0, ZoneYaw, 0.0).Vector();
	const FVector Direction = Offset.GetSafeNormal2D();
	// A Golem standing inside the body's own footprint is always in front enough to be hit.
	return Direction.IsNearlyZero()
		|| FVector::DotProduct(Forward, Direction) >= FMath::Cos(FMath::DegreesToRadians(ZoneHalfAngle));
}

bool UGolemXenonBrainComponent::IsThreatening(const FVector& Location) const
{
	return Action == EGolemXenonAction::Telegraph && IsInsideZone(Location);
}

AActor* UGolemXenonBrainComponent::FindThreat(const UWorld* World, const FVector& Location)
{
	if (World == nullptr)
	{
		return nullptr;
	}
	for (TObjectIterator<UGolemXenonBrainComponent> It; It; ++It)
	{
		const UGolemXenonBrainComponent* Brain = *It;
		if (IsValid(Brain) && Brain->GetWorld() == World && IsValid(Brain->GetOwner()) && Brain->IsThreatening(Location))
		{
			return Brain->GetOwner();
		}
	}
	return nullptr;
}

void UGolemXenonBrainComponent::Strike()
{
	AActor* Owner = GetOwner();
	const UWorld* World = GetWorld();
	if (Owner == nullptr || World == nullptr || !AbilitySystem.IsValid() || !bMoveActive)
	{
		return;
	}
	const FGolemXenonMove Move = CurrentMove;
	const float Damage = AbilitySystem->GetGolemAttributes() != nullptr
		? AbilitySystem->GetGolemAttributes()->GetPower() * Move.DamageScale : 0.0f;
	++StrikeCount;
	TArray<AActor*> Victims;
	for (TObjectIterator<UGolemAbilitySystemComponent> It; It; ++It)
	{
		AActor* Actor = IsValid(*It) ? It->GetOwner() : nullptr;
		if (IsValid(Actor) && Actor->GetWorld() == World && UGolemCombatComponent::AreHostile(Owner, Actor)
			&& IsInsideZone(Actor->GetActorLocation()))
		{
			Victims.Add(Actor);
		}
	}
	for (AActor* Victim : Victims)
	{
		if (!IsValid(Victim))
		{
			continue;
		}
		// A dodge inside its 0.35 s window, or a Warrior's block from the front, answers this hit.
		if (Damage > 0.0f)
		{
			UGolemAbilitySystemComponent::ApplyCombatDamage(Owner, Victim, Damage, true);
		}
		ACharacter* Character = Cast<ACharacter>(Victim);
		if (Move.Knockback > 0.0f && IsValid(Character))
		{
			FVector Away = (Character->GetActorLocation() - Owner->GetActorLocation()).GetSafeNormal2D();
			if (Away.IsNearlyZero())
			{
				Away = FRotator(0.0, ZoneYaw, 0.0).Vector();
			}
			Character->LaunchCharacter(Away * Move.Knockback + FVector(0.0, 0.0, Move.Knockback * 0.25f), true, true);
		}
	}
}

const FGolemXenonMove* UGolemXenonBrainComponent::ChooseMove(const float Distance, int32& OutIndex) const
{
	OutIndex = INDEX_NONE;
	// With its white core out a guardian uses its wide attack on every PhaseTwoEvery-th turn.
	if (IsPhaseTwo() && (PhaseTwoAttacks % PhaseTwoEvery) == PhaseTwoEvery - 1 && Distance <= PhaseTwoMove.StartRange)
	{
		OutIndex = -1;
		return &PhaseTwoMove;
	}
	const int32 Count = Behavior.Moves.Num();
	const int32 Start = Behavior.bCycleMoves && LastMoveIndex != INDEX_NONE ? LastMoveIndex + 1 : 0;
	for (int32 Offset = 0; Offset < Count; ++Offset)
	{
		const int32 Index = (Start + Offset) % Count;
		if (Distance <= Behavior.Moves[Index].StartRange)
		{
			OutIndex = Index;
			return &Behavior.Moves[Index];
		}
	}
	return nullptr;
}

void UGolemXenonBrainComponent::Step(const float DeltaSeconds, const double Now)
{
	AActor* Owner = GetOwner();
	if (!bInitialized || Owner == nullptr || !Owner->HasAuthority() || !Host.IsValid())
	{
		return;
	}
	ACharacter* Character = Cast<ACharacter>(Owner);
	if (Host->IsRestored())
	{
		Target.Reset();
		bMoveActive = false;
		SetAction(EGolemXenonAction::Restored, 0.0);
		return;
	}
	if (Host->IsStaggered())
	{
		// A fill interrupts whatever the Xenon was doing, including an attack it had already shown.
		Target.Reset();
		bMoveActive = false;
		SetAction(EGolemXenonAction::Staggered, Host->GetStaggerEndServerTime());
		return;
	}
	if (!bBrainEnabled)
	{
		bMoveActive = false;
		SetAction(EGolemXenonAction::Idle, 0.0);
		return;
	}
	// A mist slows every attack: its warning and its recovery both take longer.
	const float ActionTimeScale = FMath::Max(UGolemStatusComponent::ActorScale(Owner, EGolemStatus::ActionTime), 0.1f);
	const float SpeedFactor = GetSpeedFactor();
	if (Action == EGolemXenonAction::Telegraph)
	{
		if (Now >= ActionEnd)
		{
			Strike();
			const float Recover = bMoveActive ? CurrentMove.RecoverSeconds * ActionTimeScale / SpeedFactor : 0.0f;
			bMoveActive = false;
			// A guardian's voids open for a short time after each of its attacks.
			Host->NotifyMoveFinished(Now);
			SetAction(EGolemXenonAction::Recover, Now + Recover);
		}
		return;
	}
	if (Action == EGolemXenonAction::Recover && Now < ActionEnd)
	{
		return;
	}
	Target = FindTarget();
	if (!Target.IsValid())
	{
		SetAction(EGolemXenonAction::Idle, 0.0);
		return;
	}
	SetAction(EGolemXenonAction::Chase, 0.0);
	const float MoveSpeedScale = FMath::Max(UGolemStatusComponent::ActorScale(Owner, EGolemStatus::MoveSpeed), 0.0f);
	if (IsValid(Character))
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = Behavior.MoveSpeed * SpeedFactor * MoveSpeedScale;
	}
	const FVector ToTarget = Target->GetActorLocation() - Owner->GetActorLocation();
	const float Distance = static_cast<float>(ToTarget.Size2D());
	const float WantedYaw = ToTarget.GetSafeNormal2D().IsNearlyZero() ? Owner->GetActorRotation().Yaw
		: static_cast<float>(ToTarget.Rotation().Yaw);
	const float CurrentYaw = static_cast<float>(Owner->GetActorRotation().Yaw);
	const float NewYaw = FMath::FixedTurn(CurrentYaw, WantedYaw,
		Behavior.TurnRateDegrees * SpeedFactor * FMath::Max(DeltaSeconds, 0.0f));
	Owner->SetActorRotation(FRotator(0.0, NewYaw, 0.0));
	const float FacingError = FMath::Abs(FMath::FindDeltaAngleDegrees(NewYaw, WantedYaw));
	int32 MoveIndex = INDEX_NONE;
	const FGolemXenonMove* Move = FacingError <= GolemXenonAttackFacingDegrees ? ChooseMove(Distance, MoveIndex) : nullptr;
	if (Move != nullptr)
	{
		// The zone is fixed now: a Golem that steps out of it during the warning is not hit.
		CurrentMove = *Move;
		bMoveActive = true;
		if (MoveIndex >= 0)
		{
			LastMoveIndex = MoveIndex;
		}
		if (IsPhaseTwo())
		{
			++PhaseTwoAttacks;
		}
		ZoneRange = Move->Range;
		ZoneHalfAngle = Move->HalfAngleDegrees;
		ZoneYaw = NewYaw;
		// The warning itself never gets shorter with speed: a faster guardian must stay readable.
		SetAction(EGolemXenonAction::Telegraph, Now + Move->TelegraphSeconds * ActionTimeScale);
		return;
	}
	const float StopDistance = Behavior.Moves.IsEmpty() ? 200.0f : Behavior.Moves[0].StartRange * 0.8f;
	if (IsValid(Character) && Distance > StopDistance)
	{
		Character->AddMovementInput(FRotator(0.0, NewYaw, 0.0).Vector(), 1.0f);
	}
}
