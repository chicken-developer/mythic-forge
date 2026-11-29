#include "Books/GolemBookEffects.h"

#include "AbilitySystemGlobals.h"
#include "Attributes/GolemAttributeSet.h"
#include "Components/GolemAbilitySystemComponent.h"
#include "Components/GolemCombatComponent.h"
#include "Components/GolemDreamKitComponent.h"
#include "Components/GolemLifeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Tags/GolemGameplayTags.h"
#include "Types/GolemElement.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectIterator.h"
#include "Voids/GolemColorVoidComponent.h"
#include "Voids/GolemVoidHostComponent.h"

#define LOCTEXT_NAMESPACE "GolemBookEffects"

namespace
{
	/** How far off the line of sight a void may be and still be taken by an aimed book. */
	constexpr float GolemBookAimDegrees = 8.0f;

	/** A field renews its status this far ahead, so the status ends shortly after an enemy walks out. */
	constexpr float GolemBookFieldGraceSeconds = 0.5f;

	UGolemAbilitySystemComponent* GolemBookASC(AActor* Actor)
	{
		return IsValid(Actor) ? Cast<UGolemAbilitySystemComponent>(
			UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor, true)) : nullptr;
	}

	FGolemResult GolemBookNothing(const FName Context, const FText& Message)
	{
		return FGolemResult::Failure(EGolemError::NotFound, Context, Message);
	}

	/** Every party Golem of the user's world except the user. */
	TArray<UGolemAbilitySystemComponent*> GolemBookAllies(const AActor* User)
	{
		TArray<UGolemAbilitySystemComponent*> Allies;
		for (TObjectIterator<UGolemAbilitySystemComponent> It; It; ++It)
		{
			UGolemAbilitySystemComponent* Candidate = *It;
			AActor* Actor = IsValid(Candidate) ? Candidate->GetOwner() : nullptr;
			if (IsValid(Actor) && Actor != User && Actor->GetWorld() == User->GetWorld() && Candidate->GetLifeComponent() != nullptr
				&& Candidate->GetGolemAttributes() != nullptr && Candidate->HasMatchingGameplayTag(GolemGameplayTags::Role_Party_Golem))
			{
				Allies.Add(Candidate);
			}
		}
		Allies.Sort([](const UGolemAbilitySystemComponent& Left, const UGolemAbilitySystemComponent& Right)
		{
			return Left.GetPathName() < Right.GetPathName();
		});
		return Allies;
	}

	bool GolemBookWithin(const AActor* User, const FVector& Location, const float Range)
	{
		return FVector::DistSquared(User->GetActorLocation(), Location) <= FMath::Square(static_cast<double>(Range));
	}

	void GolemBookAim(const AActor* User, FVector& OutLocation, FVector& OutDirection)
	{
		// A player aims with the camera; an AI Golem with the way it faces.
		const APawn* Pawn = Cast<APawn>(User);
		const AController* Controller = Pawn != nullptr ? Pawn->GetController() : nullptr;
		if (Controller != nullptr && Controller->IsPlayerController())
		{
			FRotator Rotation;
			Controller->GetPlayerViewPoint(OutLocation, Rotation);
			OutDirection = Rotation.Vector();
			return;
		}
		OutLocation = User->GetActorLocation();
		OutDirection = User->GetActorForwardVector();
	}
}

AGolemBookZone::AGolemBookZone()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Disc = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Disc"));
	Disc->SetStaticMesh(CylinderMesh.Object);
	Disc->SetMaterial(0, ShapeMaterial.Object);
	Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Disc->SetCanEverAffectNavigation(false);
	SetRootComponent(Disc);
}

void AGolemBookZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGolemBookZone, ZoneRadius);
	DOREPLIFETIME(AGolemBookZone, bOneShot);
}

void AGolemBookZone::BeginPlay()
{
	Super::BeginPlay();
	DiscMaterial = Disc->CreateDynamicMaterialInstance(0);
	RefreshVisual();
}

