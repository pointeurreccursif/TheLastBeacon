#include "BeaconActors.h"
#include "BeaconGameMode.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"

namespace
{
	const FLinearColor Ink(0.92f, 0.9f, 0.84f, 1.f);
	const FLinearColor Dim(0.6f, 0.66f, 0.72f, 1.f);
	const FLinearColor Amber(1.f, 0.7f, 0.25f, 1.f);
	const FLinearColor Red(1.f, 0.28f, 0.2f, 1.f);
	const FLinearColor Panel(0.01f, 0.015f, 0.025f, 0.62f);
	const FLinearColor Green(0.55f, 0.95f, 0.6f, 1.f);
}

void ABeaconHUD::Txt(const FString& T, float X, float Y, float Scale, const FLinearColor& C, bool bCenter, bool bBig)
{
	UFont* F = bBig ? GEngine->GetLargeFont() : GEngine->GetMediumFont();
	const float Sc = Scale * S;
	float W = 0.f, H = 0.f;
	GetTextSize(T, W, H, F, Sc);
	const float DX = bCenter ? X - W * 0.5f : X;
	DrawText(T, FLinearColor(0.f, 0.f, 0.f, C.A * 0.7f), DX + 2.f * S, Y + 2.f * S, F, Sc);
	DrawText(T, C, DX, Y, F, Sc);
}

void ABeaconHUD::Bar(float X, float Y, float W, float H, float Frac, const FLinearColor& Fill, const FLinearColor& Back)
{
	DrawRect(Back, X, Y, W, H);
	DrawRect(Fill, X, Y, W * FMath::Clamp(Frac, 0.f, 1.f), H);
	Box(X, Y, W, H, FLinearColor(1.f, 1.f, 1.f, 0.25f), 1.f);
}

void ABeaconHUD::Box(float X, float Y, float W, float H, const FLinearColor& C, float Th)
{
	DrawLine(X, Y, X + W, Y, C, Th);
	DrawLine(X + W, Y, X + W, Y + H, C, Th);
	DrawLine(X + W, Y + H, X, Y + H, C, Th);
	DrawLine(X, Y + H, X, Y, C, Th);
}

void ABeaconHUD::Circle(float X, float Y, float R, const FLinearColor& C, float Th)
{
	const int32 N = 40;
	for (int32 i = 0; i < N; ++i)
	{
		const float A0 = 2.f * PI * i / N, A1 = 2.f * PI * (i + 1) / N;
		DrawLine(X + R * FMath::Cos(A0), Y + R * FMath::Sin(A0), X + R * FMath::Cos(A1), Y + R * FMath::Sin(A1), C, Th);
	}
}

void ABeaconHUD::Star(float X, float Y, float R, bool bFilled, const FLinearColor& C)
{
	const int32 NumLayers = bFilled ? 8 : 1;
	for (int32 L = 0; L < NumLayers; ++L)
	{
		const float RR = R * (1.f - L / 9.f);
		FVector2D Pts[10];
		for (int32 i = 0; i < 10; ++i)
		{
			const float A = -PI / 2.f + i * PI / 5.f;
			const float Rad = (i % 2 == 0) ? RR : RR * 0.45f;
			Pts[i] = FVector2D(X + Rad * FMath::Cos(A), Y + Rad * FMath::Sin(A));
		}
		for (int32 i = 0; i < 10; ++i)
		{
			const FVector2D& A = Pts[i];
			const FVector2D& B = Pts[(i + 1) % 10];
			DrawLine(A.X, A.Y, B.X, B.Y, C, 2.5f * S);
		}
	}
}

void ABeaconHUD::DrawHUD()
{
	Super::DrawHUD();
	ABeaconGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABeaconGameMode>() : nullptr;
	if (!GM || !Canvas)
	{
		return;
	}
	S = Canvas->SizeY / 1080.f;

	if (GM->Phase == EBeaconPhase::Dusk || GM->Phase == EBeaconPhase::Night)
	{
		DrawPlay(GM);
	}
	else
	{
		DrawOverlayScreen(GM);
	}
}

