#include "BeaconGameMode.h"

#include "BeaconActors.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
	const TArray<FNightConfig>& NightTable()
	{
		static const TArray<FNightConfig> T = {
			{ 5, 11.f, 0.00f,   0.f, 0.0030f, 0, 40.f,  7, TEXT("Nuit 1 — Le dernier gardien"), TEXT("Maintenez le bouton pour figer le faisceau sur un navire.") },
			{ 7,  9.5f, 0.45f, 90.f, 0.0030f, 0, 40.f,  9, TEXT("Nuit 2 — Le vent se lève"),     TEXT("Nouvelle contrainte : le vent fait dériver les navires laissés dans le noir.") },
			{ 8,  9.f, 0.50f, -90.f, 0.0200f, 0, 40.f, 10, TEXT("Nuit 3 — Le brouillard"),       TEXT("Nouvelle contrainte : un brouillard épais cache les récifs.") },
			{ 9,  8.5f, 0.50f, 90.f, 0.0150f, 3, 40.f, 10, TEXT("Nuit 4 — Quelque chose remue"), TEXT("Nouvelle contrainte : des créatures chassent les navires. Figez la lumière sur elles.") },
			{ 11, 7.f, 0.60f, -60.f, 0.0180f, 4, 56.f, 11, TEXT("Nuit 5 — La tempête"),          TEXT("Nouvelle contrainte : la tempête accélère la rotation du phare.") },
		};
		return T;
	}

	constexpr float OilDrain = 16.f;
	constexpr float OilRegen = 5.f;
	constexpr float OilPerShip = 25.f;
	constexpr float OilUnlockFrac = 0.35f;
	constexpr float IslandRadius = 520.f;
	const FLinearColor Gold(1.f, 0.78f, 0.35f);
	const FLinearColor Danger(1.f, 0.25f, 0.18f);
	const FLinearColor Pale(0.75f, 0.85f, 0.95f);
}

// ===========================================================================
// Game mode
// ===========================================================================
ABeaconGameMode::ABeaconGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = false;
	DefaultPawnClass = ABeaconPawn::StaticClass();
	HUDClass = ABeaconHUD::StaticClass();
}

const FNightConfig& ABeaconGameMode::Cfg() const
{
	return NightTable()[FMath::Clamp(Night, 1, NumNights) - 1];
}

bool ABeaconGameMode::IsPeak() const
{
	return Phase == EBeaconPhase::Night && Spawned >= FMath::CeilToInt(Cfg().Ships * 0.6f);
}

FVector ABeaconGameMode::WindDir() const
{
	return FRotator(0.f, Cfg().WindYaw, 0.f).Vector();
}

FString ABeaconGameMode::PhaseLabel() const
{
	switch (Phase)
	{
	case EBeaconPhase::Dusk: return TEXT("Crépuscule — repérez les récifs");
	case EBeaconPhase::Night: return IsPeak() ? TEXT("Pic de tension") : TEXT("Nuit");
	case EBeaconPhase::Dawn: return TEXT("Aube");
	default: return FString();
	}
}

