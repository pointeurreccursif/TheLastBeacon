#include "BeaconVisuals.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace BeaconVis
{
	const TCHAR* ColorMat = TEXT("/Game/Beacon/Materials/M_BeaconColor.M_BeaconColor");
	const TCHAR* BeamMat = TEXT("/Game/Beacon/Materials/M_BeaconBeam.M_BeaconBeam");
	const TCHAR* WaterMat = TEXT("/Game/Beacon/Materials/M_BeaconWater.M_BeaconWater");

	UStaticMesh* GetMesh(EShape Shape)
	{
		const TCHAR* Path = TEXT("/Engine/BasicShapes/Cube.Cube");
		switch (Shape)
		{
		case EShape::Sphere: Path = TEXT("/Engine/BasicShapes/Sphere.Sphere"); break;
		case EShape::Cylinder: Path = TEXT("/Engine/BasicShapes/Cylinder.Cylinder"); break;
		case EShape::Cone: Path = TEXT("/Engine/BasicShapes/Cone.Cone"); break;
		case EShape::Plane: Path = TEXT("/Engine/BasicShapes/Plane.Plane"); break;
		default: break;
		}
		return LoadObject<UStaticMesh>(nullptr, Path);
	}

	UMaterialInterface* GetMaterial(const TCHAR* Path)
	{
		if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			return M;
		}
		return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}

	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, EShape Shape,
		const FVector& Loc, const FRotator& Rot, const FVector& Scale,
		const FLinearColor& Color, const FLinearColor& Emissive, float Roughness, bool bCastShadow)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetStaticMesh(GetMesh(Shape));
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
		C->SetRelativeLocation(Loc);
		C->SetRelativeRotation(Rot);
		C->SetRelativeScale3D(Scale);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(bCastShadow);
		C->RegisterComponent();
		Owner->AddInstanceComponent(C);

		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(GetMaterial(ColorMat), C);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetVectorParameterValue(TEXT("Emissive"), Emissive);
		MID->SetScalarParameterValue(TEXT("Roughness"), Roughness);
		C->SetMaterial(0, MID);
		return C;
	}

	UMaterialInstanceDynamic* PartMID(UStaticMeshComponent* Comp)
	{
		return Comp ? Cast<UMaterialInstanceDynamic>(Comp->GetMaterial(0)) : nullptr;
	}

	const TCHAR* LighthouseModel = TEXT("/Game/Beacon/Models/SM_Lighthouse.SM_Lighthouse");
	const TCHAR* ShipModel = TEXT("/Game/Beacon/Models/SM_Ship.SM_Ship");
	const TCHAR* CreatureModel = TEXT("/Game/Beacon/Models/SM_Creature.SM_Creature");
	const TCHAR* ReefModel = TEXT("/Game/Beacon/Models/SM_Reef.SM_Reef");

	UStaticMeshComponent* AddModel(AActor* Owner, USceneComponent* Parent, const TCHAR* Path,
		bool bByHeight, float Target, const FVector& Loc, float Yaw, bool bAlongX, bool bCastShadow, float* OutHeight)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh)
		{
			return nullptr;
		}
		const FBox B = Mesh->GetBoundingBox();
		const FVector Size = B.GetSize();
		const float Ref = bByHeight ? Size.Z : FMath::Max(Size.X, Size.Y);
		const float Scale = Ref > KINDA_SMALL_NUMBER ? Target / Ref : 1.f;
		const float ExtraYaw = (bAlongX && Size.Y > Size.X) ? 90.f : 0.f;
		const FRotator Rot(0.f, Yaw + ExtraYaw, 0.f);
		const FVector Center = B.GetCenter();
		const FVector Pivot = Rot.RotateVector(FVector(Center.X, Center.Y, B.Min.Z) * Scale);

		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetStaticMesh(Mesh);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
		C->SetRelativeLocation(Loc - Pivot);
		C->SetRelativeRotation(Rot);
		C->SetRelativeScale3D(FVector(Scale));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(bCastShadow);
		C->RegisterComponent();
		Owner->AddInstanceComponent(C);
		if (OutHeight)
		{
			*OutHeight = Size.Z * Scale;
		}
		return C;
	}
}
