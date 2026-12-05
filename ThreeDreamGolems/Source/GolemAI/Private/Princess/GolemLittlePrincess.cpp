#include "Princess/GolemLittlePrincess.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectIterator.h"
#include "Voids/GolemColorVoidComponent.h"

#define LOCTEXT_NAMESPACE "GolemLittlePrincess"

bool GolemPrincessRules::ShouldBlend(const bool bPrimed, const uint8 RequiredMask, const uint8 MissingMask, const double TimerEnd,
	const double Now, const FGolemAssistTuning& Tuning, EGolemElement& OutElement)
{
	// The white core is the team's own work: she never touches a three-element void.
	if (!bPrimed || RequiredMask == GolemElements::AllMask || GolemElements::Count(MissingMask) != 1)
	{
		return false;
	}
	const double Remaining = TimerEnd - Now;
	if (Remaining <= 0.0 || Remaining >= Tuning.PrincessBlendBelowSeconds)
	{
		return false;
	}
	OutElement = (MissingMask & GolemElements::Mask(EGolemElement::Earth)) != 0 ? EGolemElement::Earth
		: (MissingMask & GolemElements::Mask(EGolemElement::Sky)) != 0 ? EGolemElement::Sky : EGolemElement::Sea;
	return true;
}

int32 GolemPrincessRules::ChooseDayPointer(const TConstArrayView<FGolemDayPointerCandidate> Candidates, const int32 HoursLeft)
{
	if (HoursLeft <= 0)
	{
		return INDEX_NONE;
	}
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Candidates.Num(); ++Index)
	{
		const FGolemDayPointerCandidate& Candidate = Candidates[Index];
		if (!Candidate.bUseful)
		{
			continue;
		}
		if (Best == INDEX_NONE || (Candidate.bClue && !Candidates[Best].bClue)
			|| (Candidate.bClue == Candidates[Best].bClue && Candidate.DistanceSquared < Candidates[Best].DistanceSquared))
		{
			Best = Index;
		}
	}
	return Best;
}

bool FGolemPrincessReminder::OnWrongColor(const uint32 VoidKey, const double Now, const FGolemAssistTuning& Tuning)
{
	int32& Count = WrongInARow.FindOrAdd(VoidKey);
	++Count;
	if (Count < Tuning.PrincessReminderWrongHits || Now - LastReminderTime < Tuning.PrincessReminderCooldownSeconds)
	{
		return false;
	}
	Count = 0;
	LastReminderTime = Now;
	return true;
}

void FGolemPrincessReminder::OnRightColor(const uint32 VoidKey)
{
	WrongInARow.Remove(VoidKey);
}

void FGolemPrincessReminder::Reset()
{
	WrongInARow.Reset();
	LastReminderTime = -1.0e9;
}

int32 GolemBookAssist::ChooseBook(const TConstArrayView<EGolemBookEffect> BagEffects, const float SelfHealthFraction,
	const bool bAllyDownedInReach, const float LowestAllyHealthFraction, const FGolemAssistTuning& Tuning)
{
	// A fallen team-mate comes first, then the Golem's own health, then a hurt team-mate. Every other
	// book waits for the player.
	if (bAllyDownedInReach)
	{
		const int32 Slot = BagEffects.IndexOfByKey(EGolemBookEffect::ReviveAlly);
		if (Slot != INDEX_NONE)
		{
			return Slot;
		}
	}
	if (SelfHealthFraction < Tuning.CompanionHealBelowFraction)
	{
		const int32 Slot = BagEffects.IndexOfByKey(EGolemBookEffect::HealSelf);
		if (Slot != INDEX_NONE)
		{
			return Slot;
		}
	}
	if (LowestAllyHealthFraction < Tuning.CompanionHealBelowFraction)
	{
		return BagEffects.IndexOfByKey(EGolemBookEffect::HealAlly);
	}
	return INDEX_NONE;
}

AGolemLittlePrincess::AGolemLittlePrincess()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Light = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Light"));
	Light->SetStaticMesh(SphereMesh.Object);
	Light->SetMaterial(0, ShapeMaterial.Object);
	// Nothing collides with her and nothing traces against her: she cannot block a path or a shot.
	Light->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Light->SetCanEverAffectNavigation(false);
	Light->SetRelativeScale3D(FVector(0.3f));
	SetRootComponent(Light);
	SetCanBeDamaged(false);
}

void AGolemLittlePrincess::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGolemLittlePrincess, Line);
	DOREPLIFETIME(AGolemLittlePrincess, LineServerTime);
	DOREPLIFETIME(AGolemLittlePrincess, PointTarget);
}

void AGolemLittlePrincess::BeginPlay()
{
	Super::BeginPlay();
	LightMaterial = Light->CreateDynamicMaterialInstance(0);
	if (LightMaterial != nullptr)
	{
		LightMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.95f, 0.7f));
	}
}