void ABeaconGameMode::BeginPlay()
{
	Super::BeginPlay();
	Rng.Initialize(1234);

	World = GetWorld()->SpawnActor<ABeaconWorld>(FVector::ZeroVector, FRotator::ZeroRotator);
	Lighthouse = GetWorld()->SpawnActor<ALighthouse>(FVector::ZeroVector, FRotator::ZeroRotator);

	const TCHAR* Cmd = FCommandLine::Get();
	bAutoplay = FParse::Param(Cmd, TEXT("autoplay"));
	int32 StartAt = 0;
	FParse::Value(Cmd, TEXT("startnight="), StartAt);
	FString Shots;
	if (FParse::Value(Cmd, TEXT("shots="), Shots, false))
	{
		TArray<FString> Parts;
		Shots.ParseIntoArray(Parts, TEXT("_"));
		for (const FString& P : Parts)
		{
			ShotTimes.Add(FCString::Atof(*P));
		}
	}
	FParse::Value(Cmd, TEXT("shotprefix="), ShotPrefix);
	StartRealTime = FPlatformTime::Seconds();

	World->SetAtmosphere(0.9f, 0.003f, FLinearColor(0.02f, 0.03f, 0.05f));
	BuildReefs();

	FString StartPhase;
	if (FParse::Value(Cmd, TEXT("startphase="), StartPhase))
	{
		Night = FMath::Max(1, StartAt);
		if (StartPhase == TEXT("howto"))
		{
			Phase = EBeaconPhase::HowTo;
		}
		else if (StartPhase == TEXT("upgrade"))
		{
			Renown = 140;
			Phase = EBeaconPhase::Upgrade;
		}
		else if (StartPhase == TEXT("dawn"))
		{
			Saved = 6; Lost = 1; LastStars = 3; LastRenownGain = 82; Renown = 82; StarsPerNight = { 3 };
			Phase = EBeaconPhase::Dawn;
		}
		PhaseTime = 0.f;
	}
	else if (StartAt > 0)
	{
		Renown = 0;
		StartNight(StartAt);
	}
}

void ABeaconGameMode::AddFloater(const FVector& P, const FString& T, const FLinearColor& C)
{
	FBeaconFloater F;
	F.WorldPos = P;
	F.Text = T;
	F.Color = C;
	Floaters.Add(F);
}

FVector ABeaconGameMode::RandomEdge(float Margin) const
{
	FRandomStream& R = const_cast<FRandomStream&>(Rng);
	const float Pick = R.FRand();
	if (Pick < 0.6f)
	{
		return FVector(3700.f + Margin, R.FRandRange(-4300.f, 4300.f), 0.f);
	}
	const float Side = Pick < 0.8f ? 1.f : -1.f;
	return FVector(R.FRandRange(300.f, 3300.f), Side * (5300.f + Margin), 0.f);
}

void ABeaconGameMode::ClearNight()
{
	for (AShip* S : Ships) { if (IsValid(S)) S->Destroy(); }
	for (ACreature* C : Creatures) { if (IsValid(C)) C->Destroy(); }
	Ships.Reset();
	Creatures.Reset();
	Floaters.Reset();
}

void ABeaconGameMode::BuildReefs()
{
	for (AReef* R : Reefs) { if (IsValid(R)) R->Destroy(); }
	Reefs.Reset();

	FRandomStream R(100 + Night * 17);
	const int32 Count = Cfg().Reefs;
	int32 Guard = 0;
	TArray<FVector> Placed;
	while (Placed.Num() < Count && Guard++ < 2000)
	{
		const FVector P(R.FRandRange(-2000.f, 2900.f), R.FRandRange(-4400.f, 4400.f), 0.f);
		if (P.Size2D() < 1050.f || FVector::Dist2D(P, HarborPos) < 1100.f)
		{
			continue;
		}
		bool bOk = true;
		for (const FVector& Q : Placed)
		{
			if (FVector::Dist2D(P, Q) < 850.f) { bOk = false; break; }
		}
		if (!bOk)
		{
			continue;
		}
		Placed.Add(P);
		AReef* Reef = GetWorld()->SpawnActorDeferred<AReef>(AReef::StaticClass(), FTransform(P));
		Reef->Radius = R.FRandRange(150.f, 240.f);
		Reef->Seed = R.RandRange(0, 100000);
		Reef->FinishSpawning(FTransform(P));
		Reefs.Add(Reef);
	}
}

void ABeaconGameMode::ApplyUpgrades()
{
	MaxOil = 100.f + 35.f * UpgTank;
	Lighthouse->HalfAngle = 12.f + 3.5f * UpgLens;
	Lighthouse->RotSpeed = Cfg().RotSpeed + 9.f * UpgSpeed;
	Lighthouse->ApplyBeamShape();
}

