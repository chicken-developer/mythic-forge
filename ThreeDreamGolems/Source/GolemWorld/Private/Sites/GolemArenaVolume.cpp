#include "Sites/GolemArenaVolume.h"

#include "Sites/GolemWorldLabel.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Text/GolemText.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float GolemBarrierThickness = 40.0f;
	const FLinearColor GolemBarrierColor(0.03f, 0.02f, 0.08f);
}

AGolemArenaVolume::AGolemArenaVolume()
{
	// Ticks only to turn its label towards the local camera.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bAllowTickOnDedicatedServer = false;
	bReplicates = true;
	bAlwaysRelevant = true;

	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bounds->SetCanEverAffectNavigation(false);
	SetRootComponent(Bounds);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UStaticMeshComponent* Wall = CreateDefaultSubobject<UStaticMeshComponent>(
			FName(*FString::Printf(TEXT("BarrierWall%d"), Index)));
		Wall->SetupAttachment(Bounds);
		Wall->SetStaticMesh(CubeMesh.Object);
		Wall->SetMaterial(0, ShapeMaterial.Object);
		Wall->SetCanEverAffectNavigation(false);
		Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Wall->SetVisibility(false);
		BarrierWalls.Add(Wall);
	}

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Bounds);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(90.0f);
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AGolemArenaVolume::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Label != nullptr && LabelLanguage != GolemText::GetLanguage())
	{
		LabelLanguage = GolemText::GetLanguage();
		Label->SetText(Kind == EGolemArenaVolumeKind::Guardian ? GolemText::Get(TEXT("Point.GuardianVolume"))
			: GolemText::Format(TEXT("Point.ArenaVolume"), { FString::FromInt(VolumeIndex + 1) }));
	}
	GolemWorldLabel::FaceViewer(Label);
}

void AGolemArenaVolume::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGolemArenaVolume, bSealed);
}

void AGolemArenaVolume::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshShape();
}

void AGolemArenaVolume::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	RefreshShape();
}

void AGolemArenaVolume::BeginPlay()
{
	Super::BeginPlay();
	BarrierMaterials.Reset();
	for (UStaticMeshComponent* Wall : BarrierWalls)
	{
		UMaterialInstanceDynamic* Material = Wall->CreateDynamicMaterialInstance(0);
		if (Material != nullptr)
		{
			Material->SetVectorParameterValue(TEXT("Color"), GolemBarrierColor);
		}
		BarrierMaterials.Add(Material);
	}
	RefreshBarrier();
}

void AGolemArenaVolume::ConfigureVolume(const FName InDistrictId, const int32 InVolumeIndex,
	const EGolemArenaVolumeKind InKind, const FVector& InHalfExtent)
{
	DistrictId = InDistrictId;
	VolumeIndex = InVolumeIndex;
	Kind = InKind;
	HalfExtent = FVector(FMath::Max(InHalfExtent.X, 200.0), FMath::Max(InHalfExtent.Y, 200.0), FMath::Max(InHalfExtent.Z, 100.0));
	RefreshShape();
}

void AGolemArenaVolume::RefreshShape()
{
	if (Bounds == nullptr)
	{
		return;
	}
	Bounds->SetBoxExtent(HalfExtent, false);
	// The engine cube is 100 cm wide. Walls sit on the four edges, as tall as the box.
	const double Height = HalfExtent.Z * 2.0;
	const FVector Offsets[4] =
	{
		FVector(HalfExtent.X, 0.0, 0.0), FVector(-HalfExtent.X, 0.0, 0.0),
		FVector(0.0, HalfExtent.Y, 0.0), FVector(0.0, -HalfExtent.Y, 0.0)
	};
	for (int32 Index = 0; Index < BarrierWalls.Num() && Index < 4; ++Index)
	{
		const bool bAlongY = Index < 2;
		BarrierWalls[Index]->SetRelativeLocation(Offsets[Index]);
		BarrierWalls[Index]->SetRelativeScale3D(bAlongY
			? FVector(GolemBarrierThickness / 100.0, HalfExtent.Y * 2.0 / 100.0, Height / 100.0)
			: FVector(HalfExtent.X * 2.0 / 100.0, GolemBarrierThickness / 100.0, Height / 100.0));
	}
	if (Label != nullptr)
	{
		Label->SetRelativeLocation(FVector(0.0, 0.0, HalfExtent.Z + 60.0));
		Label->SetText(Kind == EGolemArenaVolumeKind::Guardian ? GolemText::Get(TEXT("Point.GuardianVolume"))
			: GolemText::Format(TEXT("Point.ArenaVolume"), { FString::FromInt(VolumeIndex + 1) }));
	}
}

bool AGolemArenaVolume::ContainsLocation(const FVector& Location) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(Location);
	return FMath::Abs(Local.X) <= HalfExtent.X && FMath::Abs(Local.Y) <= HalfExtent.Y;
}

FVector AGolemArenaVolume::GetXenonSpawnLocation(const int32 Index, const int32 Count) const
{
	const int32 Safe = FMath::Max(Count, 1);
	const double Along = Safe == 1 ? 0.0 : (static_cast<double>(Index) / (Safe - 1) - 0.5) * HalfExtent.X;
	const FVector Local(Along, HalfExtent.Y * 0.45, -HalfExtent.Z);
	return GetActorTransform().TransformPosition(Local);
}

FVector AGolemArenaVolume::GetPartyEntryLocation(const int32 Slot) const
{
	const FVector Local((Slot - 1) * 200.0, -HalfExtent.Y * 0.6, -HalfExtent.Z + 100.0);
	return GetActorTransform().TransformPosition(Local);
}

void AGolemArenaVolume::SetSealed(const bool bInSealed)
{
	if (!HasAuthority() || bSealed == bInSealed)
	{
		return;
	}
	bSealed = bInSealed;
	RefreshBarrier();
	ForceNetUpdate();
}

void AGolemArenaVolume::OnRep_Sealed()
{
	RefreshBarrier();
}

void AGolemArenaVolume::RefreshBarrier()
{
	for (UStaticMeshComponent* Wall : BarrierWalls)
	{
		if (Wall != nullptr)
		{
			Wall->SetVisibility(bSealed);
			Wall->SetCollisionEnabled(bSealed ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
			Wall->SetCollisionProfileName(bSealed ? FName(TEXT("BlockAll")) : FName(TEXT("NoCollision")));
		}
	}
}

AGolemArenaVolume* AGolemArenaVolume::Find(const UWorld* World, const FName InDistrictId, const EGolemArenaVolumeKind InKind,
	const int32 InVolumeIndex)
{
	if (World == nullptr)
	{
		return nullptr;
	}
	for (TActorIterator<AGolemArenaVolume> It(World); It; ++It)
	{
		if (It->DistrictId == InDistrictId && It->Kind == InKind
			&& (InKind == EGolemArenaVolumeKind::Guardian || It->VolumeIndex == InVolumeIndex))
		{
			return *It;
		}
	}
	return nullptr;
}