void AGolemBookZone::InitializeZone(AActor* InSource, const FName InSourceId, const EGolemStatus InStatus, const float InMagnitude,
	const float InRadius, const float InLifeSeconds, const float InStatusSeconds, const bool bInOneShot)
{
	if (!HasAuthority() || GetWorld() == nullptr)
	{
		return;
	}
	Source = InSource;
	SourceId = InSourceId;
	Status = InStatus;
	Magnitude = InMagnitude;
	ZoneRadius = FMath::Max(InRadius, 10.0f);
	StatusSeconds = FMath::Max(InStatusSeconds, 0.0f);
	bOneShot = bInOneShot;
	EndTime = GetWorld()->GetTimeSeconds() + FMath::Max(InLifeSeconds, 0.1f);
	bZoneReady = true;
	RefreshVisual();
	ForceNetUpdate();
}

void AGolemBookZone::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && GetWorld() != nullptr)
	{
		StepZone(GetWorld()->GetTimeSeconds());
	}
}

void AGolemBookZone::StepZone(const double Now)
{
	if (!HasAuthority() || !bZoneReady)
	{
		return;
	}
	if (Now >= EndTime || !Source.IsValid())
	{
		Destroy();
		return;
	}
	bool bCaught = false;
	for (TObjectIterator<UGolemStatusComponent> It; It; ++It)
	{
		UGolemStatusComponent* Target = *It;
		AActor* Actor = IsValid(Target) ? Target->GetOwner() : nullptr;
		if (!IsValid(Actor) || Actor->GetWorld() != GetWorld() || !UGolemCombatComponent::AreHostile(Source.Get(), Actor)
			|| FVector::DistSquared2D(Actor->GetActorLocation(), GetActorLocation()) > FMath::Square(static_cast<double>(ZoneRadius)))
		{
			continue;
		}
		// A field renews a short status every step; a trap gives its whole duration once.
		Target->ApplyStatusAt(Status, Magnitude, bOneShot ? StatusSeconds : GolemBookFieldGraceSeconds, SourceId, Now);
		bCaught = true;
		if (bOneShot)
		{
			break;
		}
	}
	if (bCaught && bOneShot)
	{
		Destroy();
	}
}

void AGolemBookZone::OnRep_Zone()
{
	RefreshVisual();
}

void AGolemBookZone::RefreshVisual()
{
	// The engine cylinder is 100 cm wide and tall: a thin disc of the zone's radius.
	Disc->SetRelativeScale3D(FVector(ZoneRadius * 2.0f / 100.0f, ZoneRadius * 2.0f / 100.0f, 0.03f));
	if (DiscMaterial != nullptr)
	{
		DiscMaterial->SetVectorParameterValue(TEXT("Color"), bOneShot ? FLinearColor(0.75f, 0.6f, 0.2f) : FLinearColor(0.55f, 0.7f, 0.85f));
	}
}