void ABeaconGameMode::StartNight(int32 N)
{
	ClearNight();
	Night = FMath::Clamp(N, 1, NumNights);
	Phase = EBeaconPhase::Dusk;
	PhaseTime = 0.f;
	Saved = Lost = Spawned = 0;
	Reputation = 100.f;
	ApplyUpgrades();
	Oil = MaxOil;
	bOilLocked = false;
	ForcedOff = 0.f;
	SpawnTimer = 2.f;
	CreatureTimer = 6.f;
	CreaturesSpawned = 0;
	BuildReefs();
	Banner = Cfg().Title;
	BannerSub = Cfg().NewRule;
	BannerTime = 0.f;
}

void ABeaconGameMode::FinishNight()
{
	Phase = EBeaconPhase::Dawn;
	PhaseTime = 0.f;
	LastStars = Reputation >= 75.f ? 3 : (Reputation >= 45.f ? 2 : 1);
	LastRenownGain = FMath::RoundToInt(Reputation) + Saved * 5;
	Renown += LastRenownGain;
	StarsPerNight.SetNum(FMath::Max(StarsPerNight.Num(), Night));
	StarsPerNight[Night - 1] = LastStars;
	TotalSaved += Saved;
	TotalLost += Lost;
	Lighthouse->SetFrozen(false);
}

void ABeaconGameMode::SetButton(bool bDown)
{
	bButton = bDown;
	if (bDown && !bPrevButton)
	{
		Press();
	}
	bPrevButton = bDown;
}

void ABeaconGameMode::MoveSelection(int32 Delta)
{
	if (Phase == EBeaconPhase::Title)
	{
		MenuIndex = (MenuIndex + Delta + 3) % 3;
	}
	else if (Phase == EBeaconPhase::Upgrade)
	{
		UpgradeIndex = (UpgradeIndex + Delta + 4) % 4;
	}
}

void ABeaconGameMode::Press()
{
	// A click activates the button under the cursor
	if (HoverIndex >= 0)
	{
		if (Phase == EBeaconPhase::Title) { MenuIndex = HoverIndex; }
		if (Phase == EBeaconPhase::Upgrade) { UpgradeIndex = HoverIndex; }
	}
	switch (Phase)
	{
	case EBeaconPhase::Title:
		if (PhaseTime < 0.5f)
		{
			break;
		}
		if (MenuIndex == 0)
		{
			StarsPerNight.Reset();
			TotalSaved = TotalLost = 0;
			Renown = 0;
			UpgLens = UpgTank = UpgSpeed = 0;
			StartNight(1);
		}
		else if (MenuIndex == 1)
		{
			Phase = EBeaconPhase::HowTo;
			PhaseTime = 0.f;
		}
		else
		{
			FPlatformMisc::RequestExit(false);
		}
		break;
	case EBeaconPhase::HowTo:
		if (PhaseTime > 0.6f)
		{
			Phase = EBeaconPhase::Title;
			PhaseTime = 0.f;
			MenuIndex = 0;
			MenuTimer = 0.f;
		}
		break;
	case EBeaconPhase::Dawn:
		if (PhaseTime > 1.2f)
		{
			if (Night >= NumNights)
			{
				Phase = EBeaconPhase::Victory;
			}
			else
			{
				Phase = EBeaconPhase::Upgrade;
				UpgradeIndex = 0;
				UpgradeTimer = 0.f;
			}
			PhaseTime = 0.f;
		}
		break;
	case EBeaconPhase::Upgrade:
		if (PhaseTime > 0.6f)
		{
			if (UpgradeIndex == 3)
			{
				StartNight(Night + 1);
			}
			else if (Renown < UpgradeCost)
			{
				UpgradeFeedback = TEXT("Pas assez de renommée");
				UpgradeFeedbackTime = 1.5f;
			}
			else
			{
				Renown -= UpgradeCost;
				if (UpgradeIndex == 0) { ++UpgLens; UpgradeFeedback = TEXT("Lentille élargie !"); }
				if (UpgradeIndex == 1) { ++UpgTank; UpgradeFeedback = TEXT("Réservoir agrandi !"); }
				if (UpgradeIndex == 2) { ++UpgSpeed; UpgradeFeedback = TEXT("Rotation accélérée !"); }
				UpgradeFeedbackTime = 1.5f;
			}
		}
		break;
	case EBeaconPhase::GameOver:
		if (PhaseTime > 1.2f)
		{
			StartNight(Night);
		}
		break;
	case EBeaconPhase::Victory:
		if (PhaseTime > 2.f)
		{
			Phase = EBeaconPhase::Title;
			PhaseTime = 0.f;
			MenuIndex = 0;
			MenuTimer = 0.f;
		}
		break;
	default:
		break;
	}
}

