#include "Voids/GolemVoidHostComponent.h"

#include "Attributes/GolemAttributeSet.h"
#include "Components/GolemAbilitySystemComponent.h"
#include "Components/GolemLifeComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Tags/GolemGameplayTags.h"
#include "Voids/GolemColorVoidComponent.h"

FGolemResult FGolemVoidHostTuning::Validate() const
{
	if (VoidsToFill < 1 || VoidsToFill > 32 || MaxOpenVoids < 1 || MaxOpenVoids > VoidsToFill ||
		!FMath::IsFinite(StaggerSeconds) || StaggerSeconds < 0.0f || StaggerSeconds > 600.0f ||
		!FMath::IsFinite(GrayBodyDamageFraction) || GrayBodyDamageFraction < 0.0f || GrayBodyDamageFraction > 1.0f ||
		!FMath::IsFinite(ExposeSecondsAfterMove) || ExposeSecondsAfterMove < 0.0f || ExposeSecondsAfterMove > 600.0f)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("VoidHostTuning"), FText::GetEmpty());
	}
	return Void.Validate();
}

UGolemVoidHostComponent::UGolemVoidHostComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
}

void UGolemVoidHostComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UGolemVoidHostComponent, FilledCount);
	DOREPLIFETIME(UGolemVoidHostComponent, bRestored);
	DOREPLIFETIME(UGolemVoidHostComponent, StaggerEndServerTime);
	DOREPLIFETIME(UGolemVoidHostComponent, ExposureEndServerTime);
	DOREPLIFETIME(UGolemVoidHostComponent, bHiddenVoidsMarked);
}

void UGolemVoidHostComponent::TickComponent(const float DeltaTime, const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bInitialized && GetOwner() != nullptr && GetOwner()->HasAuthority())
	{
		AdvanceTo(HostNow());
	}
}

void UGolemVoidHostComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AbilitySystem.IsValid() && AbilitySystem->GetLifeComponent() != nullptr)
	{
		AbilitySystem->GetLifeComponent()->OnLifeStateChanged.Remove(LifeHandle);
	}
	LifeHandle.Reset();
	for (UGolemColorVoidComponent* Slot : Slots)
	{
		if (IsValid(Slot))
		{
			Slot->OnVoidFilled.RemoveAll(this);
		}
	}
	if (IsValid(CoreSlot))
	{
		CoreSlot->OnVoidFilled.RemoveAll(this);
	}
	OnHostChanged.Clear();
	OnRestored.Clear();
	Super::EndPlay(EndPlayReason);
}

double UGolemVoidHostComponent::HostNow() const
{
	const UWorld* World = GetWorld();
	return World != nullptr ? World->GetTimeSeconds() : 0.0;
}

