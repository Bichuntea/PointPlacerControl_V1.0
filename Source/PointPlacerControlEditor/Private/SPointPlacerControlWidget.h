#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "PointPlacerControlTypes.h"

class UDataTable;
struct FAssetData;

enum class EBichunteaPPCLanguage : uint8
{
    Chinese,
    English
};

struct FPointUnitOption
{
    FPointUnitOption(EPointUnit InUnit, const FString& InLabel)
        : Unit(InUnit)
        , Label(InLabel)
    {
    }

    EPointUnit Unit;
    FString Label;
};

struct FPointLanguageOption
{
    FPointLanguageOption(EBichunteaPPCLanguage InLanguage, const FString& InLabel)
        : Language(InLanguage)
        , Label(InLabel)
    {
    }

    EBichunteaPPCLanguage Language;
    FString Label;
};

class SPointPlacerControlWidget : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SPointPlacerControlWidget) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

private:
    void InitializeOptions();

    FText Tr(const TCHAR* Chinese, const TCHAR* English) const;
    TSharedRef<STextBlock> MakeLabel(const TCHAR* Chinese, const TCHAR* English) const;

    TSharedRef<SWidget> MakeLanguageComboBox();
    TSharedRef<SWidget> GenerateLanguageOptionWidget(TSharedPtr<FPointLanguageOption> InOption) const;

    TSharedRef<SWidget> MakeUnitComboBox(
        TSharedPtr<FPointUnitOption>* SelectedOptionPtr,
        TFunction<void(TSharedPtr<FPointUnitOption>)> OnChanged);
    TSharedRef<SWidget> GenerateUnitOptionWidget(TSharedPtr<FPointUnitOption> InOption) const;
    FText GetUnitText(TSharedPtr<FPointUnitOption> InOption) const;

    void OnPointDataTableChanged(const FAssetData& AssetData);
    void OnMeshDataTableChanged(const FAssetData& AssetData);
    FString GetPointDataTableObjectPath() const;
    FString GetMeshDataTableObjectPath() const;
    TSharedRef<SWidget> MakePointDataTablePanel();
    TSharedRef<SWidget> MakeMeshDataTablePanel();

    FReply CreateReferenceDataTables();
    FReply OpenPointDataTableEditor();
    FReply OpenMeshDataTableEditor();
    FReply ImportPointCsv();
    FReply ExportPointCsv();
    FReply ImportMeshCsv();
    FReply ExportMeshCsv();
    FReply GenerateMeshes();
    FReply SnapGeneratedMeshesToGround();
    FReply ResetGeneratedMeshesZToControllerZ();
    FReply MeasureSelectedMesh();

private:
    TArray<TSharedPtr<FPointLanguageOption>> LanguageOptions;
    TSharedPtr<FPointLanguageOption> SelectedLanguage;

    TArray<TSharedPtr<FPointUnitOption>> UnitOptions;
    TSharedPtr<FPointUnitOption> SelectedCoordinateUnit;
    TSharedPtr<FPointUnitOption> SelectedMeshSizeUnit;
    TSharedPtr<FPointUnitOption> SelectedMeasurementUnit;

    TWeakObjectPtr<UDataTable> SelectedPointDataTable;
    TWeakObjectPtr<UDataTable> SelectedMeshDataTable;

    bool bRandomYaw = true;
    bool bClearPrevious = true;
    int32 RandomSeed = 1134405566;

    FVector LastMeasuredSize = FVector::ZeroVector;
};