bool ABeaconGameMode::BotWantsButton() const
{
	switch (Phase)
	{
	case EBeaconPhase::Title:
		return PhaseTime > 2.6f && MenuIndex == 0 && MenuTimer > 0.3f && MenuTimer < 0.6f;
	case EBeaconPhase::HowTo:
	case EBeaconPhase::Dawn:
	case EBeaconPhase::GameOver:
	case EBeaconPhase::Victory:
		return PhaseTime > 2.6f && FMath::Fmod(PhaseTime, 1.f) < 0.3f;
	case EBeaconPhase::Upgrade:
	{
		const int32 Want = Renown >= UpgradeCost ? (UpgTank <= UpgLens ? 1 : 0) : 3;
		return PhaseTime > 1.f && UpgradeIndex == Want && UpgradeTimer > 0.4f && UpgradeTimer < 0.7f;
	}
	case EBeaconPhase::Dusk:
	case EBeaconPhase::Night:
	{
		if (bOilLocked || !Lighthouse || Oil < 12.f)
		{
			return false;
		}
		if (bFrozen && FrozenTime > 4.f)
		{
			return false;
		}
		for (AShip* S : Ships)
		{
			if (IsValid(S) && S->State == EShipState::Sailing && Lighthouse->IsInBeam(S->GetActorLocation(), 40.f)
				&& FVector::Dist2D(S->GetActorLocation(), HarborPos) > 1300.f)
			{
				return true;
			}
		}
		for (ACreature* C : Creatures)
		{
			if (IsValid(C) && C->State == ECreatureState::Hunting && Lighthouse->IsInBeam(C->GetActorLocation(), 60.f))
			{
				return true;
			}
		}
		return false;
	}
	default:
		return false;
	}
}

void ABeaconGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	PhaseTime += DeltaSeconds;
	BannerTime += DeltaSeconds;

	for (int32 i = Floaters.Num() - 1; i >= 0; --i)
	{
		Floaters[i].Age += DeltaSeconds;
		if (Floaters[i].Age > 2.4f)
		{
			Floaters.RemoveAt(i);
		}
	}

	switch (Phase)
	{
	case EBeaconPhase::Title:
	case EBeaconPhase::HowTo:
		World->SetAtmosphere(0.8f, 0.004f, FLinearColor(0.02f, 0.03f, 0.05f));
		Lighthouse->SetFrozen(false);
		Lighthouse->Power = 1.f;
		if (Phase == EBeaconPhase::Title)
		{
			if (HoverIndex >= 0)
			{
				MenuIndex = HoverIndex;
			}
			MenuTimer += DeltaSeconds;
			// automatic cycling is only used by the demo bot; players use the mouse or arrow keys
			if (bAutoplay && MenuTimer > MenuStep)
			{
				MenuTimer = 0.f;
				MenuIndex = (MenuIndex + 1) % 3;
			}
		}
		break;
	case EBeaconPhase::Dusk:
	{
		const float T = FMath::Clamp(PhaseTime / 5.f, 0.f, 1.f);
		const float NightLux = Cfg().FogDensity > 0.01f ? 0.28f : 0.45f;
		World->SetAtmosphere(FMath::Lerp(4.f, NightLux, T), FMath::Lerp(0.003f, Cfg().FogDensity, T),
			FMath::Lerp(FLinearColor(0.25f, 0.12f, 0.1f), FLinearColor(0.015f, 0.025f, 0.04f), T));
		UpdatePlay(DeltaSeconds);
		if (PhaseTime > 5.5f)
		{
			Phase = EBeaconPhase::Night;
			PhaseTime = 0.f;
		}
		break;
	}
	case EBeaconPhase::Night:
		UpdatePlay(DeltaSeconds);
		if (Reputation <= 0.f)
		{
			Phase = EBeaconPhase::GameOver;
			PhaseTime = 0.f;
			Lighthouse->SetFrozen(false);
		}
		else if (Spawned >= Cfg().Ships)
		{
			bool bAny = false;
			for (AShip* S : Ships) { if (IsValid(S) && S->State == EShipState::Sailing) { bAny = true; break; } }
			if (!bAny && PhaseTime > 3.f)
			{
				FinishNight();
			}
		}
		break;
	case EBeaconPhase::Dawn:
		World->SetAtmosphere(FMath::Lerp(0.4f, 2.5f, FMath::Clamp(PhaseTime / 3.f, 0.f, 1.f)), 0.004f, FLinearColor(0.2f, 0.12f, 0.12f));
		Lighthouse->Power = FMath::Max(0.3f, 1.f - PhaseTime * 0.2f);
		break;
	case EBeaconPhase::Upgrade:
		UpgradeTimer += DeltaSeconds;
		UpgradeFeedbackTime = FMath::Max(0.f, UpgradeFeedbackTime - DeltaSeconds);
		if (HoverIndex >= 0)
		{
			UpgradeIndex = HoverIndex;
		}
		if (bAutoplay && UpgradeTimer > 1.1f)
		{
			UpgradeTimer = 0.f;
			UpgradeIndex = (UpgradeIndex + 1) % 4;
		}
		break;
	default:
		break;
	}

	// Screenshot automation (-shots=a,b,c -shotprefix=name)
	const double Now = FPlatformTime::Seconds() - StartRealTime;
	if (ShotIdx < ShotTimes.Num() && Now >= ShotTimes[ShotIdx])
	{
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("%s_%02d.png"), *ShotPrefix, ShotIdx));
		FScreenshotRequest::RequestScreenshot(File, true, false);
		++ShotIdx;
		if (ShotIdx >= ShotTimes.Num())
		{
			QuitAt = Now + 2.0;
		}
	}
	if (QuitAt > 0.0 && Now >= QuitAt)
	{
		QuitAt = -1.0;
		FPlatformMisc::RequestExit(false);
	}
}

void ABeaconGameMode::UpdatePlay(float Dt)
{
	UpdateOil(Dt);

	// reveal reefs touched by the beam (sweeping or frozen)
	for (AReef* R : Reefs)
	{
		if (IsValid(R) && Lighthouse->IsInBeam(R->GetActorLocation(), R->Radius))
		{
			R->Known = 2.5f;
		}
	}

	if (Phase == EBeaconPhase::Night)
	{
		const FNightConfig& C = Cfg();
		SpawnTimer -= Dt;
		if (Spawned < C.Ships && SpawnTimer <= 0.f)
		{
			SpawnShip();
			SpawnTimer = C.Interval * (IsPeak() ? 0.5f : 1.f) * Rng.FRandRange(0.8f, 1.2f);
		}
		if (CreaturesSpawned < C.Creatures)
		{
			CreatureTimer -= Dt;
			if (CreatureTimer <= 0.f)
			{
				ACreature* Cr = GetWorld()->SpawnActor<ACreature>(RandomEdge(-500.f), FRotator::ZeroRotator);
				Creatures.Add(Cr);
				RespawnCreature(Cr);
				++CreaturesSpawned;
				CreatureTimer = 9.f;
			}
		}
	}
	UpdateShips(Dt);
	UpdateCreatures(Dt);
}

