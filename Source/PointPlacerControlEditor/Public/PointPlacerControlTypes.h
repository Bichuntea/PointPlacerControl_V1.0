#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "PointPlacerControlTypes.generated.h"

UENUM(BlueprintType)
enum class EPointUnit : uint8
{
    Millimeter UMETA(DisplayName = "mm"),
    Centimeter UMETA(DisplayName = "cm"),
    Decimeter  UMETA(DisplayName = "dm"),
    Meter      UMETA(DisplayName = "m")
};

// Reference point table row. Create a DataTable using this row struct.
// Data columns: Name, X, Y, Z. The UE DataTable Row Name is an internal key and is not used for matching.
USTRUCT(BlueprintType)
struct FBichunteaPPCPointRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PPC")
    FString Name;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PPC")
    float X = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PPC")
    float Y = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PPC")
    float Z = 0.0f;
};

// Reference mesh/size table row. Create a DataTable using this row struct.
// Data columns: Name, StaticMesh, Length, Width, Height. The UE DataTable Row Name is an internal key and is not used for matching.
USTRUCT(BlueprintType)
struct FBichunteaPPCMeshRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PPC")
    FString Name;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PPC")
    TSoftObjectPtr<UStaticMesh> StaticMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PPC", meta = (ClampMin = "0.0001"))
    float Length = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PPC", meta = (ClampMin = "0.0001"))
    float Width = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PPC", meta = (ClampMin = "0.0001"))
    float Height = 1000.0f;
};

USTRUCT(BlueprintType)
struct FPointPlacerControlOptions
{
    GENERATED_BODY()

    // Project DataTable. Required row struct: FBichunteaPPCPointRow.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Placer Control(PPC)")
    TObjectPtr<UDataTable> PointDataTable = nullptr;

    // Project DataTable. Required row struct: FBichunteaPPCMeshRow.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Placer Control(PPC)")
    TObjectPtr<UDataTable> MeshDataTable = nullptr;

    // Point coordinate input unit. Default is millimeter.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Placer Control(PPC)")
    EPointUnit PointCoordinateUnit = EPointUnit::Millimeter;

    // Mesh length/width/height input unit. Default is millimeter.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Placer Control(PPC)")
    EPointUnit MeshSizeUnit = EPointUnit::Millimeter;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Placer Control(PPC)")
    bool bRandomYaw = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Placer Control(PPC)")
    int32 RandomSeed = 1134405566;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Placer Control(PPC)")
    bool bClearPrevious = true;

    // Only one Actor is created. This is its World Outliner label.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Placer Control(PPC)")
    FString ControlActorLabel = TEXT("PPC");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Placer Control(PPC)")
    FName GeneratedActorTag = TEXT("Bichuntea_PPC");
};
