#include "Sites/GolemDistrictActor.h"

#include "Components/BoxComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

AGolemDistrictActor::AGolemDistrictActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	bAlwaysRelevant = true;

	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bounds->SetCanEverAffectNavigation(false);
	Bounds->SetBoxExtent(HalfExtent, false);
	SetRootComponent(Bounds);

	// Attached to a shape and not unbound: the grade applies inside the district only.
	Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Grade"));
	Grade->SetupAttachment(Bounds);
	Grade->bUnbound = false;
	Grade->Settings.bOverride_ColorSaturation = true;
}

void AGolemDistrictActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGolemDistrictActor, State);
	DOREPLIFETIME(AGolemDistrictActor, TargetSaturation);
	DOREPLIFETIME(AGolemDistrictActor, BlendSeconds);
}

void AGolemDistrictActor::BeginPlay()
{
	Super::BeginPlay();
	Bounds->SetBoxExtent(HalfExtent, false);
	ShownSaturation = TargetSaturation;
	ApplyShownSaturation();
}

void AGolemDistrictActor::ConfigureDistrict(const FName InDistrictId, const FVector& InHalfExtent)
{
	DistrictId = InDistrictId;
	HalfExtent = FVector(FMath::Max(InHalfExtent.X, 100.0), FMath::Max(InHalfExtent.Y, 100.0), FMath::Max(InHalfExtent.Z, 100.0));
	Bounds->SetBoxExtent(HalfExtent, false);
}

void AGolemDistrictActor::SetDistrictState(const EGolemDistrictState InState, const float InSaturation, const float InBlendSeconds)
{
	if (!HasAuthority())
	{
		return;
	}
	State = InState;
	BlendSeconds = FMath::Max(InBlendSeconds, 0.0f);
	TargetSaturation = FMath::Clamp(InSaturation, 0.0f, 1.0f);
	ForceNetUpdate();
	OnRep_Target();
}

void AGolemDistrictActor::OnRep_Target()
{
	BlendFrom = ShownSaturation;
	BlendElapsed = 0.0f;
	if (BlendSeconds <= 0.0f || FMath::IsNearlyEqual(ShownSaturation, TargetSaturation))
	{
		ShownSaturation = TargetSaturation;
		ApplyShownSaturation();
		SetActorTickEnabled(false);
		return;
	}
	SetActorTickEnabled(true);
}

void AGolemDistrictActor::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AdvanceBlend(DeltaSeconds);
}

void AGolemDistrictActor::AdvanceBlend(const float DeltaSeconds)
{
	if (FMath::IsNearlyEqual(ShownSaturation, TargetSaturation) || BlendSeconds <= 0.0f)
	{
		ShownSaturation = TargetSaturation;
		ApplyShownSaturation();
		SetActorTickEnabled(false);
		return;
	}
	BlendElapsed += FMath::Max(DeltaSeconds, 0.0f);
	const float Alpha = FMath::Clamp(BlendElapsed / BlendSeconds, 0.0f, 1.0f);
	ShownSaturation = FMath::Lerp(BlendFrom, TargetSaturation, Alpha);
	ApplyShownSaturation();
	if (Alpha >= 1.0f)
	{
		SetActorTickEnabled(false);
	}
}

void AGolemDistrictActor::ApplyShownSaturation()
{
	if (Grade != nullptr)
	{
		Grade->Settings.ColorSaturation = FVector4(ShownSaturation, ShownSaturation, ShownSaturation, 1.0f);
	}
}

AGolemDistrictActor* AGolemDistrictActor::Find(const UWorld* World, const FName InDistrictId)
{
	if (World == nullptr)
	{
		return nullptr;
	}
	for (TActorIterator<AGolemDistrictActor> It(World); It; ++It)
	{
		if (It->DistrictId == InDistrictId)
		{
			return *It;
		}
	}
	return nullptr;
}