void ABeaconGameMode::UpdateOil(float Dt)
{
	const bool bWantFreeze = bButton && !bOilLocked;
	bFrozen = bWantFreeze;
	FrozenTime = bFrozen ? FrozenTime + Dt : 0.f;
	Lighthouse->SetFrozen(bFrozen);

	if (bFrozen)
	{
		Oil -= OilDrain * Dt;
		if (Oil <= 0.f)
		{
			Oil = 0.f;
			bOilLocked = true;
			ForcedOff = 1.4f;
			bFrozen = false;
			Lighthouse->SetFrozen(false);
			AddFloater(Lighthouse->GetActorLocation() + FVector(0, 0, 800), TEXT("Plus d'huile ! Le phare s'éteint"), Danger);
		}
	}
	else
	{
		Oil = FMath::Min(MaxOil, Oil + OilRegen * Dt);
	}
	if (bOilLocked && Oil >= MaxOil * OilUnlockFrac)
	{
		bOilLocked = false;
		AddFloater(Lighthouse->GetActorLocation() + FVector(0, 0, 800), TEXT("Faisceau prêt"), Gold);
	}

	// visual power: forced extinction, weak while recharging, flicker when low
	ForcedOff = FMath::Max(0.f, ForcedOff - Dt);
	float Power = 1.f;
	if (ForcedOff > 0.f)
	{
		Power = 0.f;
	}
	else if (bOilLocked)
	{
		Power = 0.45f + 0.1f * FMath::Sin(GetWorld()->GetTimeSeconds() * 3.f);
	}
	else if (Oil < MaxOil * 0.25f)
	{
		Power = (FMath::Frac(GetWorld()->GetTimeSeconds() * 7.3f) < 0.18f) ? 0.35f : 1.f;
	}
	Lighthouse->Power = Power;
}

void ABeaconGameMode::SpawnShip()
{
	const FVector P = RandomEdge(0.f);
	AShip* S = GetWorld()->SpawnActorDeferred<AShip>(AShip::StaticClass(), FTransform(P));
	const FLinearColor Sails[] = { FLinearColor(0.85f, 0.8f, 0.7f), FLinearColor(0.55f, 0.18f, 0.12f), FLinearColor(0.7f, 0.72f, 0.75f), FLinearColor(0.75f, 0.6f, 0.35f) };
	S->SailColor = Sails[Spawned % 4];
	S->FinishSpawning(FTransform((HarborPos - P).Rotation(), P));
	S->Vel = (HarborPos - P).GetSafeNormal2D() * 90.f;
	Ships.Add(S);
	++Spawned;
	AddFloater(P + FVector(0, 0, 300), TEXT("Navire en approche"), Pale);
}

