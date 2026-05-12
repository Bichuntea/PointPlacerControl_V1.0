#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PointPlacerControlGeneratedActor.generated.h"

class USceneComponent;

UCLASS(NotBlueprintable)
class POINTPLACERCONTROLEDITOR_API APointPlacerControlGeneratedActor : public AActor
{
    GENERATED_BODY()

public:
    APointPlacerControlGeneratedActor();

    UPROPERTY(VisibleAnywhere, Category = "Point Placer Control(PPC)")
    TObjectPtr<USceneComponent> GeneratedRoot;
};
