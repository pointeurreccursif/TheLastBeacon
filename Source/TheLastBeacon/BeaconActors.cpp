#include "BeaconActors.h"

#include "BeaconVisuals.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

using namespace BeaconVis;

namespace
{
	const FLinearColor RockColor(0.045f, 0.043f, 0.042f);
	const FLinearColor TowerWhite(0.78f, 0.75f, 0.68f);
	const FLinearColor TowerRed(0.42f, 0.035f, 0.025f);
	const FLinearColor WarmLight(1.0f, 0.72f, 0.38f);

	// Yaw correction for the imported ship model (its bow must face +X); overridable with -shipyaw=
	float ShipYawFix()
	{
		float Yaw = 0.f;
		FParse::Value(FCommandLine::Get(), TEXT("shipyaw="), Yaw);
		return Yaw;
	}
}

// ===========================================================================
// ALighthouse
// ===========================================================================
ALighthouse::ALighthouse()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	BeamPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BeamPivot"));
	BeamPivot->SetupAttachment(Root);
	BeamPivot->SetRelativeLocation(FVector(0.f, 0.f, LampZ));

	BeamTilt = CreateDefaultSubobject<USceneComponent>(TEXT("BeamTilt"));
	BeamTilt->SetupAttachment(BeamPivot);

	Spot = CreateDefaultSubobject<USpotLightComponent>(TEXT("Spot"));
	Spot->SetupAttachment(BeamTilt);
	Spot->SetMobility(EComponentMobility::Movable);
	Spot->IntensityUnits = ELightUnits::Candelas;
	Spot->Intensity = 120000.f;
	Spot->LightColor = FColor(255, 226, 170);
	Spot->AttenuationRadius = 6500.f;
	Spot->VolumetricScatteringIntensity = 6.f;
	Spot->bUseInverseSquaredFalloff = true;
	Spot->CastShadows = true;

	LampGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("LampGlow"));
	LampGlow->SetupAttachment(Root);
	LampGlow->SetMobility(EComponentMobility::Movable);
	LampGlow->SetRelativeLocation(FVector(0.f, 0.f, LampZ + 20.f));
	LampGlow->IntensityUnits = ELightUnits::Candelas;
	LampGlow->Intensity = 900.f;
	LampGlow->LightColor = FColor(255, 200, 130);
	LampGlow->AttenuationRadius = 1400.f;
	LampGlow->CastShadows = false;
}

