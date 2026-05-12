#include "PointPlacerControlLibrary.h"

#include "PointPlacerControlGeneratedActor.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "DesktopPlatformModule.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Selection.h"
#include "Framework/Application/SlateApplication.h"
#include "IDesktopPlatform.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/MessageDialog.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ScopedTransaction.h"
#include "UObject/Package.h"
#include "UObject/SoftObjectPath.h"

DEFINE_LOG_CATEGORY_STATIC(LogPointPlacerControl, Log, All);

float UPointPlacerControlLibrary::GetUnitToUnrealCentimeterScale(EPointUnit Unit)
{
    switch (Unit)
    {
    case EPointUnit::Millimeter:
        return 0.1f;
    case EPointUnit::Centimeter:
        return 1.0f;
    case EPointUnit::Decimeter:
        return 10.0f;
    case EPointUnit::Meter:
        return 100.0f;
    default:
        return 0.1f;
    }
}

FString UPointPlacerControlLibrary::GetUnitLabel(EPointUnit Unit)
{
    switch (Unit)
    {
    case EPointUnit::Millimeter:
        return TEXT("mm");
    case EPointUnit::Centimeter:
        return TEXT("cm");
    case EPointUnit::Decimeter:
        return TEXT("dm");
    case EPointUnit::Meter:
        return TEXT("m");
    default:
        return TEXT("mm");
    }
}

bool UPointPlacerControlLibrary::MeasureStaticMesh(UStaticMesh* StaticMesh, EPointUnit OutputUnit, FVector& OutSize)
{
    OutSize = FVector::ZeroVector;

    if (!IsValid(StaticMesh))
    {
        return false;
    }

    const FBoxSphereBounds Bounds = StaticMesh->GetBounds();
    const FVector SizeCm = Bounds.BoxExtent * 2.0f;
    const float UnitToCm = GetUnitToUnrealCentimeterScale(OutputUnit);

    if (UnitToCm <= KINDA_SMALL_NUMBER)
    {
        return false;
    }

    OutSize = SizeCm / UnitToCm;
    return true;
}

bool UPointPlacerControlLibrary::MeasureSelectedSceneStaticMeshes(EPointUnit OutputUnit, FVector& OutSize)
{
    OutSize = FVector::ZeroVector;

#if WITH_EDITOR
    if (!GEditor)
    {
        return false;
    }

    UStaticMeshComponent* TargetComponent = nullptr;

    auto TryUseStaticMeshComponent = [&TargetComponent](UStaticMeshComponent* Component)
    {
        if (!TargetComponent && IsValid(Component) && Component->GetStaticMesh())
        {
            TargetComponent = Component;
        }
    };

    if (USelection* SelectedComponents = GEditor->GetSelectedComponents())
    {
        for (FSelectionIterator It(*SelectedComponents); It && !TargetComponent; ++It)
        {
            TryUseStaticMeshComponent(Cast<UStaticMeshComponent>(*It));
        }
    }

    if (!TargetComponent)
    {
        if (USelection* SelectedActors = GEditor->GetSelectedActors())
        {
            for (FSelectionIterator It(*SelectedActors); It && !TargetComponent; ++It)
            {
                AActor* Actor = Cast<AActor>(*It);
                if (!Actor)
                {
                    continue;
                }

                TArray<UStaticMeshComponent*> MeshComponents;
                Actor->GetComponents<UStaticMeshComponent>(MeshComponents);
                for (UStaticMeshComponent* Component : MeshComponents)
                {
                    TryUseStaticMeshComponent(Component);
                    if (TargetComponent)
                    {
                        break;
                    }
                }
            }
        }
    }

    if (!TargetComponent || !TargetComponent->GetStaticMesh())
    {
        return false;
    }

    const float UnitToCm = GetUnitToUnrealCentimeterScale(OutputUnit);
    if (UnitToCm <= KINDA_SMALL_NUMBER)
    {
        return false;
    }

    // Measure the selected mesh in its own local axes after scale, not as a world-space AABB.
    // This keeps Length/Width/Height consistent with the DataTable even when random Z rotation is enabled.
    const FVector SourceSizeCm = TargetComponent->GetStaticMesh()->GetBounds().BoxExtent * 2.0f;
    const FVector ComponentScale = TargetComponent->GetComponentScale();
    const FVector AbsScale(
        FMath::Abs(ComponentScale.X),
        FMath::Abs(ComponentScale.Y),
        FMath::Abs(ComponentScale.Z));

    OutSize = FVector(
        SourceSizeCm.X * AbsScale.X,
        SourceSizeCm.Y * AbsScale.Y,
        SourceSizeCm.Z * AbsScale.Z) / UnitToCm;

    return true;
#else
    return false;
#endif
}

static FString SanitizeObjectName(const FString& InName)
{
    FString Result = InName.TrimStartAndEnd();
    for (int32 Index = 0; Index < Result.Len(); ++Index)
    {
        const TCHAR Ch = Result[Index];
        const bool bUnsafe = FChar::IsWhitespace(Ch)
            || Ch == TEXT('/') || Ch == TEXT('\\') || Ch == TEXT(':') || Ch == TEXT(';')
            || Ch == TEXT(',') || Ch == TEXT('.') || Ch == TEXT('"') || Ch == TEXT('\'')
            || Ch == TEXT('[') || Ch == TEXT(']') || Ch == TEXT('(') || Ch == TEXT(')')
            || Ch == TEXT('{') || Ch == TEXT('}') || Ch == TEXT('|') || Ch == TEXT('*')
            || Ch == TEXT('?') || Ch == TEXT('!') || Ch == TEXT('@') || Ch == TEXT('#')
            || Ch == TEXT('$') || Ch == TEXT('%') || Ch == TEXT('^') || Ch == TEXT('&')
            || Ch == TEXT('+') || Ch == TEXT('=');
        if (bUnsafe)
        {
            Result[Index] = TEXT('_');
        }
    }

    while (Result.Contains(TEXT("__")))
    {
        Result.ReplaceInline(TEXT("__"), TEXT("_"));
    }

    Result.RemoveFromStart(TEXT("_"));
    Result.RemoveFromEnd(TEXT("_"));

    if (Result.IsEmpty())
    {
        Result = TEXT("PPCPoint");
    }

    return Result;
}