void AGolemLittlePrincess::ConfigurePrincess(const FGolemAssistTuning& InTuning)
{
	if (HasAuthority() && InTuning.Validate().IsSuccess())
	{
		Tuning = InTuning;
	}
}

void AGolemLittlePrincess::SetFollowTarget(AActor* InTarget)
{
	if (HasAuthority())
	{
		FollowTarget = InTarget;
	}
}

void AGolemLittlePrincess::BeginEncounter()
{
	if (HasAuthority())
	{
		BlendsThisEncounter = 0;
		Reminder.Reset();
		LastVoidStates.Reset();
		bEncounterActive = true;
	}
}

void AGolemLittlePrincess::SetEncounterActive(const bool bActive)
{
	if (HasAuthority())
	{
		bEncounterActive = bActive;
	}
}

void AGolemLittlePrincess::Say(const FGolemLine& InLine)
{
	if (!HasAuthority() || GetWorld() == nullptr)
	{
		return;
	}
	Line = InLine;
	LineServerTime = GetWorld()->GetTimeSeconds();
	ForceNetUpdate();
}

void AGolemLittlePrincess::OnRep_Line()
{
}

void AGolemLittlePrincess::VisitActor(AActor* InActor, const float Seconds)
{
	if (HasAuthority() && GetWorld() != nullptr && IsValid(InActor))
	{
		VisitTarget = InActor;
		VisitEndTime = GetWorld()->GetTimeSeconds() + FMath::Max(Seconds, 0.0f);
	}
}

void AGolemLittlePrincess::PointAt(AActor* InActor, const float Seconds)
{
	if (HasAuthority() && IsValid(InActor))
	{
		VisitActor(InActor, Seconds);
		PointTarget = InActor;
		ForceNetUpdate();
	}
}

void AGolemLittlePrincess::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UWorld* World = GetWorld();
	if (World == nullptr || !HasAuthority())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (PointTarget != nullptr && (Now >= VisitEndTime || VisitTarget.Get() != PointTarget))
	{
		PointTarget = nullptr;
		ForceNetUpdate();
	}
	AActor* Beside = VisitTarget.IsValid() && Now < VisitEndTime ? VisitTarget.Get() : FollowTarget.Get();
	if (IsValid(Beside))
	{
		const FVector Wanted = Beside->GetActorLocation() + Beside->GetActorRotation().RotateVector(FollowOffset);
		SetActorLocation(FMath::VInterpTo(GetActorLocation(), Wanted, DeltaSeconds, FollowSharpness));
	}
	StepAssist(Now);
}

void AGolemLittlePrincess::StepAssist(const double Now)
{
	const UWorld* World = GetWorld();
	if (World == nullptr || !HasAuthority() || !bEncounterActive)
	{
		return;
	}
	TArray<UGolemColorVoidComponent*> Voids;
	for (TObjectIterator<UGolemColorVoidComponent> It; It; ++It)
	{
		UGolemColorVoidComponent* Void = *It;
		if (IsValid(Void) && Void->GetWorld() == World && Void->IsRegistered() && IsValid(Void->GetOwner()))
		{
			Voids.Add(Void);
		}
	}
	// Object iteration order changes between runs; her one blend must not depend on it.
	Voids.Sort([](const UGolemColorVoidComponent& Left, const UGolemColorVoidComponent& Right)
	{
		return Left.GetPathName() < Right.GetPathName();
	});
	for (UGolemColorVoidComponent* Void : Voids)
	{
		const uint32 Key = Void->GetUniqueID();
		const EGolemVoidState State = Void->GetVoidState();
		const uint8 Previous = LastVoidStates.FindRef(Key);
		const uint8 Current = static_cast<uint8>(State) + 1;
		if (Previous != Current)
		{
			LastVoidStates.Add(Key, Current);
			if (State == EGolemVoidState::Dulled)
			{
				if (Reminder.OnWrongColor(Key, Now, Tuning))
				{
					++ReminderCount;
					Say(FGolemLine(TEXT("Princess.WrongColour")));
				}
			}
			else if (State == EGolemVoidState::Primed || State == EGolemVoidState::Filled)
			{
				Reminder.OnRightColor(Key);
			}
		}
		EGolemElement Missing = EGolemElement::Earth;
		if (BlendsThisEncounter < Tuning.PrincessBlendsPerEncounter
			&& GolemPrincessRules::ShouldBlend(State == EGolemVoidState::Primed, Void->GetRequiredMask(), Void->GetMissingMask(),
				Void->GetTimerEndServerTime(), Now, Tuning, Missing))
		{
			// The fill counts as the Xenon's own loss: she has no ability system to credit it to.
			if (Void->ApplyElementAt(Missing, 0.0f, nullptr, Now) == EGolemVoidHit::Filled)
			{
				++BlendsThisEncounter;
				LastVoidStates.Add(Key, static_cast<uint8>(Void->GetVoidState()) + 1);
				Say(FGolemLine(TEXT("Princess.Blended")));
			}
		}
	}
}

#undef LOCTEXT_NAMESPACE