void ALighthouse::BeginPlay()
{
	Super::BeginPlay();

	// Island
	AddPart(this, Root, EShape::Cylinder, FVector(0, 0, -10), FRotator::ZeroRotator, FVector(10.f, 10.f, 0.7f), RockColor, FLinearColor::Black, 0.9f);
	AddPart(this, Root, EShape::Cylinder, FVector(0, 0, 22), FRotator::ZeroRotator, FVector(8.2f, 8.2f, 0.12f), FLinearColor(0.025f, 0.04f, 0.022f), FLinearColor::Black, 0.95f);
	for (int32 i = 0; i < 14; ++i)
	{
		const float A = i * 360.f / 14.f + (i % 3) * 7.f;
		const FVector P = FRotator(0, A, 0).Vector() * (440.f + (i % 4) * 35.f);
		AddPart(this, Root, EShape::Sphere, FVector(P.X, P.Y, 8.f), FRotator(i * 13.f, A, i * 7.f),
			FVector(1.6f + (i % 3) * 0.5f, 1.2f + (i % 2) * 0.4f, 0.7f + (i % 3) * 0.2f), RockColor, FLinearColor::Black, 0.9f);
	}

	// Meshy model when imported: replaces the primitive tower
	float ModelH = 0.f;
	if (AddModel(this, Root, LighthouseModel, true, 1150.f, FVector(0, 0, 18), 200.f, false, true, &ModelH))
	{
		LampZ = ModelH * 0.8f;
		BeamPivot->SetRelativeLocation(FVector(0.f, 0.f, LampZ));
		LampGlow->SetRelativeLocation(FVector(0.f, 0.f, LampZ + 20.f));
		Spot->SetCastShadows(false); // the lantern glass would block it
		UStaticMeshComponent* Glow = AddPart(this, Root, EShape::Sphere, FVector(0, 0, LampZ), FRotator::ZeroRotator, FVector(0.9f),
			FLinearColor(0.9f, 0.8f, 0.5f), WarmLight * 30.f, 0.2f, false);
		LampMID = PartMID(Glow);
		BeamMesh = AddPart(this, BeamTilt, EShape::Cone, FVector::ZeroVector, FRotator(90.f, 0.f, 0.f), FVector(1.f), FLinearColor::White, FLinearColor::Black, 0.5f, false);
		BeamCore = AddPart(this, BeamTilt, EShape::Cone, FVector::ZeroVector, FRotator(90.f, 0.f, 0.f), FVector(1.f), FLinearColor::White, FLinearColor::Black, 0.5f, false);
		BeamMID = UMaterialInstanceDynamic::Create(GetMaterial(BeamMat), BeamMesh);
		BeamCoreMID = UMaterialInstanceDynamic::Create(GetMaterial(BeamMat), BeamCore);
		BeamMesh->SetMaterial(0, BeamMID);
		BeamCore->SetMaterial(0, BeamCoreMID);
		ApplyBeamShape();
		return;
	}

	// Keeper's cottage
	AddPart(this, Root, EShape::Cube, FVector(-180, -260, 75), FRotator(0, 20, 0), FVector(1.9f, 1.3f, 1.0f), FLinearColor(0.55f, 0.53f, 0.5f));
	AddPart(this, Root, EShape::Cube, FVector(-180, -260, 140), FRotator(0, 20, 45), FVector(2.0f, 0.95f, 0.95f), FLinearColor(0.12f, 0.03f, 0.02f));
	AddPart(this, Root, EShape::Cube, FVector(-95, -230, 80), FRotator(0, 20, 0), FVector(0.05f, 0.3f, 0.3f), FLinearColor::Black, WarmLight * 6.f);

	// Tower
	AddPart(this, Root, EShape::Cylinder, FVector(0, 0, 60), FRotator::ZeroRotator, FVector(2.7f, 2.7f, 0.6f), FLinearColor(0.3f, 0.29f, 0.27f));
	for (int32 i = 0; i < 6; ++i)
	{
		const float R = FMath::Lerp(1.95f, 1.4f, i / 5.f);
		AddPart(this, Root, EShape::Cylinder, FVector(0, 0, 130.f + 80.f * i), FRotator::ZeroRotator, FVector(R, R, 0.8f),
			(i % 2 == 0) ? TowerWhite : TowerRed, FLinearColor::Black, 0.55f);
	}
	AddPart(this, Root, EShape::Cylinder, FVector(0, 0, 580), FRotator::ZeroRotator, FVector(2.0f, 2.0f, 0.1f), FLinearColor(0.04f, 0.04f, 0.04f), FLinearColor::Black, 0.4f, false);
	UStaticMeshComponent* Lamp = AddPart(this, Root, EShape::Cylinder, FVector(0, 0, LampZ), FRotator::ZeroRotator, FVector(1.15f, 1.15f, 0.7f),
		FLinearColor(0.9f, 0.8f, 0.5f), WarmLight * 30.f, 0.2f, false);
	LampMID = PartMID(Lamp);
	AddPart(this, Root, EShape::Cone, FVector(0, 0, LampZ + 75.f), FRotator::ZeroRotator, FVector(1.5f, 1.5f, 0.6f), FLinearColor(0.2f, 0.02f, 0.015f), FLinearColor::Black, 0.5f, false);
	AddPart(this, Root, EShape::Sphere, FVector(0, 0, LampZ + 112.f), FRotator::ZeroRotator, FVector(0.2f), FLinearColor(0.1f, 0.08f, 0.05f), FLinearColor::Black, 0.3f, false);

	// Beam volumes (additive cones, no shadows)
	BeamMesh = AddPart(this, BeamTilt, EShape::Cone, FVector::ZeroVector, FRotator(90.f, 0.f, 0.f), FVector(1.f), FLinearColor::White, FLinearColor::Black, 0.5f, false);
	BeamCore = AddPart(this, BeamTilt, EShape::Cone, FVector::ZeroVector, FRotator(90.f, 0.f, 0.f), FVector(1.f), FLinearColor::White, FLinearColor::Black, 0.5f, false);
	BeamMID = UMaterialInstanceDynamic::Create(GetMaterial(BeamMat), BeamMesh);
	BeamCoreMID = UMaterialInstanceDynamic::Create(GetMaterial(BeamMat), BeamCore);
	BeamMesh->SetMaterial(0, BeamMID);
	BeamCore->SetMaterial(0, BeamCoreMID);

	ApplyBeamShape();
}