static FVector GetStaticMeshLocalSizeCm(UStaticMesh* Mesh)
{
    if (!Mesh)
    {
        return FVector::ZeroVector;
    }

    // Use the same source bounds basis that UE uses for StaticMeshComponent bounds.
    // This makes generated scaled actor dimensions match the DataTable values when measured in the plugin.
    const FBoxSphereBounds Bounds = Mesh->GetBounds();
    FVector MeshSizeCm = Bounds.BoxExtent * 2.0f;

    // Fallback for unusual assets whose runtime bounds are not initialized.
    if (MeshSizeCm.X <= KINDA_SMALL_NUMBER || MeshSizeCm.Y <= KINDA_SMALL_NUMBER || MeshSizeCm.Z <= KINDA_SMALL_NUMBER)
    {
        const FBox LocalBox = Mesh->GetBoundingBox();
        MeshSizeCm = LocalBox.GetSize();
    }

    return MeshSizeCm;
}

static FVector CalculateScaleFromTargetSizeCm(UStaticMesh* Mesh, const FVector& TargetSizeCm)
{
    if (!Mesh)
    {
        return FVector::OneVector;
    }

    const FVector MeshSizeCm = GetStaticMeshLocalSizeCm(Mesh);

    FVector Scale = FVector::OneVector;
    Scale.X = MeshSizeCm.X > KINDA_SMALL_NUMBER && TargetSizeCm.X > KINDA_SMALL_NUMBER ? TargetSizeCm.X / MeshSizeCm.X : 1.0f;
    Scale.Y = MeshSizeCm.Y > KINDA_SMALL_NUMBER && TargetSizeCm.Y > KINDA_SMALL_NUMBER ? TargetSizeCm.Y / MeshSizeCm.Y : 1.0f;
    Scale.Z = MeshSizeCm.Z > KINDA_SMALL_NUMBER && TargetSizeCm.Z > KINDA_SMALL_NUMBER ? TargetSizeCm.Z / MeshSizeCm.Z : 1.0f;
    return Scale;
}

static bool IsValidTargetSizeCm(const FVector& TargetSizeCm)
{
    return TargetSizeCm.X > KINDA_SMALL_NUMBER
        && TargetSizeCm.Y > KINDA_SMALL_NUMBER
        && TargetSizeCm.Z > KINDA_SMALL_NUMBER;
}

static void ClearPreviousGeneratedActors(UWorld* World, FName Tag)
{
    if (!World || Tag.IsNone())
    {
        return;
    }

    TArray<AActor*> ActorsToDelete;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        AActor* Actor = *It;
        if (Actor && Actor->Tags.Contains(Tag))
        {
            ActorsToDelete.Add(Actor);
        }
    }

    for (AActor* Actor : ActorsToDelete)
    {
        World->EditorDestroyActor(Actor, true);
    }
}

static FString MakeUniqueActorLabel(UWorld* World, const FString& DesiredLabel, TSet<FString>& ReservedLabels)
{
    FString BaseLabel = DesiredLabel.TrimStartAndEnd();
    if (BaseLabel.IsEmpty())
    {
        BaseLabel = TEXT("PPC");
    }

    auto LabelExists = [World, &ReservedLabels](const FString& Candidate) -> bool
    {
        if (ReservedLabels.Contains(Candidate))
        {
            return true;
        }

        for (TActorIterator<AActor> It(World); It; ++It)
        {
            AActor* Actor = *It;
            if (Actor && Actor->GetActorLabel() == Candidate)
            {
                return true;
            }
        }
        return false;
    };

    if (!LabelExists(BaseLabel))
    {
        ReservedLabels.Add(BaseLabel);
        return BaseLabel;
    }

    int32 Suffix = 1;
    while (true)
    {
        const FString Candidate = FString::Printf(TEXT("%s_%d"), *BaseLabel, Suffix);
        if (!LabelExists(Candidate))
        {
            ReservedLabels.Add(Candidate);
            return Candidate;
        }
        ++Suffix;
    }
}

static FString MakeUniqueComponentObjectName(UObject* Outer, const FString& DesiredName, TSet<FString>& ReservedNames)
{
    const FString BaseName = SanitizeObjectName(DesiredName);

    auto NameExists = [Outer, &ReservedNames](const FString& Candidate) -> bool
    {
        if (ReservedNames.Contains(Candidate))
        {
            return true;
        }
        return FindObjectFast<UObject>(Outer, FName(*Candidate)) != nullptr;
    };

    if (!NameExists(BaseName))
    {
        ReservedNames.Add(BaseName);
        return BaseName;
    }

    int32 Suffix = 1;
    while (true)
    {
        const FString Candidate = FString::Printf(TEXT("%s_%d"), *BaseName, Suffix);
        if (!NameExists(Candidate))
        {
            ReservedNames.Add(Candidate);
            return Candidate;
        }
        ++Suffix;
    }
}

