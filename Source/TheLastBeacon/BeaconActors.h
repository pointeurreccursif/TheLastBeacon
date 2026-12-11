#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BeaconActors.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USpotLightComponent;
class UPointLightComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class UMaterialInstanceDynamic;

// ---------------------------------------------------------------------------
// The lighthouse: island + striped tower + rotating beam (spot light + beam cone)
// ---------------------------------------------------------------------------
UCLASS()
class ALighthouse : public AActor
{
	GENERATED_BODY()
public:
	ALighthouse();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> BeamPivot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> BeamTilt;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpotLightComponent> Spot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> LampGlow;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BeamMesh;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BeamCore;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BeamMID;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BeamCoreMID;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LampMID;

	float Yaw = 90.f;
	float RotSpeed = 40.f;
	float HalfAngle = 12.f;
	float Range = 4600.f;
	float LampZ = 640.f;
	bool bFrozen = false;
	float Power = 1.f;       // visual intensity factor (flicker / forced extinction)
	float FreezePulse = 0.f; // flash when the beam locks

	void SetFrozen(bool bInFrozen);
	bool IsInBeam(const FVector& P, float Pad = 0.f) const;
	FVector BeamDir() const { return FRotator(0.f, Yaw, 0.f).Vector(); }
	void ApplyBeamShape();
};

// ---------------------------------------------------------------------------
// A ship trying to reach the harbour
// ---------------------------------------------------------------------------
UENUM()
enum class EShipState : uint8 { Sailing, Docked, Sunk };

UCLASS()
class AShip : public AActor
{
	GENERATED_BODY()
public:
	AShip();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Lantern;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SailMID;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LampMID;

	EShipState State = EShipState::Sailing;
	FVector Vel = FVector::ZeroVector;
	float StateTime = 0.f;
	float Age = 0.f;
	float Seed = 0.f;
	bool bLit = false;
	float LitGlow = 0.f;
	bool bDanger = false;
	FLinearColor SailColor = FLinearColor(0.85f, 0.8f, 0.7f);

	void Sink();
	void Dock();
};

// ---------------------------------------------------------------------------
// A reef: dark rocks, revealed (foam ring) once the beam touched them
// ---------------------------------------------------------------------------
UCLASS()
class AReef : public AActor
{
	GENERATED_BODY()
public:
	AReef();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FoamMID;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Foam;

	float Radius = 180.f;
	float Known = 0.f;   // seconds left during which ships "know" this reef
	int32 Seed = 0;
};

// ---------------------------------------------------------------------------
// A Lovecraftian creature hunting ships, repelled by sustained light
// ---------------------------------------------------------------------------
UENUM()
enum class ECreatureState : uint8 { Hunting, Fleeing, Submerged };

UCLASS()
class ACreature : public AActor
{
	GENERATED_BODY()
public:
	ACreature();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Body;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Tentacles;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> EyeMID;

	ECreatureState State = ECreatureState::Submerged;
	float StateTime = 0.f;
	float Exposure = 0.f;
	float Age = 0.f;
	float Emerge = 0.f; // 0 = under water, 1 = surfaced
};

// ---------------------------------------------------------------------------
// Static scenery (water, coast, harbour) + night lighting / fog / post process
// ---------------------------------------------------------------------------
UCLASS()
class ABeaconWorld : public AActor
{
	GENERATED_BODY()
public:
	ABeaconWorld();
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UDirectionalLightComponent> Moon;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPostProcessComponent> Post;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WaterMID;

	FVector HarborPos = FVector(-3150.f, 0.f, 0.f);

	void SetAtmosphere(float MoonLux, float FogDensity, const FLinearColor& FogColor);
};