void ALighthouse::ApplyBeamShape()
{
	const float Tilt = -FMath::RadiansToDegrees(FMath::Atan2(LampZ, Range * 0.55f));
	BeamTilt->SetRelativeRotation(FRotator(Tilt, 0.f, 0.f));

	Spot->SetOuterConeAngle(HalfAngle + 1.5f);
	Spot->SetInnerConeAngle(HalfAngle * 0.55f);
	Spot->SetAttenuationRadius(Range + 1600.f);

	const float L = Range;
	const float R = L * FMath::Tan(FMath::DegreesToRadians(HalfAngle));
	BeamMesh->SetRelativeLocation(FVector(L * 0.5f, 0.f, 0.f));
	BeamMesh->SetRelativeScale3D(FVector(R / 50.f * 0.35f, R / 50.f, L / 100.f));
	const float L2 = L * 0.55f;
	const float R2 = L2 * FMath::Tan(FMath::DegreesToRadians(HalfAngle * 0.45f));
	BeamCore->SetRelativeLocation(FVector(L2 * 0.5f, 0.f, 0.f));
	BeamCore->SetRelativeScale3D(FVector(R2 / 50.f * 0.4f, R2 / 50.f, L2 / 100.f));
}

void ALighthouse::SetFrozen(bool bInFrozen)
{
	if (bInFrozen && !bFrozen)
	{
		FreezePulse = 1.f;
	}
	bFrozen = bInFrozen;
}

bool ALighthouse::IsInBeam(const FVector& P, float Pad) const
{
	if (Power < 0.2f)
	{
		return false;
	}
	FVector D = P - GetActorLocation();
	D.Z = 0.f;
	const float Dist = D.Size();
	if (Dist < 1.f || Dist > Range + Pad)
	{
		return false;
	}
	const float Cos = FVector::DotProduct(D / Dist, BeamDir());
	const float Ang = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Cos, -1.f, 1.f)));
	const float Extra = FMath::RadiansToDegrees(FMath::Atan2(Pad, Dist));
	return Ang <= HalfAngle + Extra;
}

void ALighthouse::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bFrozen)
	{
		Yaw = FMath::Fmod(Yaw + RotSpeed * DeltaSeconds, 360.f);
	}
	BeamPivot->SetRelativeRotation(FRotator(0.f, Yaw, 0.f));

	FreezePulse = FMath::Max(0.f, FreezePulse - DeltaSeconds * 2.5f);
	const float Boost = (bFrozen ? 1.45f : 1.f) + FreezePulse * 0.8f;
	const float K = Power * Boost;

	Spot->SetIntensity(120000.f * K);
	LampGlow->SetIntensity(900.f * (0.3f + 0.7f * Power));
	if (BeamMID)
	{
		BeamMID->SetScalarParameterValue(TEXT("Intensity"), 0.16f * K);
		BeamCoreMID->SetScalarParameterValue(TEXT("Intensity"), 0.3f * K);
		const FLinearColor C = bFrozen ? FLinearColor(1.f, 0.93f, 0.75f) : FLinearColor(1.f, 0.82f, 0.55f);
		BeamMID->SetVectorParameterValue(TEXT("Color"), C);
		BeamCoreMID->SetVectorParameterValue(TEXT("Color"), C);
	}
	if (LampMID)
	{
		LampMID->SetVectorParameterValue(TEXT("Emissive"), WarmLight * (4.f + 30.f * Power));
	}
}

