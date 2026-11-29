#include "Components/GolemDreamKitComponent.h"

#include "Components/GolemAbilitySystemComponent.h"
#include "Components/GolemLifeComponent.h"
#include "Components/GolemProfileComponent.h"
#include "Definitions/GolemEconomyDefinition.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"
#include "Net/UnrealNetwork.h"
#include "Status/GolemStatusComponent.h"
#include "Tags/GolemGameplayTags.h"

#define LOCTEXT_NAMESPACE "GolemDreamKit"

UGolemDreamKitComponent::UGolemDreamKitComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
}

void UGolemDreamKitComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UGolemDreamKitComponent, Books);
	DOREPLIFETIME(UGolemDreamKitComponent, Cards);
	DOREPLIFETIME(UGolemDreamKitComponent, ShopOffer);
	DOREPLIFETIME(UGolemDreamKitComponent, ShopPurchasedMask);
	DOREPLIFETIME(UGolemDreamKitComponent, ActiveCard);
	DOREPLIFETIME(UGolemDreamKitComponent, ActiveCardEndServerTime);
}

void UGolemDreamKitComponent::TickComponent(const float DeltaTime, const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const UWorld* World = GetWorld();
	if (World != nullptr && IsAuthority() && !ActiveCard.IsNone())
	{
		AdvanceTo(World->GetTimeSeconds());
	}
}

void UGolemDreamKitComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OnKitChanged.Clear();
	BookExecutor.Unbind();
	Super::EndPlay(EndPlayReason);
}

bool UGolemDreamKitComponent::IsAuthority() const
{
	return GetOwner() != nullptr && GetOwner()->HasAuthority();
}

bool UGolemDreamKitComponent::IsOwnerStanding() const
{
	const UGolemAbilitySystemComponent* AbilitySystem = GetOwner() != nullptr
		? GetOwner()->FindComponentByClass<UGolemAbilitySystemComponent>() : nullptr;
	// A kit on an actor with no life component (a test fixture) is always usable.
	return AbilitySystem == nullptr || AbilitySystem->GetLifeComponent() == nullptr || AbilitySystem->GetLifeComponent()->IsAlive();
}

void UGolemDreamKitComponent::Publish()
{
	if (AActor* Owner = GetOwner())
	{
		Owner->ForceNetUpdate();
	}
	OnKitChanged.Broadcast();
}

void UGolemDreamKitComponent::OnRep_Kit()
{
	OnKitChanged.Broadcast();
}

FGolemResult UGolemDreamKitComponent::ConfigureKit(const UGolemEconomyDefinition* InEconomy)
{
	if (!IsAuthority())
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("ConfigureKit"), FText::GetEmpty());
	}
	if (InEconomy == nullptr)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("ConfigureKit"), FText::GetEmpty());
	}
	const FGolemResult Validation = InEconomy->ValidateEconomy();
	if (!Validation.IsSuccess())
	{
		return Validation;
	}
	Economy = InEconomy;
	return FGolemResult::Success();
}

FGolemResult UGolemDreamKitComponent::TryAddBook(const FName BookId)
{
	if (!IsAuthority() || Economy == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("AddBook"), FText::GetEmpty());
	}
	if (GolemBookShop::FindRow(Economy->GetSkillBooks(), BookId) == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotFound, BookId, FText::GetEmpty());
	}
	if (Books.Num() >= Economy->GetBookRules().BagSize)
	{
		return FGolemResult::Failure(EGolemError::CapacityExceeded, TEXT("BookBag"),
			LOCTEXT("BagFull", "This Golem already carries four books."));
	}
	Books.Add(BookId);
	Publish();
	return FGolemResult::Success();
}

FGolemResult UGolemDreamKitComponent::SetShopOffer(const TArray<FName>& Offer)
{
	if (!IsAuthority() || Economy == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("ShopOffer"), FText::GetEmpty());
	}
	if (Offer.Num() > 8)
	{
		return FGolemResult::Failure(EGolemError::CapacityExceeded, TEXT("ShopOffer"), FText::GetEmpty());
	}
	ShopOffer = Offer;
	ShopPurchasedMask = 0;
	Publish();
	return FGolemResult::Success();
}

void UGolemDreamKitComponent::ClearShopOffer()
{
	if (IsAuthority() && (!ShopOffer.IsEmpty() || ShopPurchasedMask != 0))
	{
		ShopOffer.Reset();
		ShopPurchasedMask = 0;
		Publish();
	}
}