void ABeaconGameMode::UpdateShips(float Dt)
{
	const FNightConfig& C = Cfg();
	const FVector Wind = WindDir() * C.Wind;

	for (int32 i = Ships.Num() - 1; i >= 0; --i)
	{
		AShip* S = Ships[i];
		if (!IsValid(S))
		{
			Ships.RemoveAt(i);
			continue;
		}
		if (S->State != EShipState::Sailing)
		{
			S->bLit = false;
			continue;
		}

		const FVector P = S->GetActorLocation();
		const bool bLit = Lighthouse->IsInBeam(P, 90.f);
		S->bLit = bLit;
		const FVector ToPort = (HarborPos - P).GetSafeNormal2D();
		const FVector Perp(-ToPort.Y, ToPort.X, 0.f);

		FVector Dir;
		float Speed;
		if (bLit)
		{
			Dir = ToPort;
			Speed = 250.f;
		}
		else
		{
			const float Wander = FMath::Sin(S->Age * 0.45f + S->Seed) + 0.5f * FMath::Sin(S->Age * 1.1f + S->Seed * 3.f);
			Dir = ToPort * 0.6f + Wind * 1.1f + Perp * Wander * 0.35f;
			Speed = 95.f;
		}

		// Avoidance: lit ships see every reef; any ship avoids reefs revealed by the beam
		FVector Push = FVector::ZeroVector;
		for (AReef* R : Reefs)
		{
			if (!IsValid(R) || !(bLit || R->Known > 0.f))
			{
				continue;
			}
			const FVector Away = P - R->GetActorLocation();
			const float D = Away.Size2D();
			const float Reach = R->Radius + 330.f;
			if (D < Reach && FVector::DotProduct(ToPort, -Away) > -R->Radius)
			{
				FVector A = Away.GetSafeNormal2D();
				// steer sideways around it rather than straight back
				const FVector Side = FVector::DotProduct(A, Perp) >= 0.f ? Perp : -Perp;
				Push += (A * 0.6f + Side) * (1.f - D / Reach) * 2.2f;
			}
		}
		const FVector AwayIsland = FVector(P.X, P.Y, 0.f);
		const float DI = AwayIsland.Size2D();
		if (DI < IslandRadius + 450.f)
		{
			const FVector A = AwayIsland.GetSafeNormal2D();
			const FVector Side = FVector::DotProduct(A, Perp) >= 0.f ? Perp : -Perp;
			Push += (A * 0.6f + Side) * (1.f - DI / (IslandRadius + 450.f)) * 2.5f;
		}
		Dir = (Dir + Push).GetSafeNormal2D();
		S->Vel = FMath::VInterpTo(S->Vel, Dir * Speed, Dt, 1.6f);

		// Danger flag for the HUD: close to a reef and in the dark
		S->bDanger = false;
		for (AReef* R : Reefs)
		{
			if (IsValid(R) && FVector::Dist2D(P, R->GetActorLocation()) < R->Radius + 420.f)
			{
				S->bDanger = !bLit;
				break;
			}
		}

		// Outcomes
		bool bSunk = DI < IslandRadius - 40.f;
		for (AReef* R : Reefs)
		{
			if (IsValid(R) && FVector::Dist2D(P, R->GetActorLocation()) < R->Radius * 0.7f + 45.f)
			{
				bSunk = true;
				break;
			}
		}
		const bool bLostAtSea = FMath::Abs(P.Y) > 6400.f || P.X > 5200.f || P.X < -3600.f;
		if (bSunk || bLostAtSea)
		{
			S->Sink();
			++Lost;
			Reputation -= 20.f;
			AddFloater(P + FVector(0, 0, 250), bSunk ? TEXT("Naufrage !  -20 réputation") : TEXT("Perdu en mer  -20"), Danger);
		}
		else if (FVector::Dist2D(P, HarborPos) < 280.f)
		{
			S->Dock();
			++Saved;
			Reputation = FMath::Min(100.f, Reputation + 3.f);
			Oil = FMath::Min(MaxOil, Oil + OilPerShip);
			AddFloater(P + FVector(0, 0, 250), TEXT("Sauvé !  +25 huile"), Gold);
		}
	}
}

void ABeaconGameMode::RespawnCreature(ACreature* C)
{
	C->SetActorLocation(RandomEdge(-700.f));
	C->State = ECreatureState::Submerged;
	C->StateTime = 0.f;
	C->Exposure = 0.f;
}