// ===========================================================================
// AShip
// ===========================================================================
AShip::AShip()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);

	Lantern = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lantern"));
	Lantern->SetupAttachment(Body);
	Lantern->SetMobility(EComponentMobility::Movable);
	Lantern->SetRelativeLocation(FVector(-70.f, 0.f, 120.f));
	Lantern->IntensityUnits = ELightUnits::Candelas;
	Lantern->Intensity = 60.f;
	Lantern->LightColor = FColor(255, 170, 90);
	Lantern->AttenuationRadius = 420.f;
	Lantern->CastShadows = false;
}

void AShip::BeginPlay()
{
	Super::BeginPlay();
	Seed = FMath::FRandRange(0.f, 100.f);

	if (AddModel(this, Body, ShipModel, false, 520.f, FVector(0, 0, -12), ShipYawFix(), true))
	{
		UStaticMeshComponent* Lamp = AddPart(this, Body, EShape::Sphere, FVector(-110, 0, 150), FRotator::ZeroRotator, FVector(0.18f), FLinearColor::Black, WarmLight * 40.f, 0.3f, false);
		LampMID = PartMID(Lamp);
		Lantern->SetRelativeLocation(FVector(-110.f, 0.f, 170.f));
		return;
	}

	const FLinearColor Wood(0.11f, 0.055f, 0.028f);
	const FLinearColor Deck(0.22f, 0.13f, 0.07f);
	AddPart(this, Body, EShape::Cube, FVector(0, 0, 18), FRotator::ZeroRotator, FVector(2.4f, 0.85f, 0.42f), Wood, FLinearColor::Black, 0.8f);
	AddPart(this, Body, EShape::Cube, FVector(118, 0, 18), FRotator(0, 45, 0), FVector(0.6f, 0.6f, 0.42f), Wood, FLinearColor::Black, 0.8f);
	AddPart(this, Body, EShape::Cube, FVector(0, 0, 40), FRotator::ZeroRotator, FVector(2.25f, 0.72f, 0.06f), Deck);
	AddPart(this, Body, EShape::Cube, FVector(-75, 0, 68), FRotator::ZeroRotator, FVector(0.65f, 0.6f, 0.5f), FLinearColor(0.3f, 0.25f, 0.2f));
	UStaticMeshComponent* Lamp = AddPart(this, Body, EShape::Sphere, FVector(-75, 0, 100), FRotator::ZeroRotator, FVector(0.16f), FLinearColor::Black, WarmLight * 40.f, 0.3f, false);
	LampMID = PartMID(Lamp);
	AddPart(this, Body, EShape::Cylinder, FVector(15, 0, 150), FRotator::ZeroRotator, FVector(0.07f, 0.07f, 2.3f), Wood);
	UStaticMeshComponent* Sail = AddPart(this, Body, EShape::Cube, FVector(15, 0, 170), FRotator::ZeroRotator, FVector(0.05f, 1.3f, 1.35f), SailColor, FLinearColor::Black, 0.9f);
	SailMID = PartMID(Sail);
	AddPart(this, Body, EShape::Cube, FVector(105, 0, 120), FRotator(-35, 0, 0), FVector(0.04f, 0.02f, 1.4f), Wood);
}

void AShip::Sink()
{
	if (State == EShipState::Sailing)
	{
		State = EShipState::Sunk;
		StateTime = 0.f;
	}
}

void AShip::Dock()
{
	if (State == EShipState::Sailing)
	{
		State = EShipState::Docked;
		StateTime = 0.f;
	}
}

void AShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	StateTime += DeltaSeconds;

	LitGlow = FMath::FInterpTo(LitGlow, bLit ? 1.f : 0.f, DeltaSeconds, 6.f);
	if (SailMID)
	{
		SailMID->SetVectorParameterValue(TEXT("Emissive"), FLinearColor(1.f, 0.85f, 0.6f) * (LitGlow * 0.35f));
	}

	const float Bob = FMath::Sin(Age * 1.8f + Seed) * 5.f;
	const float Roll = FMath::Sin(Age * 1.3f + Seed * 2.f) * 4.f;

	if (State == EShipState::Sailing)
	{
		SetActorLocation(GetActorLocation() + Vel * DeltaSeconds);
		if (Vel.SizeSquared2D() > 25.f)
		{
			const float TargetYaw = Vel.Rotation().Yaw;
			const FRotator Cur = GetActorRotation();
			SetActorRotation(FRotator(0.f, FMath::FixedTurn(Cur.Yaw, TargetYaw, 90.f * DeltaSeconds), 0.f));
		}
		Body->SetRelativeLocationAndRotation(FVector(0, 0, Bob), FRotator(Bob * 0.4f, 0.f, Roll));
	}
	else if (State == EShipState::Sunk)
	{
		const float T = FMath::Clamp(StateTime / 3.f, 0.f, 1.f);
		Body->SetRelativeLocationAndRotation(FVector(0, 0, -260.f * T * T), FRotator(-25.f * T, 0.f, 70.f * T));
		Lantern->SetIntensity(60.f * (1.f - T));
		if (LampMID)
		{
			LampMID->SetVectorParameterValue(TEXT("Emissive"), WarmLight * 40.f * (1.f - T));
		}
		if (StateTime > 3.5f)
		{
			Destroy();
		}
	}
	else // Docked
	{
		SetActorLocation(GetActorLocation() + Vel * DeltaSeconds * FMath::Max(0.f, 1.f - StateTime));
		Body->SetRelativeLocationAndRotation(FVector(0, 0, Bob * 0.5f), FRotator(0.f, 0.f, Roll * 0.5f));
		if (StateTime > 2.5f)
		{
			Destroy();
		}
	}
}

// ===========================================================================
// AReef
// ===========================================================================
AReef::AReef()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

void AReef::BeginPlay()
{
	Super::BeginPlay();
	FRandomStream R(Seed);
	const bool bModel = AddModel(this, Root, ReefModel, false, Radius * 2.3f, FVector(0, 0, -25.f), R.FRandRange(0.f, 360.f)) != nullptr;
	const int32 Rocks = bModel ? 0 : 4 + R.RandRange(0, 3);
	for (int32 i = 0; i < Rocks; ++i)
	{
		const FVector Off = FRotator(0, R.FRandRange(0, 360), 0).Vector() * R.FRandRange(0.f, Radius * 0.55f);
		const float S = R.FRandRange(0.7f, 1.6f) * Radius / 160.f;
		AddPart(this, Root, EShape::Sphere, FVector(Off.X, Off.Y, R.FRandRange(-15.f, 10.f)), FRotator(R.FRandRange(-20, 20), R.FRandRange(0, 360), R.FRandRange(-20, 20)),
			FVector(S * R.FRandRange(0.9f, 1.5f), S, S * R.FRandRange(0.45f, 0.8f)), RockColor, FLinearColor::Black, 0.85f);
	}
	// Foam specks around the rocks: invisible in the dark, glow once the reef is revealed
	Foam = nullptr;
	for (int32 i = 0; i < 12; ++i)
	{
		const FVector Off = FRotator(0, i * 30.f + R.FRandRange(-10, 10), 0).Vector() * Radius * R.FRandRange(0.85f, 1.1f);
		UStaticMeshComponent* F = AddPart(this, Root, EShape::Sphere, FVector(Off.X, Off.Y, 1.f), FRotator(0, R.FRandRange(0, 360), 0),
			FVector(R.FRandRange(0.5f, 0.9f), R.FRandRange(0.25f, 0.4f), 0.03f), FLinearColor(0.02f, 0.03f, 0.035f), FLinearColor::Black, 0.6f, false);
		if (!FoamMID)
		{
			FoamMID = PartMID(F);
			Foam = F;
		}
		else
		{
			F->SetMaterial(0, FoamMID);
		}
	}
}

void AReef::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Known = FMath::Max(0.f, Known - DeltaSeconds);
	if (FoamMID)
	{
		const float K = FMath::Clamp(Known / 2.f, 0.f, 1.f);
		const float Pulse = 0.75f + 0.25f * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.f);
		FoamMID->SetVectorParameterValue(TEXT("Emissive"), FLinearColor(0.5f, 0.75f, 0.85f) * (K * Pulse * 1.6f));
	}
}