static bool FindGroundZByCollision(UWorld* World, const FVector& BaseWorldLocationCm, AActor* ActorToIgnore, FName GeneratedActorTag, float& OutGroundZ)
{
    if (!World)
    {
        return false;
    }

    FCollisionQueryParams QueryParams(FName(TEXT("BichunteaPPCGroundTrace")), true);

    if (ActorToIgnore)
    {
        QueryParams.AddIgnoredActor(ActorToIgnore);
    }

    for (TActorIterator<AActor> It(World); It; ++It)
    {
        AActor* ExistingActor = *It;
        if (ExistingActor && ExistingActor != ActorToIgnore && ExistingActor->Tags.Contains(GeneratedActorTag))
        {
            QueryParams.AddIgnoredActor(ExistingActor);
        }
    }

    const FVector TraceStart(BaseWorldLocationCm.X, BaseWorldLocationCm.Y, BaseWorldLocationCm.Z + 1000000.0f);
    const FVector TraceEnd(BaseWorldLocationCm.X, BaseWorldLocationCm.Y, BaseWorldLocationCm.Z - 1000000.0f);

    FHitResult Hit;
    if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_WorldStatic, QueryParams))
    {
        OutGroundZ = Hit.ImpactPoint.Z;
        return true;
    }

    if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
    {
        OutGroundZ = Hit.ImpactPoint.Z;
        return true;
    }

    return false;
}

static float CalculatePivotZForBottomOnGround(UStaticMesh* Mesh, const FVector& MeshScale, float GroundZ)
{
    if (!Mesh)
    {
        return GroundZ;
    }

    const FBoxSphereBounds Bounds = Mesh->GetBounds();
    const float LocalBottomZ = Bounds.Origin.Z - Bounds.BoxExtent.Z;
    return GroundZ - LocalBottomZ * MeshScale.Z;
}

static bool ValidateDataTable(UDataTable* DataTable, UScriptStruct* RequiredStruct, const FText& ErrorText)
{
    if (!DataTable || DataTable->GetRowStruct() != RequiredStruct)
    {
        FMessageDialog::Open(EAppMsgType::Ok, ErrorText);
        return false;
    }
    return true;
}