FGolemResult UGolemVoidHostComponent::InitializeHost(UGolemAbilitySystemComponent* InAbilitySystem,
	const FGolemVoidHostTuning& InTuning, const TArray<UGolemColorVoidComponent*>& InSlots,
	const TArray<uint8>& InColorPlan, UGolemColorVoidComponent* InCoreSlot)
{
	if (GetOwner() == nullptr || !GetOwner()->HasAuthority())
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("InitializeVoidHost"), FText::GetEmpty());
	}
	if (bInitialized)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("VoidHostAlreadyInitialized"), FText::GetEmpty());
	}
	const FGolemResult TuningResult = InTuning.Validate();
	if (!TuningResult.IsSuccess())
	{
		return TuningResult;
	}
	if (InAbilitySystem == nullptr || InAbilitySystem->GetOwner() != GetOwner() || InAbilitySystem->GetLifeComponent() == nullptr ||
		InAbilitySystem->GetGolemAttributes() == nullptr)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("VoidHostAbilitySystem"), FText::GetEmpty());
	}
	// A slot is reused only after its void is filled, so every simultaneously open void needs its own slot.
	if (InSlots.Num() < InTuning.MaxOpenVoids || InColorPlan.Num() != InTuning.VoidsToFill ||
		(InTuning.bHasWhiteCore && InCoreSlot == nullptr))
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("VoidHostSlots"), FText::GetEmpty());
	}
	for (const UGolemColorVoidComponent* Slot : InSlots)
	{
		if (!IsValid(Slot) || Slot->GetOwner() != GetOwner() || Slot == InCoreSlot)
		{
			return FGolemResult::Failure(EGolemError::InvalidData, TEXT("VoidHostSlotOwner"), FText::GetEmpty());
		}
	}
	for (const uint8 PlanMask : InColorPlan)
	{
		if (!GolemElements::IsValidMask(PlanMask))
		{
			return FGolemResult::Failure(EGolemError::InvalidData, TEXT("VoidHostColorPlan"), FText::GetEmpty());
		}
	}
	Tuning = InTuning;
	AbilitySystem = InAbilitySystem;
	ColorPlan = InColorPlan;
	Slots.Reset();
	for (UGolemColorVoidComponent* Slot : InSlots)
	{
		Slots.Add(Slot);
		Slot->OnVoidFilled.AddUObject(this, &UGolemVoidHostComponent::HandleVoidFilled);
	}
	CoreSlot = InTuning.bHasWhiteCore ? InCoreSlot : nullptr;
	if (CoreSlot != nullptr)
	{
		const FGolemResult CoreResult = CoreSlot->ConfigureVoid(GolemElements::AllMask, Tuning.Void, true);
		if (!CoreResult.IsSuccess())
		{
			return CoreResult;
		}
		CoreSlot->OnVoidFilled.AddUObject(this, &UGolemVoidHostComponent::HandleVoidFilled);
	}
	LifeHandle = InAbilitySystem->GetLifeComponent()->OnLifeStateChanged.AddUObject(this,
		&UGolemVoidHostComponent::HandleLifeChanged);
	NextPlanIndex = 0;
	LastFilledSlot = INDEX_NONE;
	FilledCount = 0;
	bRestored = false;
	StaggerEndServerTime = 0.0;
	ExposureEndServerTime = 0.0;
	RevealAllEndServerTime = 0.0;
	SlotSequence.Init(0, Slots.Num());
	NextSequence = 1;
	LastTime = HostNow();
	bInitialized = true;
	RevealUpToCapacity();
	OnHostChanged.Broadcast();
	return FGolemResult::Success();
}

bool UGolemVoidHostComponent::IsWhiteCoreRevealed() const
{
	return CoreSlot != nullptr && CoreSlot->GetVoidState() != EGolemVoidState::Hidden;
}

TArray<UGolemColorVoidComponent*> UGolemVoidHostComponent::GetOpenVoids() const
{
	TArray<UGolemColorVoidComponent*> Result;
	for (UGolemColorVoidComponent* Slot : Slots)
	{
		if (IsValid(Slot) && Slot->AcceptsHits())
		{
			Result.Add(Slot);
		}
	}
	if (IsValid(CoreSlot) && CoreSlot->AcceptsHits())
	{
		Result.Add(CoreSlot);
	}
	return Result;
}

int32 UGolemVoidHostComponent::CountActiveSlots() const
{
	int32 Active = 0;
	for (const int32 Sequence : SlotSequence)
	{
		Active += Sequence > 0 ? 1 : 0;
	}
	return Active;
}

bool UGolemVoidHostComponent::IsExposedAt(const double Now) const
{
	return !Tuning.bSealed && (Tuning.ExposeSecondsAfterMove <= 0.0f || Now < ExposureEndServerTime || Now < RevealAllEndServerTime);
}

int32 UGolemVoidHostComponent::VisibleCapacity(const double Now) const
{
	return Now < RevealAllEndServerTime ? Slots.Num() : Tuning.MaxOpenVoids;
}

void UGolemVoidHostComponent::RevealUpToCapacity()
{
	if (bRestored || IsStaggered())
	{
		return;
	}
	const double Now = FMath::Max(LastTime, HostNow());
	while (NextPlanIndex < ColorPlan.Num() && CountActiveSlots() < VisibleCapacity(Now))
	{
		// Start after the slot that was just filled so the next void appears somewhere else when it can.
		int32 Chosen = INDEX_NONE;
		const int32 Start = LastFilledSlot == INDEX_NONE ? 0 : LastFilledSlot + 1;
		for (int32 Offset = 0; Offset < Slots.Num(); ++Offset)
		{
			const int32 Index = (Start + Offset) % Slots.Num();
			if (SlotSequence[Index] == 0 && (Index != LastFilledSlot || Slots.Num() == 1))
			{
				Chosen = Index;
				break;
			}
		}
		if (Chosen == INDEX_NONE && LastFilledSlot != INDEX_NONE && SlotSequence[LastFilledSlot] == 0)
		{
			Chosen = LastFilledSlot;
		}
		// A void starts hidden while the Xenon is not exposed; RefreshVisibility shows it when its time comes.
		if (Chosen == INDEX_NONE
			|| !Slots[Chosen]->ConfigureVoid(ColorPlan[NextPlanIndex], Tuning.Void, !IsExposedAt(Now)).IsSuccess())
		{
			break;
		}
		SlotSequence[Chosen] = NextSequence++;
		++NextPlanIndex;
	}
	if (CoreSlot != nullptr && FilledCount >= Tuning.VoidsToFill && CoreSlot->GetVoidState() == EGolemVoidState::Hidden)
	{
		CoreSlot->SetRevealed(true);
	}
}