void ABeaconGameMode::UpdateCreatures(float Dt)
{
	for (ACreature* C : Creatures)
	{
		if (!IsValid(C))
		{
			continue;
		}
		const FVector P = C->GetActorLocation();
		switch (C->State)
		{
		case ECreatureState::Submerged:
			if (C->StateTime > 3.f)
			{
				C->State = ECreatureState::Hunting;
				C->StateTime = 0.f;
			}
			break;
		case ECreatureState::Hunting:
		{
			AShip* Target = nullptr;
			float Best = TNumericLimits<float>::Max();
			for (AShip* S : Ships)
			{
				if (IsValid(S) && S->State == EShipState::Sailing)
				{
					const float D = FVector::Dist2D(P, S->GetActorLocation());
					if (D < Best) { Best = D; Target = S; }
				}
			}
			if (Target)
			{
				const FVector Dir = (Target->GetActorLocation() - P).GetSafeNormal2D();
				C->SetActorLocation(P + Dir * 105.f * Dt);
				C->SetActorRotation(FRotator(0.f, FMath::FixedTurn(C->GetActorRotation().Yaw, Dir.Rotation().Yaw, 120.f * Dt), 0.f));
				if (Best < 170.f && C->Emerge > 0.6f)
				{
					Target->Sink();
					++Lost;
					Reputation -= 20.f;
					AddFloater(Target->GetActorLocation() + FVector(0, 0, 250), TEXT("Dévoré par les abysses  -20"), Danger);
					C->State = ECreatureState::Submerged;
					C->StateTime = -2.f;
				}
			}
			const bool bInBeam = Lighthouse->IsInBeam(P, 140.f);
			if (bInBeam)
			{
				C->Exposure += Dt * (bFrozen ? 1.1f : 0.5f);
			}
			else
			{
				C->Exposure = FMath::Max(0.f, C->Exposure - Dt * 0.4f);
			}
			if (C->Exposure >= 1.f)
			{
				C->State = ECreatureState::Fleeing;
				C->StateTime = 0.f;
				C->Exposure = 0.f;
				AddFloater(P + FVector(0, 0, 300), TEXT("Créature repoussée !"), FLinearColor(0.7f, 1.f, 0.4f));
			}
			break;
		}
		case ECreatureState::Fleeing:
		{
			const FVector Dir = FVector(P.X, P.Y, 0.f).GetSafeNormal2D();
			C->SetActorLocation(P + Dir * 260.f * Dt);
			if (C->StateTime > 2.5f)
			{
				RespawnCreature(C);
				C->StateTime = -4.f;
			}
			break;
		}
		}
	}
}

// ===========================================================================
// Pawn
// ===========================================================================
ABeaconPawn::ABeaconPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	RootComponent = Camera;
	Camera->SetFieldOfView(70.f);
	Camera->bConstrainAspectRatio = false;
}

void ABeaconPawn::BeginPlay()
{
	Super::BeginPlay();
	SetActorLocationAndRotation(FVector(-4750.f, 0.f, 7800.f), FRotator(-62.f, 0.f, 0.f));
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		// Game and UI so the cursor can be shown in menus without being captured
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(Mode);
	}
}

void ABeaconPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SetActorLocationAndRotation(FVector(-4750.f, 0.f, 7800.f), FRotator(-62.f, 0.f, 0.f));

	ABeaconGameMode* GM = GetWorld()->GetAuthGameMode<ABeaconGameMode>();
	if (!GM)
	{
		return;
	}
	bool bDown = false;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		// Cursor only on the screens (menu, rules, dawn, upgrades...); gameplay stays one button
		PC->bShowMouseCursor = GM->IsScreenPhase();

		// In a menu, a click only counts on a button
		const bool bClick = PC->IsInputKeyDown(EKeys::LeftMouseButton) && (!GM->IsMenuPhase() || GM->HoverIndex >= 0);
		bDown = PC->IsInputKeyDown(EKeys::SpaceBar) || bClick
			|| PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom) || PC->IsInputKeyDown(EKeys::Enter);

		// Arrow keys / d-pad move the selection
		const bool bNext = PC->WasInputKeyJustPressed(EKeys::Down) || PC->WasInputKeyJustPressed(EKeys::Right) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right);
		const bool bPrev = PC->WasInputKeyJustPressed(EKeys::Up) || PC->WasInputKeyJustPressed(EKeys::Left) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left);
		if (bNext) { GM->MoveSelection(1); }
		if (bPrev) { GM->MoveSelection(-1); }
	}
	if (GM->bAutoplay)
	{
		bDown = bDown || GM->BotWantsButton();
	}
	GM->SetButton(bDown);
}
