#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "BeaconGameMode.generated.h"

class ALighthouse;
class AShip;
class AReef;
class ACreature;
class ABeaconWorld;
class UCameraComponent;

UENUM()
enum class EBeaconPhase : uint8 { Title, HowTo, Dusk, Night, Dawn, Upgrade, GameOver, Victory };

struct FNightConfig
{
	int32 Ships;
	float Interval;
	float Wind;        // drift strength (0..1)
	float WindYaw;     // wind direction
	float FogDensity;
	int32 Creatures;
	float RotSpeed;
	int32 Reefs;
	FString Title;
	FString NewRule;
};

struct FBeaconFloater
{
	FVector WorldPos;
	FString Text;
	FLinearColor Color;
	float Age = 0.f;
};

UCLASS()
class ABeaconGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ABeaconGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// --- the one button --------------------------------------------------
	void SetButton(bool bDown);
	bool BotWantsButton() const;
	bool bAutoplay = false;

	// --- state read by the HUD -------------------------------------------
	EBeaconPhase Phase = EBeaconPhase::Title;
	int32 Night = 1;
	static constexpr int32 NumNights = 5;
	float PhaseTime = 0.f;
	float Oil = 100.f;
	float MaxOil = 100.f;
	bool bOilLocked = false;
	float ForcedOff = 0.f;
	float Reputation = 100.f;
	int32 Renown = 0;
	int32 Saved = 0, Lost = 0, Spawned = 0, TotalSaved = 0, TotalLost = 0;
	int32 LastStars = 0;
	int32 LastRenownGain = 0;
	TArray<int32> StarsPerNight;
	bool bButton = false;
	bool bFrozen = false;
	float FrozenTime = 0.f;
	int32 MenuIndex = 0;
	float MenuTimer = 0.f;
	static constexpr float MenuStep = 1.3f;
	int32 UpgradeIndex = 0;
	// Mouse support in menus: the HUD writes the button under the cursor (-1 = none)
	int32 HoverIndex = -1;
	bool IsMenuPhase() const { return Phase == EBeaconPhase::Title || Phase == EBeaconPhase::Upgrade; }
	bool IsScreenPhase() const { return Phase != EBeaconPhase::Dusk && Phase != EBeaconPhase::Night; }
	void MoveSelection(int32 Delta);
	float UpgradeTimer = 0.f;
	int32 UpgLens = 0, UpgTank = 0, UpgSpeed = 0;
	static constexpr int32 UpgradeCost = 60;
	FString UpgradeFeedback;
	float UpgradeFeedbackTime = 0.f;
	TArray<FBeaconFloater> Floaters;
	FString Banner, BannerSub;
	float BannerTime = 0.f;
	float SpawnTimer = 0.f;
	float CreatureTimer = 0.f;
	int32 CreaturesSpawned = 0;

	UPROPERTY() TObjectPtr<ALighthouse> Lighthouse;
	UPROPERTY() TObjectPtr<ABeaconWorld> World;
	UPROPERTY() TArray<TObjectPtr<AShip>> Ships;
	UPROPERTY() TArray<TObjectPtr<AReef>> Reefs;
	UPROPERTY() TArray<TObjectPtr<ACreature>> Creatures;

	FVector HarborPos = FVector(-2900.f, 0.f, 0.f);

	const FNightConfig& Cfg() const;
	bool IsPeak() const;
	FVector WindDir() const;
	FString PhaseLabel() const;

	void StartNight(int32 N);
	void Press();
	void AddFloater(const FVector& P, const FString& T, const FLinearColor& C);

private:
	bool bPrevButton = false;
	void UpdatePlay(float Dt);
	void UpdateOil(float Dt);
	void UpdateShips(float Dt);
	void UpdateCreatures(float Dt);
	void SpawnShip();
	void BuildReefs();
	void ClearNight();
	void FinishNight();
	void ApplyUpgrades();
	void RespawnCreature(ACreature* C);
	FVector RandomEdge(float Margin) const;

	// automated capture for the presentation
	TArray<float> ShotTimes;
	int32 ShotIdx = 0;
	FString ShotPrefix = TEXT("shot");
	double StartRealTime = 0.0;
	double QuitAt = -1.0;
	FRandomStream Rng;
};

// ---------------------------------------------------------------------------
// Fixed top-down camera; reads the single button
// ---------------------------------------------------------------------------
UCLASS()
class ABeaconPawn : public APawn
{
	GENERATED_BODY()
public:
	ABeaconPawn();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
};

// ---------------------------------------------------------------------------
// Canvas HUD: oil gauge, reputation, beam compass, feedback, screens
// ---------------------------------------------------------------------------
UCLASS()
class ABeaconHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;

private:
	float S = 1.f;
	void Txt(const FString& T, float X, float Y, float Scale, const FLinearColor& C, bool bCenter = false, bool bBig = true);
	void Bar(float X, float Y, float W, float H, float Frac, const FLinearColor& Fill, const FLinearColor& Back);
	void Box(float X, float Y, float W, float H, const FLinearColor& C, float Th = 2.f);
	void Star(float X, float Y, float R, bool bFilled, const FLinearColor& C);
	void Circle(float X, float Y, float R, const FLinearColor& C, float Th = 2.f);
	void DrawPlay(class ABeaconGameMode* GM);
	void DrawOverlayScreen(class ABeaconGameMode* GM);
};
