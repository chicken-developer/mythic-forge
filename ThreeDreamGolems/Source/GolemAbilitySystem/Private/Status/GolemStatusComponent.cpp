#include "Status/GolemStatusComponent.h"

#include "Attributes/GolemAttributeSet.h"
#include "Components/GolemAbilitySystemComponent.h"
#include "Components/GolemLifeComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UGolemStatusComponent::UGolemStatusComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
}

void UGolemStatusComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UGolemStatusComponent, Statuses);
}

void UGolemStatusComponent::TickComponent(const float DeltaTime, const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const UWorld* World = GetWorld();
	if (World != nullptr && GetOwner() != nullptr && GetOwner()->HasAuthority() && !Statuses.IsEmpty())
	{
		AdvanceTo(World->GetTimeSeconds(), DeltaTime);
	}
}

void UGolemStatusComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OnStatusChanged.Clear();
	Super::EndPlay(EndPlayReason);
}

void UGolemStatusComponent::ApplyStatus(const EGolemStatus Kind, const float Magnitude, const float Seconds, const FName Source)
{
	const UWorld* World = GetWorld();
	ApplyStatusAt(Kind, Magnitude, Seconds, Source, World != nullptr ? World->GetTimeSeconds() : 0.0);
}

void UGolemStatusComponent::ApplyStatusAt(const EGolemStatus Kind, const float Magnitude, const float Seconds, const FName Source,
	const double Now)
{
	if (GetOwner() == nullptr || !GetOwner()->HasAuthority() || !FMath::IsFinite(Magnitude) || !FMath::IsFinite(Seconds)
		|| Seconds <= 0.0f)
	{
		return;
	}
	FGolemStatusEntry* Entry = Statuses.FindByPredicate([Kind, Source](const FGolemStatusEntry& Existing)
	{
		return Existing.Kind == Kind && Existing.Source == Source;
	});
	if (Entry == nullptr)
	{
		Entry = &Statuses.AddDefaulted_GetRef();
		Entry->Kind = Kind;
		Entry->Source = Source;
	}
	Entry->Magnitude = Magnitude;
	Entry->EndServerTime = Now + Seconds;
	Publish();
}

void UGolemStatusComponent::RemoveStatusesFrom(const FName Source)
{
	if (GetOwner() == nullptr || !GetOwner()->HasAuthority())
	{
		return;
	}
	if (Statuses.RemoveAll([Source](const FGolemStatusEntry& Entry) { return Entry.Source == Source; }) > 0)
	{
		Publish();
	}
}

void UGolemStatusComponent::ClearStatuses()
{
	if (GetOwner() != nullptr && GetOwner()->HasAuthority() && !Statuses.IsEmpty())
	{
		Statuses.Reset();
		Publish();
	}
}

void UGolemStatusComponent::AdvanceTo(const double Now, const float DeltaSeconds)
{
	AActor* Owner = GetOwner();
	if (Owner == nullptr || !Owner->HasAuthority())
	{
		return;
	}
	const float Regeneration = GetStatusSum(EGolemStatus::Regeneration);
	if (Regeneration > 0.0f && DeltaSeconds > 0.0f)
	{
		UGolemAbilitySystemComponent* AbilitySystem = Owner->FindComponentByClass<UGolemAbilitySystemComponent>();
		const UGolemAttributeSet* Attributes = AbilitySystem != nullptr ? AbilitySystem->GetGolemAttributes() : nullptr;
		const UGolemLifeComponent* Life = AbilitySystem != nullptr ? AbilitySystem->GetLifeComponent() : nullptr;
		// Regeneration keeps a standing Golem up; it never raises one that is down.
		if (Attributes != nullptr && Life != nullptr && Life->IsAlive() && Attributes->GetHealth() < Attributes->GetMaxHealth())
		{
			AbilitySystem->SetNumericAttributeBase(UGolemAttributeSet::GetHealthAttribute(), FMath::Min(Attributes->GetMaxHealth(),
				Attributes->GetHealth() + Attributes->GetMaxHealth() * Regeneration * DeltaSeconds));
		}
	}
	if (Statuses.RemoveAll([Now](const FGolemStatusEntry& Entry) { return Entry.EndServerTime <= Now; }) > 0)
	{
		Publish();
	}
}

bool UGolemStatusComponent::HasStatus(const EGolemStatus Kind) const
{
	return Statuses.ContainsByPredicate([Kind](const FGolemStatusEntry& Entry) { return Entry.Kind == Kind; });
}

float UGolemStatusComponent::GetStatusScale(const EGolemStatus Kind) const
{
	float Scale = 1.0f;
	for (const FGolemStatusEntry& Entry : Statuses)
	{
		if (Entry.Kind == Kind)
		{
			Scale *= Entry.Magnitude;
		}
	}
	return Scale;
}

float UGolemStatusComponent::GetStatusSum(const EGolemStatus Kind) const
{
	float Sum = 0.0f;
	for (const FGolemStatusEntry& Entry : Statuses)
	{
		if (Entry.Kind == Kind)
		{
			Sum += Entry.Magnitude;
		}
	}
	return Sum;
}

UGolemStatusComponent* UGolemStatusComponent::Find(const AActor* Actor)
{
	return Actor != nullptr ? Actor->FindComponentByClass<UGolemStatusComponent>() : nullptr;
}

bool UGolemStatusComponent::ActorHas(const AActor* Actor, const EGolemStatus Kind)
{
	const UGolemStatusComponent* Status = Find(Actor);
	return Status != nullptr && Status->HasStatus(Kind);
}

float UGolemStatusComponent::ActorScale(const AActor* Actor, const EGolemStatus Kind)
{
	const UGolemStatusComponent* Status = Find(Actor);
	return Status != nullptr ? Status->GetStatusScale(Kind) : 1.0f;
}

void UGolemStatusComponent::Publish()
{
	if (AActor* Owner = GetOwner())
	{
		Owner->ForceNetUpdate();
	}
	OnStatusChanged.Broadcast();
}

void UGolemStatusComponent::OnRep_Statuses()
{
	OnStatusChanged.Broadcast();
}