int32 UPointPlacerControlLibrary::ImportDataTablesAndPlaceStaticMeshes(const FPointPlacerControlOptions& Options)
{
#if WITH_EDITOR
    if (!GEditor)
    {
        return 0;
    }

    UWorld* World = GEditor->GetEditorWorldContext().World();
    if (!World)
    {
        return 0;
    }

    if (!ValidateDataTable(
            Options.PointDataTable,
            FBichunteaPPCPointRow::StaticStruct(),
            NSLOCTEXT("PointPlacerControl", "PointDataTableInvalid", "Please select a valid Point DataTable. Required row struct: FBichunteaPPCPointRow.")))
    {
        return 0;
    }

    if (!ValidateDataTable(
            Options.MeshDataTable,
            FBichunteaPPCMeshRow::StaticStruct(),
            NSLOCTEXT("PointPlacerControl", "MeshDataTableInvalid", "Please select a valid Mesh/Size DataTable. Required row struct: FBichunteaPPCMeshRow.")))
    {
        return 0;
    }

    TMap<FString, const FBichunteaPPCMeshRow*> MeshRowsByName;
    for (const FName& RowName : Options.MeshDataTable->GetRowNames())
    {
        const FBichunteaPPCMeshRow* MeshRow = Options.MeshDataTable->FindRow<FBichunteaPPCMeshRow>(RowName, TEXT("BichunteaPPCMeshTable"));
        if (!MeshRow)
        {
            continue;
        }

        const FString EffectiveName = MeshRow->Name.TrimStartAndEnd();
        if (!EffectiveName.IsEmpty())
        {
            MeshRowsByName.Add(EffectiveName, MeshRow);
        }
        else
        {
            UE_LOG(LogPointPlacerControl, Warning, TEXT("Mesh/size DataTable row %s has empty Name and will be skipped."), *RowName.ToString());
        }
    }

    if (MeshRowsByName.Num() == 0)
    {
        FMessageDialog::Open(EAppMsgType::Ok,
            NSLOCTEXT("PointPlacerControl", "MeshTableEmpty", "The Mesh/Size DataTable has no valid rows."));
        return 0;
    }

    const FScopedTransaction Transaction(
        NSLOCTEXT("PointPlacerControl", "PlacePPCMeshes", "Place PPC Static Mesh Child Actors"));

    if (Options.bClearPrevious)
    {
        ClearPreviousGeneratedActors(World, Options.GeneratedActorTag);
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.ObjectFlags = RF_Transactional;

    APointPlacerControlGeneratedActor* ControlActor = World->SpawnActor<APointPlacerControlGeneratedActor>(
        APointPlacerControlGeneratedActor::StaticClass(),
        FVector::ZeroVector,
        FRotator::ZeroRotator,
        SpawnParams);

    if (!ControlActor)
    {
        return 0;
    }

    ControlActor->Modify();
    ControlActor->Tags.Add(Options.GeneratedActorTag);
    ControlActor->SetFolderPath(FName(TEXT("PPC")));

    TSet<FString> ReservedActorLabels;
    const FString UniqueControlActorLabel = MakeUniqueActorLabel(World, Options.ControlActorLabel, ReservedActorLabels);
    ControlActor->SetActorLabel(UniqueControlActorLabel);

    const float CoordinateToCm = GetUnitToUnrealCentimeterScale(Options.PointCoordinateUnit);
    const float MeshSizeToCm = GetUnitToUnrealCentimeterScale(Options.MeshSizeUnit);

    FRandomStream RandomStream(Options.RandomSeed);
    TSet<FString> ReservedChildActorLabels;

    int32 CreatedChildActorCount = 0;
    int32 SkippedCount = 0;

    for (const FName& RowName : Options.PointDataTable->GetRowNames())
    {
        const FBichunteaPPCPointRow* Point = Options.PointDataTable->FindRow<FBichunteaPPCPointRow>(RowName, TEXT("BichunteaPPCPointTable"));
        if (!Point)
        {
            ++SkippedCount;
            continue;
        }

        const FString PointName = Point->Name.TrimStartAndEnd();
        if (PointName.IsEmpty())
        {
            ++SkippedCount;
            UE_LOG(LogPointPlacerControl, Warning, TEXT("Point DataTable row %s has empty Name and will be skipped."), *RowName.ToString());
            continue;
        }

        const FBichunteaPPCMeshRow* const* MeshRowPtr = MeshRowsByName.Find(PointName);
        if (!MeshRowPtr || !(*MeshRowPtr))
        {
            ++SkippedCount;
            UE_LOG(LogPointPlacerControl, Warning, TEXT("No matching mesh/size row for point name: %s"), *PointName);
            continue;
        }

        const FBichunteaPPCMeshRow* MeshRow = *MeshRowPtr;
        UStaticMesh* MeshToUse = MeshRow->StaticMesh.LoadSynchronous();
        if (!MeshToUse)
        {
            ++SkippedCount;
            UE_LOG(LogPointPlacerControl, Warning, TEXT("Mesh/size row has no valid Static Mesh for name: %s"), *PointName);
            continue;
        }

        const FVector TargetSizeCm(
            MeshRow->Length * MeshSizeToCm,
            MeshRow->Width * MeshSizeToCm,
            MeshRow->Height * MeshSizeToCm);
        const FVector MeshScale = CalculateScaleFromTargetSizeCm(MeshToUse, TargetSizeCm);

        const FVector LocalLocationCm(
            Point->X * CoordinateToCm,
            Point->Y * CoordinateToCm,
            Point->Z * CoordinateToCm);

        float Yaw = 0.0f;
        if (Options.bRandomYaw)
        {
            Yaw = RandomStream.FRandRange(0.0f, 360.0f);
        }

        if (!IsValidTargetSizeCm(TargetSizeCm))
        {
            ++SkippedCount;
            UE_LOG(LogPointPlacerControl, Warning, TEXT("Mesh/size row has invalid Length/Width/Height for name: %s"), *PointName);
            continue;
        }

        const FString UniqueChildLabel = MakeUniqueActorLabel(World, SanitizeObjectName(PointName), ReservedChildActorLabels);
        const FRotator RelativeRotation(0.0f, Yaw, 0.0f);

        AStaticMeshActor* MeshActor = World->SpawnActor<AStaticMeshActor>(
            AStaticMeshActor::StaticClass(),
            ControlActor->GetActorLocation(),
            ControlActor->GetActorRotation(),
            SpawnParams);

        if (!MeshActor)
        {
            ++SkippedCount;
            continue;
        }

        MeshActor->Modify();
        MeshActor->SetActorLabel(UniqueChildLabel);
        MeshActor->Tags.Add(Options.GeneratedActorTag);
        MeshActor->Tags.Add(FName(*SanitizeObjectName(PointName)));
        MeshActor->SetFolderPath(FName(TEXT("PPC")));

        UStaticMeshComponent* MeshComponent = MeshActor->GetStaticMeshComponent();
        if (MeshComponent)
        {
            MeshComponent->Modify();
            MeshComponent->SetStaticMesh(MeshToUse);
            MeshComponent->SetMobility(EComponentMobility::Movable);
            MeshComponent->ComponentTags.Add(Options.GeneratedActorTag);
            MeshComponent->ComponentTags.Add(FName(*SanitizeObjectName(PointName)));
        }

        MeshActor->AttachToActor(ControlActor, FAttachmentTransformRules::KeepRelativeTransform);
        MeshActor->SetActorRelativeLocation(LocalLocationCm, false, nullptr, ETeleportType::TeleportPhysics);
        MeshActor->SetActorRelativeRotation(RelativeRotation, false, nullptr, ETeleportType::TeleportPhysics);
        if (USceneComponent* RootComponent = MeshActor->GetRootComponent())
        {
            RootComponent->SetRelativeScale3D(MeshScale);
            RootComponent->UpdateComponentToWorld();
        }
        else
        {
            MeshActor->SetActorScale3D(MeshScale);
        }
        MeshActor->MarkPackageDirty();

        ++CreatedChildActorCount;
    }

    if (CreatedChildActorCount == 0)
    {
        World->EditorDestroyActor(ControlActor, true);
    }
    else
    {
        ControlActor->MarkPackageDirty();
    }

    const FText ResultText = FText::Format(
        NSLOCTEXT("PointPlacerControl", "GenerationResult", "Created 1 controller Actor and {0} child StaticMeshActor(s). Skipped {1} row(s)."),
        FText::AsNumber(CreatedChildActorCount),
        FText::AsNumber(SkippedCount));
    FMessageDialog::Open(EAppMsgType::Ok, ResultText);

    return CreatedChildActorCount;
#else
    return 0;
#endif
}

static FString MakeUniquePackageName(const FString& BasePackageName)
{
    FString Candidate = BasePackageName;
    int32 Suffix = 1;
    while (FPackageName::DoesPackageExist(Candidate))
    {
        Candidate = FString::Printf(TEXT("%s_%d"), *BasePackageName, Suffix);
        ++Suffix;
    }
    return Candidate;
}

static UDataTable* CreateDataTableAsset(const FString& BasePackageName, UScriptStruct* RowStruct, FString& OutObjectPath)
{
    const FString PackageName = MakeUniquePackageName(BasePackageName);
    const FString AssetName = FPackageName::GetLongPackageAssetName(PackageName);

    UPackage* Package = CreatePackage(*PackageName);
    if (!Package)
    {
        return nullptr;
    }

    UDataTable* DataTable = NewObject<UDataTable>(Package, UDataTable::StaticClass(), FName(*AssetName), RF_Public | RF_Standalone | RF_Transactional);
    if (!DataTable)
    {
        return nullptr;
    }

    DataTable->RowStruct = RowStruct;
    FAssetRegistryModule::AssetCreated(DataTable);
    Package->MarkPackageDirty();
    OutObjectPath = DataTable->GetPathName();
    return DataTable;
}

bool UPointPlacerControlLibrary::CreateReferenceDataTables(FString& OutPointDataTablePath, FString& OutMeshDataTablePath)
{
#if WITH_EDITOR
    OutPointDataTablePath.Reset();
    OutMeshDataTablePath.Reset();

    UDataTable* PointTable = CreateDataTableAsset(
        TEXT("/Game/PPC/DT_PPC_Point_Reference"),
        FBichunteaPPCPointRow::StaticStruct(),
        OutPointDataTablePath);

    UDataTable* MeshTable = CreateDataTableAsset(
        TEXT("/Game/PPC/DT_PPC_MeshSize_Reference"),
        FBichunteaPPCMeshRow::StaticStruct(),
        OutMeshDataTablePath);

    if (!PointTable || !MeshTable)
    {
        FMessageDialog::Open(EAppMsgType::Ok,
            NSLOCTEXT("PointPlacerControl", "CreateRefFailed", "Failed to create reference DataTables."));
        return false;
    }

    FBichunteaPPCPointRow P001;
    P001.Name = TEXT("P001");
    P001.X = 0.0f;
    P001.Y = 0.0f;
    P001.Z = 0.0f;
    PointTable->AddRow(FName(TEXT("Row_001")), P001);

    FBichunteaPPCPointRow P002;
    P002.Name = TEXT("P002");
    P002.X = 1000.0f;
    P002.Y = 0.0f;
    P002.Z = 0.0f;
    PointTable->AddRow(FName(TEXT("Row_002")), P002);

    FBichunteaPPCMeshRow M001;
    M001.Name = TEXT("P001");
    M001.Length = 1000.0f;
    M001.Width = 1000.0f;
    M001.Height = 3000.0f;
    MeshTable->AddRow(FName(TEXT("Row_001")), M001);

    FBichunteaPPCMeshRow M002;
    M002.Name = TEXT("P002");
    M002.Length = 800.0f;
    M002.Width = 800.0f;
    M002.Height = 2500.0f;
    MeshTable->AddRow(FName(TEXT("Row_002")), M002);

    PointTable->MarkPackageDirty();
    MeshTable->MarkPackageDirty();

    if (GEditor)
    {
        TArray<UObject*> ObjectsToSync;
        ObjectsToSync.Add(PointTable);
        ObjectsToSync.Add(MeshTable);
        GEditor->SyncBrowserToObjects(ObjectsToSync);
    }

    const FText Message = FText::Format(
        NSLOCTEXT("PointPlacerControl", "ReferenceDataTablesCreated", "Reference DataTables created under /Game/PPC/. Please assign Static Mesh values in the mesh/size table and save both assets.\n\nPoint table: {0}\nMesh/size table: {1}"),
        FText::FromString(OutPointDataTablePath),
        FText::FromString(OutMeshDataTablePath));
    FMessageDialog::Open(EAppMsgType::Ok, Message);

    return true;
#else
    return false;
#endif
}


static FString QuoteCsvCell(const FString& InCell)
{
    FString Cell = InCell;
    const bool bNeedsQuotes = Cell.Contains(TEXT(",")) || Cell.Contains(TEXT("\"")) || Cell.Contains(TEXT("\n")) || Cell.Contains(TEXT("\r"));
    Cell.ReplaceInline(TEXT("\""), TEXT("\"\""));
    return bNeedsQuotes ? FString::Printf(TEXT("\"%s\""), *Cell) : Cell;
}

static TArray<FString> ParseCsvLineSimple(const FString& Line)
{
    TArray<FString> Cells;
    FString Current;
    bool bInQuotes = false;

    for (int32 Index = 0; Index < Line.Len(); ++Index)
    {
        const TCHAR Ch = Line[Index];
        if (Ch == TEXT('"'))
        {
            if (bInQuotes && Index + 1 < Line.Len() && Line[Index + 1] == TEXT('"'))
            {
                Current.AppendChar(TEXT('"'));
                ++Index;
            }
            else
            {
                bInQuotes = !bInQuotes;
            }
        }
        else if (Ch == TEXT(',') && !bInQuotes)
        {
            Cells.Add(Current.TrimStartAndEnd());
            Current.Reset();
        }
        else
        {
            Current.AppendChar(Ch);
        }
    }

    Cells.Add(Current.TrimStartAndEnd());
    return Cells;
}

static bool SaveCsvWithDialog(const FString& SuggestedFileName, const FString& CsvText)
{
    IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
    if (!DesktopPlatform)
    {
        return false;
    }

    const void* ParentWindowHandle = nullptr;
    if (FSlateApplication::IsInitialized())
    {
        ParentWindowHandle = FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr);
    }

    TArray<FString> OutFiles;
    const bool bPicked = DesktopPlatform->SaveFileDialog(
        ParentWindowHandle,
        TEXT("Export CSV"),
        FPaths::ProjectDir(),
        SuggestedFileName,
        TEXT("CSV files (*.csv)|*.csv"),
        EFileDialogFlags::None,
        OutFiles);

    if (!bPicked || OutFiles.Num() == 0)
    {
        return false;
    }

    FString OutputPath = OutFiles[0];
    if (!OutputPath.EndsWith(TEXT(".csv"), ESearchCase::IgnoreCase))
    {
        OutputPath += TEXT(".csv");
    }

    return FFileHelper::SaveStringToFile(CsvText, *OutputPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

static bool LoadCsvWithDialog(FString& OutCsvText)
{
    OutCsvText.Reset();

    IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
    if (!DesktopPlatform)
    {
        return false;
    }

    const void* ParentWindowHandle = nullptr;
    if (FSlateApplication::IsInitialized())
    {
        ParentWindowHandle = FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr);
    }

    TArray<FString> OutFiles;
    const bool bPicked = DesktopPlatform->OpenFileDialog(
        ParentWindowHandle,
        TEXT("Import CSV"),
        FPaths::ProjectDir(),
        TEXT(""),
        TEXT("CSV files (*.csv)|*.csv"),
        EFileDialogFlags::None,
        OutFiles);

    if (!bPicked || OutFiles.Num() == 0)
    {
        return false;
    }

    return FFileHelper::LoadFileToString(OutCsvText, *OutFiles[0]);
}

static FName MakeUniqueDataTableRowName(const FString& SourceName, TSet<FName>& UsedRowNames)
{
    FString BaseName = SanitizeObjectName(SourceName);
    if (BaseName.IsEmpty())
    {
        BaseName = TEXT("Row");
    }

    FName Candidate(*BaseName);
    if (!UsedRowNames.Contains(Candidate))
    {
        UsedRowNames.Add(Candidate);
        return Candidate;
    }

    int32 Suffix = 1;
    while (true)
    {
        Candidate = FName(*FString::Printf(TEXT("%s_%d"), *BaseName, Suffix));
        if (!UsedRowNames.Contains(Candidate))
        {
            UsedRowNames.Add(Candidate);
            return Candidate;
        }
        ++Suffix;
    }
}

bool UPointPlacerControlLibrary::OpenDataTableEditor(UDataTable* DataTable)
{
#if WITH_EDITOR
    if (!IsValid(DataTable) || !GEditor)
    {
        return false;
    }

    if (UAssetEditorSubsystem* AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
    {
        AssetEditorSubsystem->OpenEditorForAsset(DataTable);
        return true;
    }
#endif
    return false;
}

bool UPointPlacerControlLibrary::ExportPointDataTableToCsv(UDataTable* DataTable)
{
#if WITH_EDITOR
    if (!ValidateDataTable(DataTable, FBichunteaPPCPointRow::StaticStruct(),
        NSLOCTEXT("PointPlacerControl", "ExportPointInvalid", "Please select a valid Point DataTable before exporting.")))
    {
        return false;
    }

    FString Csv = TEXT("Name,X,Y,Z\n");
    for (const FName& RowName : DataTable->GetRowNames())
    {
        const FBichunteaPPCPointRow* Row = DataTable->FindRow<FBichunteaPPCPointRow>(RowName, TEXT("ExportPointCsv"));
        if (!Row)
        {
            continue;
        }
        Csv += FString::Printf(TEXT("%s,%g,%g,%g\n"),
            *QuoteCsvCell(Row->Name),
            Row->X,
            Row->Y,
            Row->Z);
    }

    return SaveCsvWithDialog(TEXT("Bichuntea_PPC_PointTable.csv"), Csv);
#else
    return false;
#endif
}

bool UPointPlacerControlLibrary::ExportMeshDataTableToCsv(UDataTable* DataTable)
{
#if WITH_EDITOR
    if (!ValidateDataTable(DataTable, FBichunteaPPCMeshRow::StaticStruct(),
        NSLOCTEXT("PointPlacerControl", "ExportMeshInvalid", "Please select a valid Mesh/Size DataTable before exporting.")))
    {
        return false;
    }

    FString Csv = TEXT("Name,StaticMesh,Length,Width,Height\n");
    for (const FName& RowName : DataTable->GetRowNames())
    {
        const FBichunteaPPCMeshRow* Row = DataTable->FindRow<FBichunteaPPCMeshRow>(RowName, TEXT("ExportMeshCsv"));
        if (!Row)
        {
            continue;
        }
        Csv += FString::Printf(TEXT("%s,%s,%g,%g,%g\n"),
            *QuoteCsvCell(Row->Name),
            *QuoteCsvCell(Row->StaticMesh.ToSoftObjectPath().ToString()),
            Row->Length,
            Row->Width,
            Row->Height);
    }

    return SaveCsvWithDialog(TEXT("Bichuntea_PPC_MeshSizeTable.csv"), Csv);
#else
    return false;
#endif
}

bool UPointPlacerControlLibrary::ImportPointCsvToDataTable(UDataTable* DataTable)
{
#if WITH_EDITOR
    if (!ValidateDataTable(DataTable, FBichunteaPPCPointRow::StaticStruct(),
        NSLOCTEXT("PointPlacerControl", "ImportPointInvalid", "Please select a valid Point DataTable before importing.")))
    {
        return false;
    }

    FString CsvText;
    if (!LoadCsvWithDialog(CsvText))
    {
        return false;
    }

    TArray<FString> Lines;
    CsvText.ParseIntoArrayLines(Lines, false);
    if (Lines.Num() < 2)
    {
        FMessageDialog::Open(EAppMsgType::Ok, NSLOCTEXT("PointPlacerControl", "ImportPointEmpty", "Point CSV has no data rows."));
        return false;
    }

    DataTable->Modify();
    DataTable->EmptyTable();

    TSet<FName> UsedRowNames;
    int32 ImportedCount = 0;
    for (int32 LineIndex = 1; LineIndex < Lines.Num(); ++LineIndex)
    {
        const FString TrimmedLine = Lines[LineIndex].TrimStartAndEnd();
        if (TrimmedLine.IsEmpty())
        {
            continue;
        }

        const TArray<FString> Cells = ParseCsvLineSimple(TrimmedLine);
        if (Cells.Num() < 4)
        {
            continue;
        }

        FBichunteaPPCPointRow Row;
        Row.Name = Cells[0].TrimStartAndEnd();
        Row.X = FCString::Atof(*Cells[1]);
        Row.Y = FCString::Atof(*Cells[2]);
        Row.Z = FCString::Atof(*Cells[3]);

        const FString InternalRowName = FString::Printf(TEXT("Row_%03d"), ImportedCount + 1);
        DataTable->AddRow(MakeUniqueDataTableRowName(InternalRowName, UsedRowNames), Row);
        ++ImportedCount;
    }

    DataTable->PostEditChange();
    DataTable->MarkPackageDirty();

    const FText Message = FText::Format(NSLOCTEXT("PointPlacerControl", "ImportPointDone", "Imported {0} point row(s) into the selected DataTable."), FText::AsNumber(ImportedCount));
    FMessageDialog::Open(EAppMsgType::Ok, Message);
    return ImportedCount > 0;
#else
    return false;
#endif
}

bool UPointPlacerControlLibrary::ImportMeshCsvToDataTable(UDataTable* DataTable)
{
#if WITH_EDITOR
    if (!ValidateDataTable(DataTable, FBichunteaPPCMeshRow::StaticStruct(),
        NSLOCTEXT("PointPlacerControl", "ImportMeshInvalid", "Please select a valid Mesh/Size DataTable before importing.")))
    {
        return false;
    }

    FString CsvText;
    if (!LoadCsvWithDialog(CsvText))
    {
        return false;
    }

    TArray<FString> Lines;
    CsvText.ParseIntoArrayLines(Lines, false);
    if (Lines.Num() < 2)
    {
        FMessageDialog::Open(EAppMsgType::Ok, NSLOCTEXT("PointPlacerControl", "ImportMeshEmpty", "Mesh/Size CSV has no data rows."));
        return false;
    }

    DataTable->Modify();
    DataTable->EmptyTable();

    TSet<FName> UsedRowNames;
    int32 ImportedCount = 0;
    for (int32 LineIndex = 1; LineIndex < Lines.Num(); ++LineIndex)
    {
        const FString TrimmedLine = Lines[LineIndex].TrimStartAndEnd();
        if (TrimmedLine.IsEmpty())
        {
            continue;
        }

        const TArray<FString> Cells = ParseCsvLineSimple(TrimmedLine);
        if (Cells.Num() < 5)
        {
            continue;
        }

        FBichunteaPPCMeshRow Row;
        Row.Name = Cells[0].TrimStartAndEnd();
        Row.StaticMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Cells[1]));
        Row.Length = FCString::Atof(*Cells[2]);
        Row.Width = FCString::Atof(*Cells[3]);
        Row.Height = FCString::Atof(*Cells[4]);

        const FString InternalRowName = FString::Printf(TEXT("Row_%03d"), ImportedCount + 1);
        DataTable->AddRow(MakeUniqueDataTableRowName(InternalRowName, UsedRowNames), Row);
        ++ImportedCount;
    }

    DataTable->PostEditChange();
    DataTable->MarkPackageDirty();

    const FText Message = FText::Format(NSLOCTEXT("PointPlacerControl", "ImportMeshDone", "Imported {0} mesh/size row(s) into the selected DataTable."), FText::AsNumber(ImportedCount));
    FMessageDialog::Open(EAppMsgType::Ok, Message);
    return ImportedCount > 0;
#else
    return false;
#endif
}