FGolemResult UGolemDreamKitComponent::TryBuyOffer(const int32 OfferIndex, UGolemProfileComponent* Payer)
{
	if (!IsAuthority() || Economy == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("BuyBook"), FText::GetEmpty());
	}
	if (Payer == nullptr || !ShopOffer.IsValidIndex(OfferIndex))
	{
		return FGolemResult::Failure(EGolemError::OutOfRange, TEXT("BuyBookOffer"),
			LOCTEXT("NoSuchOffer", "That book is not on the shelf."));
	}
	if (IsOfferPurchased(OfferIndex))
	{
		return FGolemResult::Failure(EGolemError::Conflict, TEXT("BuyBookSold"),
			LOCTEXT("OfferSold", "That book was already bought."));
	}
	const TArray<FGolemSkillBookRow> Rows = Economy->GetSkillBooks();
	const FGolemSkillBookRow* Row = GolemBookShop::FindRow(Rows, ShopOffer[OfferIndex]);
	const int32 Price = Row != nullptr ? GolemBookShop::PriceOf(*Row, Economy->GetBookRules()) : INDEX_NONE;
	if (Row == nullptr || Price == INDEX_NONE)
	{
		return FGolemResult::Failure(EGolemError::NotFound, TEXT("BuyBookRow"), FText::GetEmpty());
	}
	if (Books.Num() >= Economy->GetBookRules().BagSize)
	{
		return FGolemResult::Failure(EGolemError::CapacityExceeded, TEXT("BookBag"),
			LOCTEXT("BagFullBuy", "This Golem already carries four books."));
	}
	// The payment is the last thing that can fail, so a refused purchase leaves bag and wallet untouched.
	const FGolemResult Payment = Payer->TrySpend(Price, TEXT("SkillBook"));
	if (!Payment.IsSuccess())
	{
		return Payment;
	}
	Books.Add(Row->BookId);
	ShopPurchasedMask |= static_cast<uint8>(1u << OfferIndex);
	Publish();
	return FGolemResult::Success();
}

FGolemResult UGolemDreamKitComponent::TryUseBook(const int32 BagSlot)
{
	if (!IsAuthority() || Economy == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("UseBook"), FText::GetEmpty());
	}
	if (!Books.IsValidIndex(BagSlot))
	{
		return FGolemResult::Failure(EGolemError::OutOfRange, TEXT("UseBookSlot"),
			LOCTEXT("EmptySlot", "There is no book in that slot."));
	}
	if (!IsOwnerStanding())
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("UseBookDowned"),
			LOCTEXT("DownedBook", "A downed Golem cannot use a book."));
	}
	const TArray<FGolemSkillBookRow> Rows = Economy->GetSkillBooks();
	const FGolemSkillBookRow* Row = GolemBookShop::FindRow(Rows, Books[BagSlot]);
	if (Row == nullptr || !BookExecutor.IsBound())
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("UseBookExecutor"), FText::GetEmpty());
	}
	const FGolemResult Effect = BookExecutor.Execute(GetOwner(), *Row);
	if (!Effect.IsSuccess())
	{
		return Effect;
	}
	Books.RemoveAt(BagSlot);
	Publish();
	return FGolemResult::Success();
}

FGolemResult UGolemDreamKitComponent::TryAddCard(const FName CardId)
{
	if (!IsAuthority() || Economy == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("AddCard"), FText::GetEmpty());
	}
	if (GolemTarotRules::FindRow(Economy->GetTarotCards(), CardId) == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotFound, CardId, FText::GetEmpty());
	}
	if (Cards.Num() >= Economy->GetTarotRules().HoldSize)
	{
		return FGolemResult::Failure(EGolemError::CapacityExceeded, TEXT("TarotHold"), FText::GetEmpty());
	}
	Cards.Add(CardId);
	Publish();
	return FGolemResult::Success();
}

FGolemResult UGolemDreamKitComponent::TryActivateCard(const int32 HoldSlot)
{
	const UWorld* World = GetWorld();
	return TryActivateCardAt(HoldSlot, World != nullptr ? World->GetTimeSeconds() : 0.0);
}

