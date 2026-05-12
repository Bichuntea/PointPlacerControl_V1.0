#include "PointPlacerControlGeneratedActor.h"

#include "Components/SceneComponent.h"

APointPlacerControlGeneratedActor::APointPlacerControlGeneratedActor()
{
    GeneratedRoot = CreateDefaultSubobject<USceneComponent>(TEXT("GeneratedRoot"));
    RootComponent = GeneratedRoot;
    GeneratedRoot->SetMobility(EComponentMobility::Movable);
}
