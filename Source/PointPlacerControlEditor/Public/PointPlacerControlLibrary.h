#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PointPlacerControlTypes.h"
#include "PointPlacerControlLibrary.generated.h"

UCLASS()
class POINTPLACERCONTROLEDITOR_API UPointPlacerControlLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Point Placer Control")
    static int32 ImportDataTablesAndPlaceStaticMeshes(const FPointPlacerControlOptions& Options);

    UFUNCTION(BlueprintPure, Category = "Point Placer Control")
    static float GetUnitToUnrealCentimeterScale(EPointUnit Unit);

    UFUNCTION(BlueprintPure, Category = "Point Placer Control")
    static FString GetUnitLabel(EPointUnit Unit);

    UFUNCTION(BlueprintCallable, Category = "Point Placer Control")
    static bool MeasureStaticMesh(UStaticMesh* StaticMesh, EPointUnit OutputUnit, FVector& OutSize);

    // Measure the first selected StaticMeshActor or StaticMeshComponent in local axes after scale.
    // This avoids world-space AABB inflation when the actor is rotated.
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Point Placer Control")
    static bool MeasureSelectedSceneStaticMeshes(EPointUnit OutputUnit, FVector& OutSize);

    // Creates two project DataTable assets under /Game/PPC/.
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Point Placer Control")
    static bool CreateReferenceDataTables(FString& OutPointDataTablePath, FString& OutMeshDataTablePath);

    // Open the selected DataTable in Unreal's DataTable editor so users can directly edit rows.
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Point Placer Control")
    static bool OpenDataTableEditor(UDataTable* DataTable);

    // Export/import the custom user-facing CSV formats: Point = Name,X,Y,Z; Mesh = Name,StaticMesh,Length,Width,Height.
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Point Placer Control")
    static bool ExportPointDataTableToCsv(UDataTable* DataTable);

    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Point Placer Control")
    static bool ExportMeshDataTableToCsv(UDataTable* DataTable);

    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Point Placer Control")
    static bool ImportPointCsvToDataTable(UDataTable* DataTable);

    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Point Placer Control")
    static bool ImportMeshCsvToDataTable(UDataTable* DataTable);

    // After generation, snap only Point Placer Control(PPC) generated controller/child actors to collision ground.
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Point Placer Control")
    static int32 SnapGeneratedMeshesToGround();

    // Restore generated child mesh world Z to the controller Actor world Z.
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Point Placer Control")
    static int32 ResetGeneratedMeshesZToControllerZ();
};
