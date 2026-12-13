// The UE5 template mannequins (Manny / Quinn) standing in for the kids and villagers until the Tripo models arrive.
// Assets: /Game/Characters/Mannequins (copied from Engine Templates/TemplateResources/High/Characters).
#pragma once

#include "CoreMinimal.h"

class UAnimSequence;
class USkeletalMesh;
class USkeletalMeshComponent;

namespace Mannequin
{
	/** Mannequin height at scale 1, cm. */
	constexpr float HEIGHT_CM = 180.0f;
	/** Root speed of the jog clip at scale 1, cm/s (for matching the play rate to how fast a villager moves). */
	constexpr float JOG_CM_S = 375.0f;

	USkeletalMesh* Mesh(bool bQuinn);
	/** ABP_Unarmed: idle / walk / jog / jump driven by CharacterMovement. Has a full-body DefaultSlot. */
	UClass* AnimClass();
	UAnimSequence* Idle();
	UAnimSequence* Walk();
	UAnimSequence* Jog();
	UAnimSequence* Fall();
	/** The punch used for banging the pot. */
	UAnimSequence* Bang();

	/** Puts the mesh, facing Unreal +X (the mannequin faces +Y), scaled to HeightM metres. */
	void Dress(USkeletalMeshComponent* C, bool bQuinn, float HeightM);
	/** Paints every material slot in one colour (second slot a shade darker), lit like the rest of the graybox. */
	void Tint(USkeletalMeshComponent* C, UObject* Outer, const FLinearColor& Col);
}