FGolemResult GolemBookEffects::Execute(AActor* User, const FGolemSkillBookRow& Row)
{
	UWorld* World = IsValid(User) ? User->GetWorld() : nullptr;
	UGolemAbilitySystemComponent* UserASC = GolemBookASC(User);
	if (World == nullptr || !User->HasAuthority() || UserASC == nullptr || UserASC->GetGolemAttributes() == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("BookUser"), FText::GetEmpty());
	}
	const FGolemResult RowResult = Row.Validate();
	if (!RowResult.IsSuccess())
	{
		return RowResult;
	}
	const double Now = World->GetTimeSeconds();
	const UGolemAttributeSet* UserAttributes = UserASC->GetGolemAttributes();
	FGameplayTagContainer OwnedTags;
	UserASC->GetOwnedGameplayTags(OwnedTags);
	EGolemElement Element = EGolemElement::Earth;
	const bool bHasElement = GolemElements::FromOwnedTags(OwnedTags, Element);
	UGolemStatusComponent* UserStatus = UGolemStatusComponent::Find(User);
	const FVector Feet = User->GetActorLocation();

	switch (Row.Effect)
	{
	case EGolemBookEffect::ColorShockwave:
	{
		if (!bHasElement)
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("BookElement"), FText::GetEmpty());
		}
		TArray<UGolemColorVoidComponent*> Reached;
		for (UGolemColorVoidComponent* Void : UGolemColorVoidComponent::GetHittableVoids(World))
		{
			if (GolemBookWithin(User, Void->GetComponentLocation(), Row.Radius + Void->GetScaledSphereRadius()))
			{
				Reached.Add(Void);
			}
		}
		if (Reached.IsEmpty())
		{
			return GolemBookNothing(TEXT("BookNoVoid"), LOCTEXT("NoVoidNear", "No open void is within reach of the shockwave."));
		}
		// Every void in reach takes the user's colour, the ones that do not want it included.
		for (UGolemColorVoidComponent* Void : Reached)
		{
			Void->ApplyElement(Element, UserAttributes->GetColorHold(), User);
		}
		return FGolemResult::Success();
	}
	case EGolemBookEffect::Taunt:
		if (UserStatus == nullptr)
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("BookStatus"), FText::GetEmpty());
		}
		UserStatus->ApplyStatusAt(EGolemStatus::Taunting, 1.0f, Row.Duration, Row.BookId, Now);
		return FGolemResult::Success();
	case EGolemBookEffect::DamageReduction:
		if (UserStatus == nullptr)
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("BookStatus"), FText::GetEmpty());
		}
		UserStatus->ApplyStatusAt(EGolemStatus::DamageTaken, Row.Magnitude, Row.Duration, Row.BookId, Now);
		return FGolemResult::Success();
	case EGolemBookEffect::PiercingColorShot:
	{
		if (!bHasElement)
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("BookElement"), FText::GetEmpty());
		}
		FVector AimLocation;
		FVector AimDirection;
		GolemBookAim(User, AimLocation, AimDirection);
		// The arrow passes through bodies, so nothing but the void itself has to be in the line.
		UGolemColorVoidComponent* Void = UGolemColorVoidComponent::FindAimedVoid(World, AimLocation, AimDirection,
			Row.Range + static_cast<float>(FVector::Dist(AimLocation, Feet)), GolemBookAimDegrees);
		if (Void == nullptr || !GolemBookWithin(User, Void->GetComponentLocation(), Row.Range))
		{
			return GolemBookNothing(TEXT("BookAim"), LOCTEXT("AimAtVoid", "Aim at a glowing void within reach."));
		}
		Void->ApplyElement(Element, UserAttributes->GetColorHold(), User);
		return FGolemResult::Success();
	}
	case EGolemBookEffect::SlowTrap:
	case EGolemBookEffect::SlowField:
	{
		const bool bTrap = Row.Effect == EGolemBookEffect::SlowTrap;
		FActorSpawnParameters Parameters;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AGolemBookZone* Zone = World->SpawnActor<AGolemBookZone>(AGolemBookZone::StaticClass(),
			FTransform(FVector(Feet.X, Feet.Y, Feet.Z - 80.0)), Parameters);
		if (Zone == nullptr)
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("BookZone"), FText::GetEmpty());
		}
		Zone->InitializeZone(User, Row.BookId, bTrap ? EGolemStatus::MoveSpeed : EGolemStatus::ActionTime, Row.Magnitude,
			Row.Radius, bTrap ? Row.Lifetime : Row.Duration, Row.Duration, bTrap);
		return FGolemResult::Success();
	}
	case EGolemBookEffect::RevealVoids:
	{
		UGolemVoidHostComponent* Best = nullptr;
		double BestDistance = FMath::Square(static_cast<double>(Row.Range));
		for (TObjectIterator<UGolemVoidHostComponent> It; It; ++It)
		{
			UGolemVoidHostComponent* Host = *It;
			AActor* Actor = IsValid(Host) ? Host->GetOwner() : nullptr;
			if (!IsValid(Actor) || Actor->GetWorld() != World || Host->IsRestored() || !UGolemCombatComponent::AreHostile(User, Actor))
			{
				continue;
			}
			const double Distance = FVector::DistSquared(Feet, Actor->GetActorLocation());
			if (Distance <= BestDistance && (Best == nullptr || Distance < BestDistance
				|| Actor->GetPathName() < Best->GetOwner()->GetPathName()))
			{
				BestDistance = Distance;
				Best = Host;
			}
		}
		if (Best == nullptr)
		{
			return GolemBookNothing(TEXT("BookNoEnemy"), LOCTEXT("NoEnemyNear", "No enemy is within reach."));
		}
		Best->RevealAllFor(Row.Duration, Now);
		return FGolemResult::Success();
	}
	case EGolemBookEffect::HomingColorShot:
	{
		if (!bHasElement)
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("BookElement"), FText::GetEmpty());
		}
		UGolemColorVoidComponent* Best = nullptr;
		double BestDistance = TNumericLimits<double>::Max();
		for (UGolemColorVoidComponent* Void : UGolemColorVoidComponent::GetHittableVoids(World))
		{
			const double Distance = FVector::DistSquared(Feet, Void->GetComponentLocation());
			// It only looks for voids that still need the user's element, so it never dulls one.
			if ((Void->GetMissingMask() & GolemElements::Mask(Element)) != 0 && GolemBookWithin(User, Void->GetComponentLocation(), Row.Range)
				&& Distance < BestDistance)
			{
				BestDistance = Distance;
				Best = Void;
			}
		}
		if (Best == nullptr)
		{
			return GolemBookNothing(TEXT("BookNoVoid"), LOCTEXT("NoVoidWants", "No void within reach needs this colour."));
		}
		Best->ApplyElement(Element, UserAttributes->GetColorHold(), User);
		return FGolemResult::Success();
	}
	case EGolemBookEffect::HealAlly:
	{
		UGolemAbilitySystemComponent* Best = nullptr;
		float BestFraction = 1.0f;
		for (UGolemAbilitySystemComponent* Ally : GolemBookAllies(User))
		{
			const float Fraction = Ally->GetGolemAttributes()->GetHealth() / FMath::Max(Ally->GetGolemAttributes()->GetMaxHealth(), 1.0f);
			if (Ally->GetLifeComponent()->IsAlive() && Fraction < BestFraction
				&& GolemBookWithin(User, Ally->GetOwner()->GetActorLocation(), Row.Range))
			{
				BestFraction = Fraction;
				Best = Ally;
			}
		}
		if (Best == nullptr)
		{
			return GolemBookNothing(TEXT("BookNoAlly"), LOCTEXT("NoHurtAlly", "No hurt team-mate is within reach."));
		}
		return UGolemAbilitySystemComponent::ApplyHeal(Best->GetOwner(), Best->GetGolemAttributes()->GetMaxHealth() * Row.Magnitude);
	}
	case EGolemBookEffect::HealSelf:
		if (UserAttributes->GetHealth() >= UserAttributes->GetMaxHealth())
		{
			return GolemBookNothing(TEXT("BookFullHealth"), LOCTEXT("FullHealth", "This Golem is not hurt."));
		}
		return UGolemAbilitySystemComponent::ApplyHeal(User, UserAttributes->GetMaxHealth() * Row.Magnitude);
	case EGolemBookEffect::ReviveAlly:
	{
		UGolemAbilitySystemComponent* Best = nullptr;
		double BestDistance = TNumericLimits<double>::Max();
		for (UGolemAbilitySystemComponent* Ally : GolemBookAllies(User))
		{
			const double Distance = FVector::DistSquared(Feet, Ally->GetOwner()->GetActorLocation());
			if (Ally->GetLifeComponent()->IsDowned() && Distance < BestDistance
				&& GolemBookWithin(User, Ally->GetOwner()->GetActorLocation(), Row.Range))
			{
				BestDistance = Distance;
				Best = Ally;
			}
		}
		if (Best == nullptr)
		{
			return GolemBookNothing(TEXT("BookNoDowned"), LOCTEXT("NoDownedAlly", "No downed team-mate is within reach."));
		}
		return Best->GetLifeComponent()->RestoreToLife(Row.Magnitude);
	}
	default:
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("BookEffect"), FText::GetEmpty());
	}
}

void GolemBookEffects::BindKit(UGolemDreamKitComponent& Kit)
{
	Kit.BookExecutor.BindStatic(&GolemBookEffects::Execute);
}

#undef LOCTEXT_NAMESPACE
