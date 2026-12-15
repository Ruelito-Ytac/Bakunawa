#include "MenuUi.h"

namespace MenuUi
{
	TArray<FString> PauseItems(bool bCanRestart)
	{
		TArray<FString> Out = { TEXT("Ituloy · Resume"), TEXT("Mga Setting · Settings") };
		if (bCanRestart)
		{
			Out.Add(TEXT("Ulitin · Restart"));
		}
		Out.Add(TEXT("Bumalik sa Menu · Title"));
		return Out;
	}

	EPauseAct PauseAction(int32 I, bool bCanRestart)
	{
		static const EPauseAct With[] = { EPauseAct::Resume, EPauseAct::Settings, EPauseAct::Restart, EPauseAct::Title };
		static const EPauseAct Without[] = { EPauseAct::Resume, EPauseAct::Settings, EPauseAct::Title };
		if (bCanRestart)
		{
			return I >= 0 && I < 4 ? With[I] : EPauseAct::None;
		}
		return I >= 0 && I < 3 ? Without[I] : EPauseAct::None;
	}

	EPauseAct PauseNav(FPause& P, EUiNav Nav)
	{
		const int32 N = P.bCanRestart ? 4 : 3;
		P.Sel = FMath::Clamp(P.Sel, 0, N - 1);
		switch (Nav)
		{
		case EUiNav::Up: P.Sel = (P.Sel + N - 1) % N; return EPauseAct::None;
		case EUiNav::Down: P.Sel = (P.Sel + 1) % N; return EPauseAct::None;
		case EUiNav::Select: return PauseAction(P.Sel, P.bCanRestart);
		case EUiNav::Back: return EPauseAct::Resume;
		default: return EPauseAct::None;
		}
	}

	FBox2D PauseRect(int32 I, float W)
	{
		const float X = 75.0f, Y = 330.0f + I * 70.0f;   // under the tracker and its toasts
		return FBox2D(FVector2D(X, Y), FVector2D(X + 330.0f, Y + 56.0f));
	}

	int32 HitPause(FVector2D P, float W, bool bCanRestart)
	{
		const int32 N = bCanRestart ? 4 : 3;
		for (int32 I = 0; I < N; ++I)
		{
			if (PauseRect(I, W).IsInsideOrOn(P))
			{
				return I;
			}
		}
		return -1;
	}

	namespace
	{
		constexpr float PANEL_W = 980.0f, PANEL_Y = 150.0f, PANEL_H = 590.0f, PAD = 58.0f, LABEL_W = 236.0f;
		constexpr float ROW_Y[ROWS] = { 262.0f, 398.0f, 470.0f, 542.0f };
		constexpr float ROW_H[ROWS] = { 118.0f, 56.0f, 56.0f, 56.0f };
		constexpr float CARD_W = 196.0f, CARD_GAP = 16.0f;
		constexpr float SEG_W[3] = { 120.0f, 230.0f, 170.0f };
		constexpr float SLIDER_W = 400.0f;

		int32 Wrap(int32 V, int32 N) { return ((V % N) + N) % N; }
	}

	FBox2D SettingsPanel(float W)
	{
		const float X = W * 0.5f - PANEL_W * 0.5f;
		return FBox2D(FVector2D(X, PANEL_Y), FVector2D(X + PANEL_W, PANEL_Y + PANEL_H));
	}

	FBox2D SettingsRow(int32 I, float W)
	{
		const FBox2D P = SettingsPanel(W);
		I = FMath::Clamp(I, 0, ROWS - 1);
		return FBox2D(FVector2D(P.Min.X + PAD - 18.0f, ROW_Y[I]), FVector2D(P.Max.X - PAD + 18.0f, ROW_Y[I] + ROW_H[I]));
	}

	float SettingsControlX(float W)
	{
		return float(SettingsPanel(W).Min.X) + PAD + LABEL_W;
	}

	FBox2D LaneCard(int32 I, float W)
	{
		const float X = SettingsControlX(W) + I * (CARD_W + CARD_GAP), Y = ROW_Y[ROW_LANE] + 8.0f;
		return FBox2D(FVector2D(X, Y), FVector2D(X + CARD_W, Y + ROW_H[ROW_LANE] - 16.0f));
	}