int32 UPointPlacerControlLibrary::SnapGeneratedMeshesToGround()
{
#if WITH_EDITOR
    const FName GeneratedActorTag(TEXT("Bichuntea_PPC"));

    if (!GEditor)
    {
        return 0;
    }

    UWorld* World = GEditor->GetEditorWorldContext().World();
    if (!World)
    {
        return 0;
    }

    const FScopedTransaction Transaction(
        NSLOCTEXT("PointPlacerControl", "SnapGeneratedMeshesToGround", "Snap PPC Meshes To Ground"));

    int32 SnappedCount = 0;
    int32 MissedCount = 0;
    int32 ControllerCount = 0;

    for (TActorIterator<APointPlacerControlGeneratedActor> It(World); It; ++It)
    {
        APointPlacerControlGeneratedActor* GeneratedActor = *It;
        if (!GeneratedActor || !GeneratedActor->Tags.Contains(GeneratedActorTag))
        {
            continue;
        }

        ++ControllerCount;
        GeneratedActor->Modify();

        // v15 primary structure: child StaticMeshActor(s) attached below the controller Actor.
        TArray<AActor*> AttachedActors;
        GeneratedActor->GetAttachedActors(AttachedActors);
        for (AActor* ChildActor : AttachedActors)
        {
            AStaticMeshActor* MeshActor = Cast<AStaticMeshActor>(ChildActor);
            if (!MeshActor || !MeshActor->Tags.Contains(GeneratedActorTag))
            {
                continue;
            }

            UStaticMeshComponent* MeshComponent = MeshActor->GetStaticMeshComponent();
            if (!MeshComponent || !MeshComponent->GetStaticMesh())
            {
                continue;
            }

            float GroundZ = 0.0f;
            const FVector CurrentWorldLocation = MeshActor->GetActorLocation();
            if (!FindGroundZByCollision(World, CurrentWorldLocation, GeneratedActor, GeneratedActorTag, GroundZ))
            {
                ++MissedCount;
                continue;
            }

            const float NewPivotWorldZ = CalculatePivotZForBottomOnGround(
                MeshComponent->GetStaticMesh(),
                MeshComponent->GetComponentScale(),
                GroundZ);

            FVector NewWorldLocation = CurrentWorldLocation;
            NewWorldLocation.Z = NewPivotWorldZ;

            MeshActor->Modify();
            MeshActor->SetActorLocation(NewWorldLocation, false, nullptr, ETeleportType::TeleportPhysics);
            MeshActor->MarkPackageDirty();
            ++SnappedCount;
        }

        // Backward compatibility for v14 projects where generated meshes were stored as components.
        TArray<UStaticMeshComponent*> MeshComponents;
        GeneratedActor->GetComponents<UStaticMeshComponent>(MeshComponents);
        for (UStaticMeshComponent* MeshComponent : MeshComponents)
        {
            if (!MeshComponent || !MeshComponent->GetStaticMesh() || !MeshComponent->ComponentTags.Contains(GeneratedActorTag))
            {
                continue;
            }

            float GroundZ = 0.0f;
            const FVector CurrentWorldLocation = MeshComponent->GetComponentLocation();
            if (!FindGroundZByCollision(World, CurrentWorldLocation, GeneratedActor, GeneratedActorTag, GroundZ))
            {
                ++MissedCount;
                continue;
            }

            const float NewPivotWorldZ = CalculatePivotZForBottomOnGround(
                MeshComponent->GetStaticMesh(),
                MeshComponent->GetComponentScale(),
                GroundZ);

            FVector NewWorldLocation = CurrentWorldLocation;
            NewWorldLocation.Z = NewPivotWorldZ;

            MeshComponent->Modify();
            const EComponentMobility::Type OriginalMobility = MeshComponent->Mobility;
            if (OriginalMobility != EComponentMobility::Movable)
            {
                MeshComponent->SetMobility(EComponentMobility::Movable);
            }
            MeshComponent->SetWorldLocation(NewWorldLocation, false, nullptr, ETeleportType::TeleportPhysics);
            if (MeshComponent->Mobility != OriginalMobility)
            {
                MeshComponent->SetMobility(OriginalMobility);
            }
            ++SnappedCount;
        }

        GeneratedActor->MarkPackageDirty();
    }

    const FText ResultText = FText::Format(
        NSLOCTEXT("PointPlacerControl", "SnapResult", "Snapped {0} generated mesh actor/component(s) to collision ground. Checked {1} controller Actor(s). Missed {2} item(s)."),
        FText::AsNumber(SnappedCount),
        FText::AsNumber(ControllerCount),
        FText::AsNumber(MissedCount));
    FMessageDialog::Open(EAppMsgType::Ok, ResultText);

    return SnappedCount;
#else
    return 0;
#endif
}