void UGolemVoidHostComponent::RefreshVisibility(const double Now)
{
	if (bRestored)
	{
		return;
	}
	TArray<int32> Assigned;
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (SlotSequence[Index] > 0)
		{
			Assigned.Add(Index);
		}
	}
	Assigned.Sort([this](const int32 Left, const int32 Right)
	{
		return SlotSequence[Left] < SlotSequence[Right];
	});
	const bool bExposed = IsExposedAt(Now);
	const int32 Capacity = VisibleCapacity(Now);
	for (int32 Rank = 0; Rank < Assigned.Num(); ++Rank)
	{
		UGolemColorVoidComponent* Slot = Slots[Assigned[Rank]];
		const EGolemVoidState State = Slot->GetVoidState();
		const bool bShow = bExposed && Rank < Capacity;
		if (bShow && State == EGolemVoidState::Hidden)
		{
			Slot->SetRevealed(true);
		}
		else if (!bShow && (State == EGolemVoidState::Open || State == EGolemVoidState::Dulled))
		{
			// A void that is being mixed stays until its window closes; an untouched one goes dark again.
			Slot->SetRevealed(false);
		}
	}
}

void UGolemVoidHostComponent::NotifyMoveFinished(const double Now)
{
	if (!bInitialized || bRestored || GetOwner() == nullptr || !GetOwner()->HasAuthority() || Tuning.ExposeSecondsAfterMove <= 0.0f)
	{
		return;
	}
	LastTime = FMath::Max(LastTime, Now);
	ExposureEndServerTime = Now + Tuning.ExposeSecondsAfterMove;
	RevealUpToCapacity();
	RefreshVisibility(Now);
	GetOwner()->ForceNetUpdate();
	OnHostChanged.Broadcast();
}

void UGolemVoidHostComponent::RevealAllFor(const float Seconds, const double Now)
{
	if (!bInitialized || bRestored || GetOwner() == nullptr || !GetOwner()->HasAuthority() || !FMath::IsFinite(Seconds)
		|| Seconds <= 0.0f)
	{
		return;
	}
	LastTime = FMath::Max(LastTime, Now);
	RevealAllEndServerTime = FMath::Max(RevealAllEndServerTime, Now + Seconds);
	RevealUpToCapacity();
	RefreshVisibility(Now);
	OnHostChanged.Broadcast();
}

void UGolemVoidHostComponent::StunFor(const float Seconds)
{
	if (!bInitialized || bRestored || GetOwner() == nullptr || !GetOwner()->HasAuthority() || !AbilitySystem.IsValid()
		|| !FMath::IsFinite(Seconds) || Seconds <= 0.0f)
	{
		return;
	}
	StaggerEndServerTime = FMath::Max(StaggerEndServerTime, FMath::Max(LastTime, HostNow()) + Seconds);
	AbilitySystem->SetLooseGameplayTagCount(GolemGameplayTags::State_Combat_Staggered, 1,
		EGameplayTagReplicationState::TagAndCountToAll);
	GetOwner()->ForceNetUpdate();
	OnHostChanged.Broadcast();
}

void UGolemVoidHostComponent::SetHiddenVoidsMarked(const bool bMarked)
{
	if (GetOwner() != nullptr && GetOwner()->HasAuthority() && bHiddenVoidsMarked != bMarked)
	{
		bHiddenVoidsMarked = bMarked;
		GetOwner()->ForceNetUpdate();
		OnHostChanged.Broadcast();
	}
}

void UGolemVoidHostComponent::AdvanceTo(const double Now)
{
	if (!bInitialized || GetOwner() == nullptr || !GetOwner()->HasAuthority())
	{
		return;
	}
	LastTime = FMath::Max(LastTime, Now);
	for (UGolemColorVoidComponent* Slot : Slots)
	{
		Slot->AdvanceTo(Now);
	}
	if (CoreSlot != nullptr)
	{
		CoreSlot->AdvanceTo(Now);
	}
	if (IsStaggered() && Now >= StaggerEndServerTime)
	{
		EndStagger();
	}
	RefreshVisibility(Now);
}