	FBox2D PromptSeg(int32 I, float W)
	{
		float X = SettingsControlX(W);
		for (int32 K = 0; K < I; ++K)
		{
			X += SEG_W[K];
		}
		const float Y = ROW_Y[ROW_PROMPTS] + 8.0f;
		return FBox2D(FVector2D(X, Y), FVector2D(X + SEG_W[FMath::Clamp(I, 0, 2)], Y + 40.0f));
	}

	FBox2D Slider(int32 Row, float W)
	{
		const float X = SettingsControlX(W), Yc = ROW_Y[Row] + ROW_H[Row] * 0.5f;
		return FBox2D(FVector2D(X, Yc - 14.0f), FVector2D(X + SLIDER_W, Yc + 14.0f));
	}

	int32 HitSettings(FVector2D P, float W)
	{
		for (int32 I = 0; I < ROWS; ++I)
		{
			if (SettingsRow(I, W).IsInsideOrOn(P))
			{
				return I;
			}
		}
		return -1;
	}

	bool SettingsNav(FSettingsUi& Ui, Settings::FSettings& S, EUiNav Nav)
	{
		Ui.Row = Wrap(Ui.Row, ROWS);
		int32 Step = 0;
		switch (Nav)
		{
		case EUiNav::Up: Ui.Row = Wrap(Ui.Row - 1, ROWS); return false;
		case EUiNav::Down: Ui.Row = Wrap(Ui.Row + 1, ROWS); return false;
		case EUiNav::Back: return true;
		case EUiNav::Left: Step = -1; break;
		case EUiNav::Select:
			if (Ui.Row == ROW_TIMING || Ui.Row == ROW_VOLUME)
			{
				return false;   // a slider: A / Enter is not "more" (on the timing row A is the pad's natural tap)
			}
			Step = 1;
			break;
		default: Step = 1; break;   // Right
		}
		switch (Ui.Row)
		{
		case ROW_LANE: S.Lane = ELaneStyle(Wrap(int32(S.Lane) + Step, 3)); break;
		case ROW_PROMPTS: S.Prompts = EPrompts(Wrap(int32(S.Prompts) + Step, 3)); break;
		case ROW_TIMING: S.OffsetMs = FMath::Clamp(S.OffsetMs + 10 * Step, -Settings::OFFSET_MAX_MS, Settings::OFFSET_MAX_MS); break;
		default: S.VolumePct = FMath::Clamp(S.VolumePct + 10 * Step, 0, 100); break;
		}
		return false;
	}

	bool SettingsClick(FSettingsUi& Ui, Settings::FSettings& S, FVector2D P, float W)
	{
		const int32 Row = HitSettings(P, W);
		if (Row < 0)
		{
			return false;
		}
		Ui.Row = Row;
		const Settings::FSettings Was = S;
		if (Row == ROW_LANE)
		{
			for (int32 I = 0; I < 3; ++I)
			{
				if (LaneCard(I, W).IsInsideOrOn(P))
				{
					S.Lane = ELaneStyle(I);
				}
			}
		}
		else if (Row == ROW_PROMPTS)
		{
			for (int32 I = 0; I < 3; ++I)
			{
				if (PromptSeg(I, W).IsInsideOrOn(P))
				{
					S.Prompts = EPrompts(I);
				}
			}
		}
		else
		{
			const FBox2D T = Slider(Row, W);
			if (T.ExpandBy(FVector2D(12.0, 6.0)).IsInsideOrOn(P))
			{
				const float F = FMath::Clamp(float((P.X - T.Min.X) / T.GetSize().X), 0.0f, 1.0f);
				if (Row == ROW_TIMING)
				{
					S.OffsetMs = FMath::RoundToInt(FMath::Lerp(-float(Settings::OFFSET_MAX_MS), float(Settings::OFFSET_MAX_MS), F) / 10.0f) * 10;
				}
				else
				{
					S.VolumePct = FMath::RoundToInt(F * 20.0f) * 5;
				}
			}
		}
		return S.Lane != Was.Lane || S.Prompts != Was.Prompts || S.OffsetMs != Was.OffsetMs || S.VolumePct != Was.VolumePct;
	}

	FBox2D GearRect(float W)
	{
		return FBox2D(FVector2D(W - 30.0f - 58.0f, 24.0f), FVector2D(W - 30.0f, 82.0f));
	}

	EClick ClickRole(bool bMenuOrCard, bool bCaptured, bool bResumeArmed)
	{
		if (bMenuOrCard)
		{
			return EClick::Menu;
		}
		return bCaptured && !bResumeArmed ? EClick::Beat : EClick::CaptureOnly;
	}
}