// ===========================================================================
// ACreature
// ===========================================================================
ACreature::ACreature()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
}

void ACreature::BeginPlay()
{
	Super::BeginPlay();
	if (AddModel(this, Body, CreatureModel, false, 620.f, FVector(0, 0, -60.f), 0.f, false))
	{
		UPointLightComponent* Glow = NewObject<UPointLightComponent>(this);
		Glow->SetupAttachment(Body);
		Glow->SetMobility(EComponentMobility::Movable);
		Glow->SetRelativeLocation(FVector(0.f, 0.f, 160.f));
		Glow->SetIntensityUnits(ELightUnits::Candelas);
		Glow->SetIntensity(90.f);
		Glow->SetLightColor(FLinearColor(0.5f, 1.f, 0.3f));
		Glow->SetAttenuationRadius(500.f);
		Glow->SetCastShadows(false);
		Glow->RegisterComponent();
		AddInstanceComponent(Glow);
		return;
	}

	const FLinearColor Skin(0.025f, 0.04f, 0.035f);
	AddPart(this, Body, EShape::Sphere, FVector(0, 0, 10), FRotator::ZeroRotator, FVector(2.1f, 1.9f, 1.1f), Skin, FLinearColor::Black, 0.25f);
	AddPart(this, Body, EShape::Sphere, FVector(60, 0, 35), FRotator::ZeroRotator, FVector(1.1f, 1.2f, 0.8f), Skin, FLinearColor::Black, 0.25f);
	UStaticMeshComponent* EyeA = AddPart(this, Body, EShape::Sphere, FVector(105, 32, 50), FRotator::ZeroRotator, FVector(0.22f), FLinearColor::Black, FLinearColor(0.6f, 1.f, 0.2f) * 25.f, 0.2f, false);
	EyeMID = PartMID(EyeA);
	UStaticMeshComponent* EyeB = AddPart(this, Body, EShape::Sphere, FVector(105, -32, 50), FRotator::ZeroRotator, FVector(0.22f), FLinearColor::Black, FLinearColor::Black, 0.2f, false);
	EyeB->SetMaterial(0, EyeMID);

	for (int32 i = 0; i < 7; ++i)
	{
		USceneComponent* T = NewObject<USceneComponent>(this);
		T->SetupAttachment(Body);
		const float A = i * 360.f / 7.f;
		const FVector P = FRotator(0, A, 0).Vector() * 95.f;
		T->SetRelativeLocation(FVector(P.X, P.Y, 0.f));
		T->SetRelativeRotation(FRotator(0.f, A, 0.f));
		T->RegisterComponent();
		AddInstanceComponent(T);
		for (int32 s = 0; s < 3; ++s)
		{
			const float Sc = 0.32f - s * 0.08f;
			AddPart(this, T, EShape::Cylinder, FVector(40.f + s * 55.f, 0.f, 25.f + s * 22.f), FRotator(-60.f + s * 15.f, 0.f, 0.f), FVector(Sc, Sc, 0.75f),
				FLinearColor(0.035f, 0.03f, 0.045f), FLinearColor(0.15f, 0.f, 0.25f) * (s == 2 ? 2.f : 0.f), 0.3f);
		}
		Tentacles.Add(T);
	}
}

void ACreature::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	StateTime += DeltaSeconds;

	const float Target = (State == ECreatureState::Submerged) ? 0.f : 1.f;
	Emerge = FMath::FInterpTo(Emerge, Target, DeltaSeconds, 1.5f);
	const float Shake = Exposure > 0.05f ? FMath::Sin(Age * 60.f) * 6.f * Exposure : 0.f;
	Body->SetRelativeLocation(FVector(0.f, Shake, FMath::Lerp(-240.f, -20.f, Emerge) + FMath::Sin(Age * 1.4f) * 8.f));

	for (int32 i = 0; i < Tentacles.Num(); ++i)
	{
		const float A = i * 360.f / Tentacles.Num();
		const float Wave = FMath::Sin(Age * 2.2f + i * 0.9f) * 18.f;
		const float Flail = State == ECreatureState::Fleeing ? FMath::Sin(Age * 14.f + i) * 25.f : 0.f;
		Tentacles[i]->SetRelativeRotation(FRotator(Wave + Flail, A + FMath::Sin(Age * 1.3f + i) * 10.f, 0.f));
	}
	if (EyeMID)
	{
		const FLinearColor Eye = State == ECreatureState::Fleeing ? FLinearColor(1.f, 0.2f, 0.1f) : FLinearColor(0.6f, 1.f, 0.2f);
		EyeMID->SetVectorParameterValue(TEXT("Emissive"), Eye * (25.f * Emerge));
	}
}