void UGolemVoidHostComponent::EndStagger()
{
	StaggerEndServerTime = 0.0;
	if (AbilitySystem.IsValid())
	{
		AbilitySystem->SetLooseGameplayTagCount(GolemGameplayTags::State_Combat_Staggered, 0,
			EGameplayTagReplicationState::TagAndCountToAll);
	}
	RevealUpToCapacity();
	OnHostChanged.Broadcast();
}

void UGolemVoidHostComponent::HandleVoidFilled(UGolemColorVoidComponent* Void, AActor* InstigatorActor)
{
	if (!bInitialized || bRestored || !AbilitySystem.IsValid() || AbilitySystem->GetGolemAttributes() == nullptr)
	{
		return;
	}
	const int32 SlotIndex = Slots.IndexOfByKey(Void);
	if (SlotIndex == INDEX_NONE && Void != CoreSlot)
	{
		return;
	}
	++FilledCount;
	if (SlotIndex != INDEX_NONE)
	{
		LastFilledSlot = SlotIndex;
		SlotSequence[SlotIndex] = 0;
	}
	const UGolemAttributeSet* Attributes = AbilitySystem->GetGolemAttributes();
	const bool bLastFill = FilledCount >= Tuning.TotalFills();
	// Each fill is worth an equal slice of maximum health; the last one always empties what is left.
	const float Slice = Attributes->GetMaxHealth() / static_cast<float>(Tuning.TotalFills());
	const float Damage = bLastFill ? FMath::Max(Slice, Attributes->GetHealth()) : FMath::Min(Slice, Attributes->GetHealth());
	AActor* Source = IsValid(InstigatorActor) ? InstigatorActor : GetOwner();
	if (Damage > 0.0f)
	{
		bRestoring = bLastFill;
		UGolemAbilitySystemComponent::ApplyDamage(Source, GetOwner(), Damage);
		bRestoring = false;
	}
	if (bRestored)
	{
		return;
	}
	if (bLastFill || Attributes->GetHealth() <= 0.0f)
	{
		Restore(InstigatorActor);
		return;
	}
	StaggerEndServerTime = FMath::Max(LastTime, HostNow()) + Tuning.StaggerSeconds;
	AbilitySystem->SetLooseGameplayTagCount(GolemGameplayTags::State_Combat_Staggered, 1,
		EGameplayTagReplicationState::TagAndCountToAll);
	if (Tuning.StaggerSeconds <= 0.0f)
	{
		EndStagger();
		return;
	}
	if (AActor* Owner = GetOwner())
	{
		Owner->ForceNetUpdate();
	}
	OnHostChanged.Broadcast();
}

void UGolemVoidHostComponent::HandleLifeChanged(const EGolemLifeState Previous, const EGolemLifeState Current)
{
	// Grey-body damage can also empty the health bar; the Xenon is restored either way.
	if (Current != EGolemLifeState::Alive && !bRestored && !bRestoring)
	{
		Restore(nullptr);
	}
}

void UGolemVoidHostComponent::Restore(AActor* InstigatorActor)
{
	if (bRestored)
	{
		return;
	}
	bRestored = true;
	StaggerEndServerTime = 0.0;
	for (UGolemColorVoidComponent* Slot : Slots)
	{
		Slot->SetRevealed(false);
	}
	if (CoreSlot != nullptr)
	{
		CoreSlot->SetRevealed(false);
	}
	if (AbilitySystem.IsValid())
	{
		AbilitySystem->SetLooseGameplayTagCount(GolemGameplayTags::State_Combat_Staggered, 0,
			EGameplayTagReplicationState::TagAndCountToAll);
		AbilitySystem->SetLooseGameplayTagCount(GolemGameplayTags::State_Xenon_Restored, 1,
			EGameplayTagReplicationState::TagAndCountToAll);
	}
	if (AActor* Owner = GetOwner())
	{
		Owner->ForceNetUpdate();
	}
	OnHostChanged.Broadcast();
	OnRestored.Broadcast(InstigatorActor);
}

void UGolemVoidHostComponent::ResolveIncomingDamage(AActor* Source, const float InDamage, const bool bCanDefend,
	float& OutHealthDamage)
{
	OutHealthDamage = !bInitialized ? InDamage : (bRestored || Tuning.bSealed ? 0.0f : InDamage * Tuning.GrayBodyDamageFraction);
}

void UGolemVoidHostComponent::OnRep_HostState()
{
	OnHostChanged.Broadcast();
}
