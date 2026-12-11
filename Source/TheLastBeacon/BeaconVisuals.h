#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

// Small helpers that build the demo's procedural 3D models out of engine primitives
// and the project's parameterised materials (created by Scripts/setup_level.py).
namespace BeaconVis
{
	enum class EShape : uint8 { Cube, Sphere, Cylinder, Cone, Plane };

	UStaticMesh* GetMesh(EShape Shape);
	UMaterialInterface* GetMaterial(const TCHAR* Path);

	// Material paths (fall back to the engine's basic shape material when missing)
	extern const TCHAR* ColorMat;
	extern const TCHAR* BeamMat;
	extern const TCHAR* WaterMat;

	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, EShape Shape,
		const FVector& Loc, const FRotator& Rot, const FVector& Scale,
		const FLinearColor& Color, const FLinearColor& Emissive = FLinearColor::Black,
		float Roughness = 0.75f, bool bCastShadow = true);

	UMaterialInstanceDynamic* PartMID(UStaticMeshComponent* Comp);

	// Meshy-generated models imported by Scripts/import_models.py
	extern const TCHAR* LighthouseModel;
	extern const TCHAR* ShipModel;
	extern const TCHAR* CreatureModel;
	extern const TCHAR* ReefModel;

	// Adds an imported model if it exists (nullptr otherwise), scaled so that its height
	// (bByHeight) or its largest horizontal size equals Target, centred on Loc with its base at Loc.Z.
	// bAlongX rotates the mesh so its longest horizontal axis points along +X.
	UStaticMeshComponent* AddModel(AActor* Owner, USceneComponent* Parent, const TCHAR* Path,
		bool bByHeight, float Target, const FVector& Loc, float Yaw = 0.f, bool bAlongX = false,
		bool bCastShadow = true, float* OutHeight = nullptr);
}