// ===========================================================================
// ABeaconWorld
// ===========================================================================
ABeaconWorld::ABeaconWorld()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	Moon->SetupAttachment(Root);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetRelativeRotation(FRotator(-38.f, 140.f, 0.f));
	Moon->Intensity = 0.6f;
	Moon->LightColor = FColor(150, 175, 255);
	Moon->bAtmosphereSunLight = false;
	Moon->VolumetricScatteringIntensity = 0.3f;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(Root);
	Fog->FogDensity = 0.004f;
	Fog->FogHeightFalloff = 0.004f;
	Fog->bEnableVolumetricFog = true;
	Fog->VolumetricFogScatteringDistribution = 0.6f;
	Fog->VolumetricFogExtinctionScale = 1.f;
	Fog->VolumetricFogDistance = 16000.f;

	Post = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Post"));
	Post->SetupAttachment(Root);
	Post->bUnbound = true;
	FPostProcessSettings& S = Post->Settings;
	S.bOverride_AutoExposureMethod = true;
	S.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	S.bOverride_AutoExposureBias = true;
	S.AutoExposureBias = 1.6f;
	S.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	S.AutoExposureApplyPhysicalCameraExposure = 0;
	S.bOverride_BloomIntensity = true;
	S.BloomIntensity = 1.1f;
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = 0.75f;
	S.bOverride_FilmGrainIntensity = true;
	S.FilmGrainIntensity = 0.12f;
	S.bOverride_ColorSaturation = true;
	S.ColorSaturation = FVector4(0.85f, 0.92f, 1.0f, 1.f);
	S.bOverride_ColorGain = true;
	S.ColorGain = FVector4(0.92f, 0.98f, 1.08f, 1.f);
}