int32 UPointPlacerControlLibrary::ResetGeneratedMeshesZToControllerZ()
{
#if WITH_EDITOR
    const FName GeneratedActorTag(TEXT("Bichuntea_PPC"));

    if (!GEditor)
    {
        return 0;
    }

    UWorld* World = GEditor->GetEditorWorldContext().World();
    if (!World)
    {
        return 0;
    }

    const FScopedTransaction Transaction(
        NSLOCTEXT("PointPlacerControl", "ResetGeneratedMeshesZToControllerZ", "Reset PPC Generated Mesh Z To Controller Z"));

    int32 ResetCount = 0;
    int32 ControllerCount = 0;

    for (TActorIterator<APointPlacerControlGeneratedActor> It(World); It; ++It)
    {
        APointPlacerControlGeneratedActor* GeneratedActor = *It;
        if (!GeneratedActor || !GeneratedActor->Tags.Contains(GeneratedActorTag))
        {
            continue;
        }

        ++ControllerCount;
        GeneratedActor->Modify();
        const float ControllerWorldZ = GeneratedActor->GetActorLocation().Z;

        TArray<AActor*> AttachedActors;
        GeneratedActor->GetAttachedActors(AttachedActors);
        for (AActor* ChildActor : AttachedActors)
        {
            AStaticMeshActor* MeshActor = Cast<AStaticMeshActor>(ChildActor);
            if (!MeshActor || !MeshActor->Tags.Contains(GeneratedActorTag))
            {
                continue;
            }

            MeshActor->Modify();
            FVector NewWorldLocation = MeshActor->GetActorLocation();
            NewWorldLocation.Z = ControllerWorldZ;
            MeshActor->SetActorLocation(NewWorldLocation, false, nullptr, ETeleportType::TeleportPhysics);
            MeshActor->MarkPackageDirty();
            ++ResetCount;
        }

        // Backward compatibility for older generated component-based projects.
        TArray<UStaticMeshComponent*> MeshComponents;
        GeneratedActor->GetComponents<UStaticMeshComponent>(MeshComponents);
        for (UStaticMeshComponent* MeshComponent : MeshComponents)
        {
            if (!MeshComponent || !MeshComponent->GetStaticMesh() || !MeshComponent->ComponentTags.Contains(GeneratedActorTag))
            {
                continue;
            }

            MeshComponent->Modify();
            const EComponentMobility::Type OriginalMobility = MeshComponent->Mobility;
            if (OriginalMobility != EComponentMobility::Movable)
            {
                MeshComponent->SetMobility(EComponentMobility::Movable);
            }

            FVector NewWorldLocation = MeshComponent->GetComponentLocation();
            NewWorldLocation.Z = ControllerWorldZ;
            MeshComponent->SetWorldLocation(NewWorldLocation, false, nullptr, ETeleportType::TeleportPhysics);

            if (MeshComponent->Mobility != OriginalMobility)
            {
                MeshComponent->SetMobility(OriginalMobility);
            }
            MeshComponent->MarkPackageDirty();
            ++ResetCount;
        }

        GeneratedActor->MarkPackageDirty();
    }

    const FText ResultText = FText::Format(
        NSLOCTEXT("PointPlacerControl", "ResetZResult", "Reset Z for {0} generated mesh actor/component(s). Checked {1} controller Actor(s)."),
        FText::AsNumber(ResetCount),
        FText::AsNumber(ControllerCount));
    FMessageDialog::Open(EAppMsgType::Ok, ResultText);

    return ResetCount;
#else
    return 0;
#endif
}
