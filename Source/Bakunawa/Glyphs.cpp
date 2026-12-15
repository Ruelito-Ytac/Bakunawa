#include "Glyphs.h"

namespace Glyphs
{
	EDevice Track(EDevice Cur, const FKey& Key, float AnalogAbs)
	{
		if (Key == EKeys::Mouse2D || Key == EKeys::MouseX || Key == EKeys::MouseY)
		{
			return AnalogAbs > 4.0f ? EDevice::KeyboardMouse : Cur;
		}
		if (Key.IsGamepadKey())
		{
			if (Key.IsAxis1D() || Key.IsAxis2D())
			{
				return AnalogAbs > 0.25f ? EDevice::Pad : Cur;
			}
			return EDevice::Pad;
		}
		if (Key.IsValid() && (Key.IsMouseButton() || !Key.IsAnalog()))
		{
			return EDevice::KeyboardMouse;
		}
		return Cur;
	}

	EDevice Effective(EPrompts Setting, EDevice Last)
	{
		switch (Setting)
		{
		case EPrompts::Keyboard: return EDevice::KeyboardMouse;
		case EPrompts::Controller: return EDevice::Pad;
		default: return Last;
		}
	}

	TArray<FGlyph> For(EAction A, EDevice D)
	{
		const bool bPad = D == EDevice::Pad;
		switch (A)
		{
		case EAction::Bang:
			return bPad ? TArray<FGlyph>{ { TEXT("PadRound"), TEXT("X") }, { TEXT("PadTrigger"), TEXT("RT") } }
				: TArray<FGlyph>{ { TEXT("Mouse"), TEXT("LMB") }, { TEXT("KeyCap"), TEXT("J") } };
		case EAction::JumpPull:
			return { bPad ? FGlyph{ TEXT("PadRound"), TEXT("A") } : FGlyph{ TEXT("KeyCap"), TEXT("Space") } };
		case EAction::Pause:
			return { bPad ? FGlyph{ TEXT("PadTrigger"), TEXT("MENU") } : FGlyph{ TEXT("KeyCap"), TEXT("Esc") } };
		case EAction::Back:
			return { bPad ? FGlyph{ TEXT("PadRound"), TEXT("B") } : FGlyph{ TEXT("KeyCap"), TEXT("Esc") } };
		case EAction::Select:
			return { bPad ? FGlyph{ TEXT("PadRound"), TEXT("A") } : FGlyph{ TEXT("KeyCap"), TEXT("Enter") } };
		default:
			return bPad ? TArray<FGlyph>() : TArray<FGlyph>{ { TEXT("KeyCap"), TEXT("Esc") } };
		}
	}

	FString Words(EAction A, EDevice D)
	{
		if (A == EAction::Bang)
		{
			return D == EDevice::Pad ? TEXT("X / RT") : TEXT("CLICK / J");
		}
		TArray<FString> Out;
		for (const FGlyph& G : For(A, D))
		{
			Out.Add(G.Label.ToUpper());
		}
		return FString::Join(Out, TEXT(" / "));
	}

	FString ForDevice(const FString& Line, EDevice D)
	{
		if (D != EDevice::Pad || Line.IsEmpty())
		{
			return Line;
		}
		// longest first, so a short name never eats part of a longer one
		static const TCHAR* Map[][2] = {
			{ TEXT("WASD move · Mouse look · Space jump"), TEXT("Left stick move · Right stick look · A jump") },
			{ TEXT("CLICK / SPACE"), TEXT("A") },
			{ TEXT("CLICK / J"), TEXT("X / RT") },
			{ TEXT("(J / click)"), TEXT("(X / RT)") },
			{ TEXT("Enter / click"), TEXT("A") },
			{ TEXT("   ·   Esc = free the mouse"), TEXT("") },
			{ TEXT("click near"), TEXT("X near") },
			{ TEXT("CLICK:"), TEXT("X:") },
			{ TEXT("CLICK!"), TEXT("X!") },
			{ TEXT("R = "), TEXT("Y = ") },
		};
		FString Out = Line;
		for (const auto& M : Map)
		{
			Out.ReplaceInline(M[0], M[1], ESearchCase::CaseSensitive);
		}
		return Out;
	}

	const TCHAR* ChipKit(const FString& Key, EDevice D)
	{
		if (Key == TEXT("CLICK") || Key == TEXT("LMB"))
		{
			return TEXT("Mouse");
		}
		if (D == EDevice::Pad)
		{
			if (Key == TEXT("RT") || Key == TEXT("LT") || Key == TEXT("RB") || Key == TEXT("LB") || Key == TEXT("MENU"))
			{
				return TEXT("PadTrigger");
			}
			if (Key == TEXT("A") || Key == TEXT("B") || Key == TEXT("X") || Key == TEXT("Y"))
			{
				return TEXT("PadRound");
			}
		}
		return TEXT("KeyCap");
	}

	FKey PadTwin(const FKey& Raw, bool bUiOpen, bool bTitle, bool bEnded)
	{
		const bool bMenus = bUiOpen || bTitle;
		if (Raw == EKeys::Gamepad_DPad_Up) return EKeys::Up;
		if (Raw == EKeys::Gamepad_DPad_Down) return EKeys::Down;
		if (Raw == EKeys::Gamepad_DPad_Left) return EKeys::Left;
		if (Raw == EKeys::Gamepad_DPad_Right) return EKeys::Right;
		if (Raw == EKeys::Gamepad_FaceButton_Bottom) return bMenus ? EKeys::Enter : EKeys::SpaceBar;
		if (Raw == EKeys::Gamepad_FaceButton_Right) return bMenus ? EKeys::Escape : FKey();
		if (Raw == EKeys::Gamepad_FaceButton_Left || Raw == EKeys::Gamepad_RightTrigger) return EKeys::J;
		if (Raw == EKeys::Gamepad_Special_Right) return EKeys::Escape;
		if (Raw == EKeys::Gamepad_FaceButton_Top) return bUiOpen ? FKey() : bTitle ? EKeys::S : bEnded ? EKeys::R : FKey();
		return FKey();
	}
}