void ABeaconHUD::DrawPlay(ABeaconGameMode* GM)
{
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	const float T = GetWorld()->GetTimeSeconds();
	ALighthouse* LH = GM->Lighthouse;

	// --- world-space feedback ------------------------------------------------
	for (AShip* Sh : GM->Ships)
	{
		if (!IsValid(Sh) || Sh->State != EShipState::Sailing)
		{
			continue;
		}
		const FVector SP = Project(Sh->GetActorLocation() + FVector(0, 0, 260));
		if (SP.Z <= 0.f)
		{
			continue;
		}
		if (Sh->bDanger)
		{
			const float Pulse = 0.55f + 0.45f * FMath::Sin(T * 9.f);
			Circle(SP.X, SP.Y + 18.f * S, 22.f * S * (0.9f + 0.2f * Pulse), FLinearColor(Red.R, Red.G, Red.B, Pulse), 3.f * S);
			Txt(TEXT("!"), SP.X, SP.Y, 1.6f, FLinearColor(Red.R, Red.G, Red.B, 0.6f + 0.4f * Pulse), true);
		}
		else if (Sh->bLit)
		{
			Circle(SP.X, SP.Y + 18.f * S, 16.f * S, FLinearColor(Amber.R, Amber.G, Amber.B, 0.8f), 2.f * S);
		}
	}
	for (ACreature* C : GM->Creatures)
	{
		if (IsValid(C) && C->State == ECreatureState::Hunting && C->Exposure > 0.02f)
		{
			const FVector SP = Project(C->GetActorLocation() + FVector(0, 0, 250));
			if (SP.Z > 0.f)
			{
				Bar(SP.X - 40.f * S, SP.Y, 80.f * S, 7.f * S, C->Exposure, FLinearColor(0.7f, 1.f, 0.4f, 0.9f), FLinearColor(0, 0, 0, 0.5f));
			}
		}
	}
	for (const FBeaconFloater& F : GM->Floaters)
	{
		const FVector SP = Project(F.WorldPos);
		if (SP.Z > 0.f)
		{
			const float A = FMath::Clamp(2.4f - F.Age, 0.f, 1.f);
			Txt(F.Text, SP.X, SP.Y - F.Age * 40.f * S, 1.15f, FLinearColor(F.Color.R, F.Color.G, F.Color.B, A), true);
		}
	}

	// --- top-left: night + ships -------------------------------------------
	DrawRect(Panel, 28.f * S, 26.f * S, 430.f * S, 150.f * S);
	Txt(FString::Printf(TEXT("NUIT %d / %d"), GM->Night, ABeaconGameMode::NumNights), 48.f * S, 36.f * S, 2.0f, Ink);
	Txt(GM->PhaseLabel(), 48.f * S, 88.f * S, 1.1f, GM->IsPeak() ? Red : Dim);
	const int32 Remaining = FMath::Max(0, GM->Cfg().Ships - GM->Spawned);
	Txt(FString::Printf(TEXT("Sauvés %d    Perdus %d    À venir %d"), GM->Saved, GM->Lost, Remaining), 48.f * S, 124.f * S, 1.0f, Ink, false, false);
	if (GM->Cfg().Wind > 0.f)
	{
		const FVector P0 = Project(FVector(-1500, 0, 0));
		const FVector P1 = Project(FVector(-1500, 0, 0) + GM->WindDir() * 600.f);
		FVector2D D(P1.X - P0.X, P1.Y - P0.Y);
		D.Normalize();
		const float CX = 400.f * S, CY = 132.f * S;
		DrawLine(CX - D.X * 22.f * S, CY - D.Y * 22.f * S, CX + D.X * 22.f * S, CY + D.Y * 22.f * S, Ink, 3.f * S);
		const FVector2D N(-D.Y, D.X);
		DrawLine(CX + D.X * 22.f * S, CY + D.Y * 22.f * S, CX + (D.X * 10.f + N.X * 9.f) * S, CY + (D.Y * 10.f + N.Y * 9.f) * S, Ink, 3.f * S);
		DrawLine(CX + D.X * 22.f * S, CY + D.Y * 22.f * S, CX + (D.X * 10.f - N.X * 9.f) * S, CY + (D.Y * 10.f - N.Y * 9.f) * S, Ink, 3.f * S);
		Txt(TEXT("VENT"), CX - 70.f * S, CY - 12.f * S, 0.9f, Dim, false, false);
	}

	// --- top-right: reputation + beam compass ---------------------------------
	const float RX = W - 380.f * S;
	DrawRect(Panel, RX - 20.f * S, 26.f * S, 372.f * S, 150.f * S);
	Txt(TEXT("RÉPUTATION"), RX, 36.f * S, 1.0f, Dim, false, false);
	const float RepF = GM->Reputation / 100.f;
	const FLinearColor RepC = FLinearColor::LerpUsingHSV(Red, Green, FMath::Clamp(RepF, 0.f, 1.f));
	Bar(RX, 66.f * S, 220.f * S, 16.f * S, RepF, RepC, FLinearColor(0, 0, 0, 0.6f));
	Txt(FString::Printf(TEXT("%d"), FMath::Max(0, FMath::RoundToInt(GM->Reputation))), RX, 92.f * S, 1.6f, Ink);
	if (LH)
	{
		const float CX = W - 70.f * S, CY = 100.f * S, R = 44.f * S;
		Circle(CX, CY, R, FLinearColor(1, 1, 1, 0.35f), 2.f * S);
		const FVector P0 = Project(LH->GetActorLocation());
		const FVector P1 = Project(LH->GetActorLocation() + LH->BeamDir() * 1500.f);
		FVector2D D(P1.X - P0.X, P1.Y - P0.Y);
		D.Normalize();
		const FLinearColor BC = LH->bFrozen ? FLinearColor(1.f, 0.95f, 0.7f) : Amber;
		DrawLine(CX, CY, CX + D.X * R, CY + D.Y * R, BC, 4.f * S);
		DrawRect(BC, CX - 3.f * S, CY - 3.f * S, 6.f * S, 6.f * S);
		Txt(LH->bFrozen ? TEXT("FIGÉ") : TEXT("ROTATION"), CX, CY + R + 4.f * S, 0.8f, BC, true, false);
	}

	// --- bottom: oil gauge + the one-button hint ------------------------------
	const float GW = 560.f * S, GH = 24.f * S;
	const float GX = (W - GW) * 0.5f, GY = H - 120.f * S;
	DrawRect(Panel, GX - 24.f * S, GY - 52.f * S, GW + 48.f * S, 124.f * S);
	const float OilF = GM->Oil / GM->MaxOil;
	FLinearColor Fill = Amber;
	FString Label = TEXT("HUILE");
	if (GM->bOilLocked)
	{
		Fill = FLinearColor(0.55f, 0.25f, 0.15f);
		Label = TEXT("RECHARGE…  le faisceau ne peut plus être figé");
	}
	else if (OilF < 0.25f)
	{
		const bool bBlink = FMath::Frac(T * 2.5f) < 0.5f;
		Fill = bBlink ? Red : Amber;
		Label = TEXT("HUILE FAIBLE");
	}
	Txt(Label, GX, GY - 40.f * S, 1.0f, GM->bOilLocked || OilF < 0.25f ? Red : Ink, false, false);
	Txt(FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(GM->Oil), FMath::RoundToInt(GM->MaxOil)), GX + GW, GY - 40.f * S, 1.0f, Dim, false, false);
	Bar(GX, GY, GW, GH, OilF, Fill, FLinearColor(0.f, 0.f, 0.f, 0.65f));
	if (GM->bOilLocked)
	{
		const float MX = GX + GW * 0.35f;
		DrawLine(MX, GY - 4.f * S, MX, GY + GH + 4.f * S, Ink, 2.f * S);
	}
	const bool bHeld = GM->bButton;
	const FLinearColor KeyC = bHeld ? FLinearColor(1.f, 0.95f, 0.7f) : Ink;
	DrawRect(FLinearColor(KeyC.R, KeyC.G, KeyC.B, bHeld ? 0.35f : 0.12f), GX, GY + GH + 14.f * S, 128.f * S, 30.f * S);
	Box(GX, GY + GH + 14.f * S, 128.f * S, 30.f * S, KeyC, 2.f * S);
	Txt(TEXT("ESPACE"), GX + 64.f * S, GY + GH + 17.f * S, 1.0f, KeyC, true, false);
	Txt(TEXT("Maintenir : figer le faisceau (coûte de l'huile)   ·   Relâcher : rotation"), GX + 144.f * S, GY + GH + 19.f * S, 0.9f, Dim, false, false);

	// --- banner -------------------------------------------------------------
	if (GM->BannerTime < 6.f && !GM->Banner.IsEmpty())
	{
		const float A = FMath::Clamp(FMath::Min(GM->BannerTime * 2.f, (6.f - GM->BannerTime)), 0.f, 1.f);
		Txt(GM->Banner, W * 0.5f, H * 0.2f, 2.6f, FLinearColor(Ink.R, Ink.G, Ink.B, A), true);
		Txt(GM->BannerSub, W * 0.5f, H * 0.2f + 70.f * S, 1.2f, FLinearColor(Amber.R, Amber.G, Amber.B, A), true, false);
	}
}

