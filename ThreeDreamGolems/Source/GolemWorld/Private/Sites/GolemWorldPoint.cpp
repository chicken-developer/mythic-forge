#include "Sites/GolemWorldPoint.h"

#include "Sites/GolemWorldLabel.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Text/GolemText.h"
#include "UObject/ConstructorHelpers.h"

AGolemWorldPoint::AGolemWorldPoint()
{
	// The only thing that changes at run time is which way the label faces: towards the local camera.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bAllowTickOnDedicatedServer = false;
	// Points are part of the map on every machine and never change at run time.
	bReplicates = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Post = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Post"));
	Post->SetStaticMesh(CylinderMesh.Object);
	Post->SetMaterial(0, ShapeMaterial.Object);
	Post->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Post->SetCanEverAffectNavigation(false);
	Post->SetRelativeScale3D(FVector(0.6, 0.6, 0.15));
	SetRootComponent(Post);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Post);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AGolemWorldPoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshPresentation();
}

void AGolemWorldPoint::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	RefreshPresentation();
}

void AGolemWorldPoint::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInstanceDynamic* Material = Post->CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), ColorOf(Kind));
	}
}

void AGolemWorldPoint::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (LabelLanguage != GolemText::GetLanguage())
	{
		RefreshPresentation();
	}
	GolemWorldLabel::FaceViewer(Label);
}

void AGolemWorldPoint::ConfigurePoint(const EGolemWorldPointKind InKind, const FName InDistrictId, const FName InPointId,
	const FText& InLabel, const float InRange)
{
	Kind = InKind;
	DistrictId = InDistrictId;
	PointId = InPointId;
	LabelText = InLabel;
	Range = FMath::Max(InRange, 50.0f);
	RefreshPresentation();
}

void AGolemWorldPoint::RefreshPresentation()
{
	if (Label != nullptr)
	{
		// The post is scaled; undo that for the text so every label has one size.
		const FVector Scale = Post != nullptr ? Post->GetRelativeScale3D() : FVector::OneVector;
		Label->SetRelativeScale3D(FVector(1.0 / FMath::Max(Scale.X, 0.01), 1.0 / FMath::Max(Scale.Y, 0.01),
			1.0 / FMath::Max(Scale.Z, 0.01)));
		Label->SetRelativeLocation(FVector(0.0, 0.0, 240.0 / FMath::Max(Scale.Z, 0.01)));
		Label->SetWorldSize(40.0f);
		// The sign above the post carries the name only; the HUD shows the whole line, with its key
		// and its price, to a player who stands at the post.
		// What stands on the post is the row of its kind in the text table (a Golem with a story has a row of its own);
		// the text saved with the map is only what is shown when the table has no row.
		const FString KindName = StaticEnum<EGolemWorldPointKind>()->GetNameStringByValue(static_cast<int64>(Kind));
		const FName Row = Kind == EGolemWorldPointKind::StoryNpc && !PointId.IsNone()
			? FName(*(FString(TEXT("Point.Npc.")) + PointId.ToString())) : FName(*(FString(TEXT("Point.")) + KindName));
		FString Name = GolemText::GetOr(Row, LabelText.ToString()).ToString();
		LabelLanguage = GolemText::GetLanguage();
		int32 Hint = INDEX_NONE;
		if (Name.FindChar(TEXT('('), Hint) && Hint > 0)
		{
			Name = Name.Left(Hint).TrimEnd();
		}
		Label->SetText(FText::FromString(Name));
		Label->SetTextRenderColor(ColorOf(Kind).ToFColor(true));
	}
}

bool AGolemWorldPoint::IsInRange(const FVector& Location) const
{
	return FVector::DistSquared2D(Location, GetActorLocation()) <= FMath::Square(static_cast<double>(Range));
}

AGolemWorldPoint* AGolemWorldPoint::FindInRange(const UWorld* World, const FVector& Location)
{
	AGolemWorldPoint* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	if (World == nullptr)
	{
		return nullptr;
	}
	for (TActorIterator<AGolemWorldPoint> It(World); It; ++It)
	{
		const double Distance = FVector::DistSquared2D(Location, It->GetActorLocation());
		if (It->IsInRange(Location) && Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = *It;
		}
	}
	return Best;
}

AGolemWorldPoint* AGolemWorldPoint::FindByKind(const UWorld* World, const EGolemWorldPointKind InKind, const FName InDistrictId,
	const int32 Occurrence)
{
	if (World == nullptr)
	{
		return nullptr;
	}
	TArray<AGolemWorldPoint*> Matches;
	for (TActorIterator<AGolemWorldPoint> It(World); It; ++It)
	{
		if (It->Kind == InKind && (InDistrictId.IsNone() || It->DistrictId == InDistrictId))
		{
			Matches.Add(*It);
		}
	}
	// Actor iteration order is not a contract; names are.
	Matches.Sort([](const AGolemWorldPoint& Left, const AGolemWorldPoint& Right)
	{
		return Left.GetName() < Right.GetName();
	});
	return Matches.IsValidIndex(Occurrence) ? Matches[Occurrence] : nullptr;
}

FLinearColor AGolemWorldPoint::ColorOf(const EGolemWorldPointKind InKind)
{
	switch (InKind)
	{
	case EGolemWorldPointKind::CluePoint:
		return FLinearColor(0.2f, 0.9f, 0.9f);
	case EGolemWorldPointKind::Forge:
		return FLinearColor(1.0f, 0.45f, 0.1f);
	case EGolemWorldPointKind::StoryNpc:
		return FLinearColor(0.9f, 0.9f, 0.3f);
	case EGolemWorldPointKind::DreamGate:
		return FLinearColor(0.7f, 0.3f, 1.0f);
	case EGolemWorldPointKind::WitchShop:
		return FLinearColor(1.0f, 0.4f, 0.8f);
	case EGolemWorldPointKind::ReadyGate:
		return FLinearColor(0.3f, 1.0f, 0.3f);
	default:
		return FLinearColor(0.8f, 0.8f, 0.8f);
	}
}