FGolemResult UGolemDreamKitComponent::TryActivateCardAt(const int32 HoldSlot, const double Now)
{
	if (!IsAuthority() || Economy == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("ActivateCard"), FText::GetEmpty());
	}
	if (!Cards.IsValidIndex(HoldSlot))
	{
		return FGolemResult::Failure(EGolemError::OutOfRange, TEXT("ActivateCardSlot"),
			LOCTEXT("NoCard", "There is no card in that slot."));
	}
	if (!ActiveCard.IsNone())
	{
		return FGolemResult::Failure(EGolemError::Conflict, TEXT("ActivateCardBusy"),
			LOCTEXT("CardBusy", "Another card is still active."));
	}
	if (!IsOwnerStanding())
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("ActivateCardDowned"),
			LOCTEXT("DownedCard", "A downed Golem cannot turn a card."));
	}
	const TArray<FGolemTarotCardRow> Rows = Economy->GetTarotCards();
	const FGolemTarotCardRow* Row = GolemTarotRules::FindRow(Rows, Cards[HoldSlot]);
	if (Row == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotFound, TEXT("ActivateCardRow"), FText::GetEmpty());
	}
	const float Seconds = Economy->GetTarotRules().ActiveSeconds;
	AActor* Owner = GetOwner();
	UGolemAbilitySystemComponent* AbilitySystem = Owner->FindComponentByClass<UGolemAbilitySystemComponent>();
	if (AbilitySystem != nullptr && Row->Effect != nullptr)
	{
		const FGameplayEffectSpecHandle Spec = AbilitySystem->MakeOutgoingSpec(Row->Effect, 1.0f, AbilitySystem->MakeEffectContext());
		if (!Spec.IsValid())
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("ActivateCardSpec"), FText::GetEmpty());
		}
		Spec.Data->SetSetByCallerMagnitude(GolemGameplayTags::Data_Tarot_Duration, Seconds);
		Spec.Data->SetSetByCallerMagnitude(GolemGameplayTags::Data_Tarot_PowerScale, Row->PowerScale);
		Spec.Data->SetSetByCallerMagnitude(GolemGameplayTags::Data_Tarot_ColorHoldBonus, Row->ColorHoldBonus);
		ActiveCardEffect = AbilitySystem->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
		if (!ActiveCardEffect.WasSuccessfullyApplied())
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("ActivateCardEffect"), FText::GetEmpty());
		}
	}
	if (UGolemStatusComponent* Status = UGolemStatusComponent::Find(Owner))
	{
		if (Row->MoveSpeedScale != 1.0f)
		{
			Status->ApplyStatusAt(EGolemStatus::MoveSpeed, Row->MoveSpeedScale, Seconds, Row->CardId, Now);
		}
		if (Row->RegenPerSecond > 0.0f)
		{
			Status->ApplyStatusAt(EGolemStatus::Regeneration, Row->RegenPerSecond, Seconds, Row->CardId, Now);
		}
		if (Row->bUntargetable)
		{
			Status->ApplyStatusAt(EGolemStatus::Untargetable, 1.0f, Seconds, Row->CardId, Now);
		}
		if (Row->bNoDull)
		{
			Status->ApplyStatusAt(EGolemStatus::NoDull, 1.0f, Seconds, Row->CardId, Now);
		}
	}
	ActiveCard = Row->CardId;
	ActiveCardEndServerTime = Now + Seconds;
	// The card leaves the hand when it is turned; it disappears for good when its time is up.
	Cards.RemoveAt(HoldSlot);
	Publish();
	return FGolemResult::Success();
}

void UGolemDreamKitComponent::AdvanceTo(const double Now)
{
	if (IsAuthority() && !ActiveCard.IsNone() && Now >= ActiveCardEndServerTime)
	{
		EndActiveCard();
		Publish();
	}
}

void UGolemDreamKitComponent::EndActiveCard()
{
	AActor* Owner = GetOwner();
	if (Owner != nullptr && ActiveCardEffect.IsValid())
	{
		if (UGolemAbilitySystemComponent* AbilitySystem = Owner->FindComponentByClass<UGolemAbilitySystemComponent>())
		{
			AbilitySystem->RemoveActiveGameplayEffect(ActiveCardEffect);
		}
	}
	if (UGolemStatusComponent* Status = UGolemStatusComponent::Find(Owner))
	{
		Status->RemoveStatusesFrom(ActiveCard);
	}
	ActiveCardEffect.Invalidate();
	ActiveCard = NAME_None;
	ActiveCardEndServerTime = 0.0;
}

void UGolemDreamKitComponent::ClearForWake()
{
	if (!IsAuthority())
	{
		return;
	}
	if (!ActiveCard.IsNone())
	{
		EndActiveCard();
	}
	Books.Reset();
	Cards.Reset();
	ShopOffer.Reset();
	ShopPurchasedMask = 0;
	Publish();
}

#undef LOCTEXT_NAMESPACE