void ABeaconHUD::DrawOverlayScreen(ABeaconGameMode* GM)
{
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	const float T = GetWorld()->GetTimeSeconds();
	const float Blink = 0.45f + 0.55f * FMath::Abs(FMath::Sin(T * 2.2f));
	const FLinearColor Prompt(Amber.R, Amber.G, Amber.B, Blink);

	// Mouse position for hover / click on menu buttons
	float MX = -1.f, MY = -1.f;
	const bool bMouse = PlayerOwner && PlayerOwner->bShowMouseCursor && PlayerOwner->GetMousePosition(MX, MY);
	auto Hit = [&](float X, float Y, float BW, float BH) { return bMouse && MX >= X && MX <= X + BW && MY >= Y && MY <= Y + BH; };
	GM->HoverIndex = -1;

	switch (GM->Phase)
	{
	case EBeaconPhase::Title:
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.01f, 0.35f), 0, 0, W, H);
		Txt(TEXT("THE LAST BEACON"), W * 0.5f, H * 0.14f, 4.4f, Ink, true);
		Txt(TEXT("Une seule lumière. Trop de navires."), W * 0.5f, H * 0.14f + 130.f * S, 1.5f, Amber, true, false);
		const TCHAR* Items[3] = { TEXT("JOUER"), TEXT("COMMENT JOUER"), TEXT("QUITTER") };
		const float BW = 460.f * S, BH = 74.f * S, Y0 = H * 0.5f;
		for (int32 i = 0; i < 3; ++i)
		{
			const float X = (W - BW) * 0.5f, Y = Y0 + i * (BH + 18.f * S);
			if (Hit(X, Y, BW, BH))
			{
				GM->HoverIndex = i;
			}
			const bool bSel = GM->MenuIndex == i;
			DrawRect(bSel ? FLinearColor(0.28f, 0.18f, 0.06f, 0.85f) : FLinearColor(0.01f, 0.02f, 0.035f, 0.75f), X, Y, BW, BH);
			Box(X, Y, BW, BH, bSel ? Amber : FLinearColor(1, 1, 1, 0.18f), bSel ? 3.f * S : 1.5f * S);
			if (bSel && GM->bAutoplay)
			{
				Bar(X, Y + BH - 6.f * S, BW, 6.f * S, GM->MenuTimer / ABeaconGameMode::MenuStep, Amber, FLinearColor(0, 0, 0, 0.3f));
			}
			Txt(Items[i], W * 0.5f, Y + 16.f * S, 1.35f, bSel ? Amber : Ink, true);
		}
		Txt(TEXT("Cliquez sur un choix  ·  ou flèches + [ESPACE]"), W * 0.5f, Y0 + 3.f * (BH + 18.f * S) + 30.f * S, 1.05f, Prompt, true, false);
		Txt(TEXT("One Button Game  ·  8DJV105 — TP3"), W * 0.5f, H - 60.f * S, 0.9f, Dim, true, false);
		break;
	}
	case EBeaconPhase::HowTo:
	{
		DrawRect(FLinearColor(0.f, 0.005f, 0.015f, 0.78f), 0, 0, W, H);
		Txt(TEXT("COMMENT JOUER"), W * 0.5f, H * 0.1f, 2.8f, Ink, true);
		const TCHAR* Lines[] = {
			TEXT("Le faisceau du phare tourne tout seul : il révèle les récifs et guide brièvement les navires."),
			TEXT("MAINTENIR [ESPACE] fige le faisceau : un navire dans la lumière file droit vers le port."),
			TEXT("Figer coûte de l'huile. Relâcher la régénère lentement ; chaque navire sauvé rend +25 huile."),
			TEXT("Huile à zéro : le phare s'éteint un instant et ne peut plus être figé avant la recharge."),
			TEXT("Dans le noir, le vent fait dériver les navires vers les récifs. Un naufrage coûte 20 réputation."),
			TEXT("Nuit 4 : des créatures chassent les navires. Figez la lumière sur elles pour les repousser."),
			TEXT("Survivez à 5 nuits. À l'aube, dépensez votre renommée en améliorations du phare."),
		};
		for (int32 i = 0; i < UE_ARRAY_COUNT(Lines); ++i)
		{
			Txt(Lines[i], W * 0.5f, H * 0.26f + i * 62.f * S, 1.15f, i == 1 ? Amber : Ink, true, false);
		}
		if (GM->PhaseTime > 0.6f)
		{
			Txt(TEXT("APPUYER POUR REVENIR AU MENU"), W * 0.5f, H * 0.82f, 1.3f, Prompt, true);
		}
		break;
	}
	case EBeaconPhase::Dawn:
	{
		DrawRect(FLinearColor(0.02f, 0.01f, 0.02f, 0.55f), 0, 0, W, H);
		Txt(TEXT("AUBE"), W * 0.5f, H * 0.16f, 3.6f, Amber, true);
		Txt(FString::Printf(TEXT("La nuit %d est terminée"), GM->Night), W * 0.5f, H * 0.16f + 110.f * S, 1.4f, Ink, true, false);
		for (int32 i = 0; i < 3; ++i)
		{
			Star(W * 0.5f + (i - 1) * 110.f * S, H * 0.45f, 44.f * S, i < GM->LastStars, i < GM->LastStars ? Amber : Dim);
		}
		Txt(FString::Printf(TEXT("Navires sauvés : %d      Naufrages : %d"), GM->Saved, GM->Lost), W * 0.5f, H * 0.56f, 1.3f, Ink, true, false);
		Txt(FString::Printf(TEXT("+%d renommée   (total %d)"), GM->LastRenownGain, GM->Renown), W * 0.5f, H * 0.61f, 1.2f, Green, true, false);
		if (GM->PhaseTime > 1.2f)
		{
			Txt(TEXT("APPUYER POUR CONTINUER"), W * 0.5f, H * 0.78f, 1.3f, Prompt, true);
		}
		break;
	}
	case EBeaconPhase::Upgrade:
	{
		DrawRect(FLinearColor(0.f, 0.005f, 0.015f, 0.7f), 0, 0, W, H);
		Txt(TEXT("ENTRE DEUX NUITS"), W * 0.5f, H * 0.12f, 2.8f, Ink, true);
		Txt(FString::Printf(TEXT("Renommée : %d     ·     Amélioration : %d"), GM->Renown, ABeaconGameMode::UpgradeCost), W * 0.5f, H * 0.12f + 90.f * S, 1.2f, Amber, true, false);
		const TCHAR* Names[4] = { TEXT("Lentille plus large"), TEXT("Réservoir plus grand"), TEXT("Rotation plus rapide"), TEXT("Prendre la mer") };
		const TCHAR* Descs[4] = { TEXT("Cône de lumière +3.5°"), TEXT("Huile max +35"), TEXT("Le faisceau balaie plus vite"), TEXT("Commencer la nuit suivante") };
		const int32 Levels[4] = { GM->UpgLens, GM->UpgTank, GM->UpgSpeed, -1 };
		const float CW = 340.f * S, CH = 220.f * S, Gap = 30.f * S;
		const float X0 = (W - (CW * 4 + Gap * 3)) * 0.5f, Y0 = H * 0.36f;
		for (int32 i = 0; i < 4; ++i)
		{
			const float X = X0 + i * (CW + Gap);
			if (Hit(X, Y0, CW, CH))
			{
				GM->HoverIndex = i;
			}
			const bool bSel = GM->UpgradeIndex == i;
			DrawRect(bSel ? FLinearColor(0.25f, 0.17f, 0.06f, 0.85f) : FLinearColor(0.02f, 0.03f, 0.05f, 0.85f), X, Y0, CW, CH);
			Box(X, Y0, CW, CH, bSel ? Amber : FLinearColor(1, 1, 1, 0.2f), bSel ? 4.f * S : 1.5f * S);
			if (bSel && GM->bAutoplay)
			{
				Bar(X, Y0 + CH - 8.f * S, CW, 8.f * S, GM->UpgradeTimer / 1.1f, Amber, FLinearColor(0, 0, 0, 0.3f));
			}
			Txt(Names[i], X + CW * 0.5f, Y0 + 40.f * S, 1.25f, bSel ? Amber : Ink, true);
			Txt(Descs[i], X + CW * 0.5f, Y0 + 100.f * S, 1.0f, Dim, true, false);
			if (Levels[i] >= 0)
			{
				Txt(FString::Printf(TEXT("Niveau %d"), Levels[i]), X + CW * 0.5f, Y0 + 150.f * S, 1.0f, Ink, true, false);
			}
		}
		Txt(TEXT("Cliquez sur une carte  ·  ou flèches + [ESPACE]"), W * 0.5f, Y0 + CH + 60.f * S, 1.15f, Prompt, true, false);
		if (GM->UpgradeFeedbackTime > 0.f)
		{
			Txt(GM->UpgradeFeedback, W * 0.5f, Y0 + CH + 110.f * S, 1.4f, Green, true);
		}
		break;
	}
	case EBeaconPhase::GameOver:
	{
		DrawRect(FLinearColor(0.03f, 0.f, 0.f, 0.6f), 0, 0, W, H);
		Txt(TEXT("LE PHARE S'EST TU"), W * 0.5f, H * 0.3f, 3.4f, Red, true);
		Txt(TEXT("Trop de navires ont sombré. Votre réputation est perdue."), W * 0.5f, H * 0.3f + 110.f * S, 1.3f, Ink, true, false);
		if (GM->PhaseTime > 1.2f)
		{
			Txt(FString::Printf(TEXT("APPUYER POUR REJOUER LA NUIT %d"), GM->Night), W * 0.5f, H * 0.7f, 1.3f, Prompt, true);
		}
		break;
	}
	case EBeaconPhase::Victory:
	{
		DrawRect(FLinearColor(0.02f, 0.015f, 0.01f, 0.55f), 0, 0, W, H);
		Txt(TEXT("L'AUBE SE LÈVE SUR LA BAIE"), W * 0.5f, H * 0.2f, 3.0f, Amber, true);
		Txt(FString::Printf(TEXT("5 nuits survécues  ·  %d navires sauvés  ·  %d naufrages"), GM->TotalSaved, GM->TotalLost), W * 0.5f, H * 0.2f + 100.f * S, 1.3f, Ink, true, false);
		for (int32 n = 0; n < GM->StarsPerNight.Num(); ++n)
		{
			const float Y = H * 0.42f + n * 56.f * S;
			Txt(FString::Printf(TEXT("Nuit %d"), n + 1), W * 0.5f - 200.f * S, Y - 14.f * S, 1.1f, Dim, false, false);
			for (int32 i = 0; i < 3; ++i)
			{
				Star(W * 0.5f + i * 60.f * S, Y, 20.f * S, i < GM->StarsPerNight[n], i < GM->StarsPerNight[n] ? Amber : Dim);
			}
		}
		Txt(TEXT("Merci d'avoir gardé la lumière."), W * 0.5f, H * 0.85f, 1.2f, Prompt, true, false);
		break;
	}
	default:
		break;
	}
}
