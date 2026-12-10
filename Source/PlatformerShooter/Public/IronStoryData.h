// Iron March - graphic-novel story panels (opening, between stages, ending), as Data Assets.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "IronStoryData.generated.h"

class UTexture2D;

/** One still panel: an optional picture and a caption. */
USTRUCT(BlueprintType)
struct FIronStoryPanel
{
	GENERATED_BODY()

	/** The caption under the picture. Use new lines (Shift+Enter) to break long text. */
	UPROPERTY(EditAnywhere, Category = "Panel", meta = (MultiLine = true))
	FText Caption;

	/** The panel art. Until there is art, the panel is drawn as a flat colour (Tint). */
	UPROPERTY(EditAnywhere, Category = "Panel")
	TObjectPtr<UTexture2D> Image;

	/** Mood colour of the panel (jungle orange, neon magenta, storm grey...). */
	UPROPERTY(EditAnywhere, Category = "Panel")
	FLinearColor Tint = FLinearColor(0.15f, 0.15f, 0.15f);

	/** Big text in the middle of the panel, e.g. "DAY ONE: ASHES". Optional. */
	UPROPERTY(EditAnywhere, Category = "Panel")
	FText Title;
};

/**
 * A sequence of panels shown full screen. The player presses Jump/Enter to go to the next one.
 * Shown on the frontend level (L_Frontend) between stages, so no stage has to know about story.
 */
UCLASS(BlueprintType)
class PLATFORMERSHOOTER_API UIronStoryData : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Story")
	TArray<FIronStoryPanel> Panels;
};