void ABeaconWorld::BeginPlay()
{
	Super::BeginPlay();

	// Sea
	UStaticMeshComponent* Water = AddPart(this, Root, EShape::Plane, FVector(0, 0, 0), FRotator::ZeroRotator, FVector(420.f, 420.f, 1.f),
		FLinearColor(0.004f, 0.012f, 0.018f), FLinearColor::Black, 0.1f, false);
	WaterMID = UMaterialInstanceDynamic::Create(GetMaterial(WaterMat), Water);
	Water->SetMaterial(0, WaterMID);

	// Coast (bottom of the screen) with the harbour
	const FLinearColor Land(0.03f, 0.035f, 0.025f);
	const FLinearColor Sand(0.12f, 0.1f, 0.075f);
	const FLinearColor Wood(0.12f, 0.07f, 0.035f);
	AddPart(this, Root, EShape::Cube, FVector(-5200, 0, -60), FRotator::ZeroRotator, FVector(36.f, 160.f, 2.2f), Land, FLinearColor::Black, 0.95f);
	AddPart(this, Root, EShape::Cube, FVector(-3420, 0, -20), FRotator::ZeroRotator, FVector(1.8f, 160.f, 0.5f), Sand, FLinearColor::Black, 0.95f);
	// Side headlands enclosing the bay
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		AddPart(this, Root, EShape::Sphere, FVector(-2600, Side * 6200.f, -80), FRotator(0, Side * 20.f, 0), FVector(30.f, 18.f, 3.f), Land, FLinearColor::Black, 0.95f);
		AddPart(this, Root, EShape::Sphere, FVector(-900, Side * 6900.f, -120), FRotator(0, Side * -15.f, 0), FVector(26.f, 14.f, 3.2f), RockColor, FLinearColor::Black, 0.9f);
	}

	// Piers
	AddPart(this, Root, EShape::Cube, FVector(-3050, 0, 20), FRotator::ZeroRotator, FVector(7.5f, 1.4f, 0.18f), Wood);
	AddPart(this, Root, EShape::Cube, FVector(-3200, 520, 20), FRotator::ZeroRotator, FVector(4.f, 1.0f, 0.18f), Wood);
	AddPart(this, Root, EShape::Cube, FVector(-3200, -520, 20), FRotator::ZeroRotator, FVector(4.f, 1.0f, 0.18f), Wood);
	for (int32 i = 0; i < 6; ++i)
	{
		const float X = -3350.f + i * 120.f;
		AddPart(this, Root, EShape::Cylinder, FVector(X, 75, 0), FRotator::ZeroRotator, FVector(0.18f, 0.18f, 0.7f), Wood);
		AddPart(this, Root, EShape::Cylinder, FVector(X, -75, 0), FRotator::ZeroRotator, FVector(0.18f, 0.18f, 0.7f), Wood);
	}
	// Harbour lamps
	const FVector LampSpots[] = { FVector(-2700, 0, 90), FVector(-3020, 520, 90), FVector(-3020, -520, 90) };
	for (const FVector& L : LampSpots)
	{
		AddPart(this, Root, EShape::Cylinder, FVector(L.X, L.Y, 50), FRotator::ZeroRotator, FVector(0.08f, 0.08f, 0.9f), FLinearColor(0.05f, 0.05f, 0.05f));
		AddPart(this, Root, EShape::Sphere, L + FVector(0, 0, 15), FRotator::ZeroRotator, FVector(0.22f), FLinearColor::Black, WarmLight * 50.f, 0.3f, false);
		UPointLightComponent* PL = NewObject<UPointLightComponent>(this);
		PL->SetupAttachment(Root);
		PL->SetMobility(EComponentMobility::Movable);
		PL->SetRelativeLocation(L + FVector(0, 0, 30));
		PL->SetIntensityUnits(ELightUnits::Candelas);
		PL->SetIntensity(180.f);
		PL->SetLightColor(FLinearColor(1.f, 0.62f, 0.3f));
		PL->SetAttenuationRadius(900.f);
		PL->SetCastShadows(false);
		PL->RegisterComponent();
		AddInstanceComponent(PL);
	}
	// Village houses on the coast
	FRandomStream R(7);
	for (int32 i = 0; i < 16; ++i)
	{
		const float Y = -3800.f + i * 500.f + R.FRandRange(-120.f, 120.f);
		if (FMath::Abs(Y) < 350.f)
		{
			continue;
		}
		const float X = -3800.f - R.FRandRange(0.f, 700.f);
		const float W = R.FRandRange(1.4f, 2.2f);
		const FLinearColor Wall = FLinearColor::LerpUsingHSV(FLinearColor(0.25f, 0.22f, 0.2f), FLinearColor(0.18f, 0.2f, 0.24f), R.FRand());
		AddPart(this, Root, EShape::Cube, FVector(X, Y, 80), FRotator(0, R.FRandRange(-8, 8), 0), FVector(1.3f, W, 1.1f), Wall);
		AddPart(this, Root, EShape::Cube, FVector(X, Y, 150), FRotator(0, 90.f + R.FRandRange(-8, 8), 45), FVector(W * 1.05f, 0.95f, 0.95f), FLinearColor(0.1f, 0.03f, 0.025f));
		if (R.FRand() > 0.35f)
		{
			AddPart(this, Root, EShape::Cube, FVector(X + 66.f, Y, 85), FRotator::ZeroRotator, FVector(0.05f, 0.28f, 0.3f), FLinearColor::Black, WarmLight * 8.f, 0.5f, false);
		}
	}
}

void ABeaconWorld::SetAtmosphere(float MoonLux, float FogDensity, const FLinearColor& FogColor)
{
	Moon->SetIntensity(MoonLux);
	Fog->SetFogDensity(FogDensity);
	Fog->SetFogInscatteringColor(FogColor);
}
