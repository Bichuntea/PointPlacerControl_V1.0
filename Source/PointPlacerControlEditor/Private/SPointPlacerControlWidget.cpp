#include "SPointPlacerControlWidget.h"

#include "PointPlacerControlLibrary.h"
#include "AssetRegistry/AssetData.h"
#include "Engine/DataTable.h"
#include "Misc/MessageDialog.h"
#include "Styling/CoreStyle.h"
#include "PropertyCustomizationHelpers.h"
#include "UObject/SoftObjectPath.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SPointPlacerControlWidget::Construct(const FArguments& InArgs)
{
    InitializeOptions();

    ChildSlot
    [
        SNew(SScrollBox)
        + SScrollBox::Slot()
        .Padding(12.0f)
        [
            SNew(SVerticalBox)

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
            [
                SNew(STextBlock)
                .Text_Lambda([this]() { return Tr(TEXT("Point Placer Control(PPC)"), TEXT("Point Placer Control(PPC)")); })
                .Font(FCoreStyle::GetDefaultFontStyle(FName("Bold"), 16))
            ]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
            [
                SNew(STextBlock)
                .Text_Lambda([this]()
                {
                    if (SelectedLanguage.IsValid() && SelectedLanguage->Language == EBichunteaPPCLanguage::English)
                    {
                        return FText::FromString(TEXT("语言选择（默认中文）"));
                    }
                    return FText::FromString(TEXT("Language selection, default Chinese"));
                })
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
            [MakeLanguageComboBox()]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
            [
                SNew(STextBlock)
                .Text_Lambda([this]()
                {
                    return Tr(
                        TEXT("本工具使用 UE 项目 Content 内的 DataTable。点击生成参考格式后，请在 UE 的 DataTable 编辑器中直接查看、修改、导入或导出 CSV。生成结果为一个控制 Actor，下面挂载多个子 StaticMeshActor，移动控制 Actor 时全部模型跟随移动。"),
                        TEXT("This tool uses DataTables inside the UE project Content. After creating the reference format, use Unreal's DataTable editor to view, edit, import, or export CSV. Generation creates one controller Actor with child StaticMeshActor entries under it; moving the controller moves all generated meshes."));
                })
                .AutoWrapText(true)
            ]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 8.0f)
            [
                SNew(SButton)
                .Text_Lambda([this]() { return Tr(TEXT("生成参考 DataTable 格式"), TEXT("Create Reference DataTables")); })
                .HAlign(HAlign_Center)
                .ToolTipText_Lambda([this]() { return Tr(TEXT("在 /Game/PPC/ 下创建两张参考 DataTable，表内带示例行。"), TEXT("Create two reference DataTables with sample rows under /Game/PPC/.")); })
                .OnClicked(this, &SPointPlacerControlWidget::CreateReferenceDataTables)
            ]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 10.0f)
            [MakePointDataTablePanel()]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 10.0f)
            [MakeMeshDataTablePanel()]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f)
            [MakeLabel(TEXT("点位坐标单位，默认 mm"), TEXT("Point coordinate unit, default mm"))]
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
            [MakeUnitComboBox(&SelectedCoordinateUnit, [this](TSharedPtr<FPointUnitOption> NewUnit) { SelectedCoordinateUnit = NewUnit; })]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f)
            [MakeLabel(TEXT("模型长宽高单位，默认 mm"), TEXT("Mesh length/width/height unit, default mm"))]
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
            [MakeUnitComboBox(&SelectedMeshSizeUnit, [this](TSharedPtr<FPointUnitOption> NewUnit) { SelectedMeshSizeUnit = NewUnit; })]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f)
            [MakeLabel(TEXT("测量单位，默认 mm"), TEXT("Measurement unit, default mm"))]
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
            [MakeUnitComboBox(&SelectedMeasurementUnit, [this](TSharedPtr<FPointUnitOption> NewUnit) { SelectedMeasurementUnit = NewUnit; })]
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
            [MakeLabel(TEXT("在世界大纲或视口中选择已缩放的静态网格体 Actor 后再测量"), TEXT("Select scaled StaticMeshActor(s) in the World Outliner or viewport before measuring"))]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SButton)
                    .Text_Lambda([this]() { return Tr(TEXT("测量当前选中网格体长宽高"), TEXT("Measure Selected Scaled Mesh Bounds")); })
                    .OnClicked(this, &SPointPlacerControlWidget::MeasureSelectedMesh)
                ]
            ]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 8.0f)
            [
                SNew(STextBlock)
                .Text_Lambda([this]()
                {
                    const FString Unit = SelectedMeasurementUnit.IsValid() ? SelectedMeasurementUnit->Label : TEXT("mm");
                    const FString Prefix = SelectedLanguage.IsValid() && SelectedLanguage->Language == EBichunteaPPCLanguage::English
                        ? TEXT("Measured L/W/H")
                        : TEXT("测量长/宽/高");
                    return FText::FromString(FString::Printf(TEXT("%s: %.3f / %.3f / %.3f %s"), *Prefix, LastMeasuredSize.X, LastMeasuredSize.Y, LastMeasuredSize.Z, *Unit));
                })
            ]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
            [
                SNew(SCheckBox)
                .IsChecked_Lambda([this]() { return bRandomYaw ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
                .OnCheckStateChanged_Lambda([this](ECheckBoxState NewState) { bRandomYaw = NewState == ECheckBoxState::Checked; })
                [MakeLabel(TEXT("随机 Z 轴旋转"), TEXT("Random Z rotation"))]
            ]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
            [MakeLabel(TEXT("随机种子"), TEXT("Random seed"))]
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
            [SNew(SNumericEntryBox<int32>).Value_Lambda([this]() { return TOptional<int32>(RandomSeed); }).OnValueChanged_Lambda([this](int32 V) { RandomSeed = V; })]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
            [
                SNew(SCheckBox)
                .IsChecked_Lambda([this]() { return bClearPrevious ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
                .OnCheckStateChanged_Lambda([this](ECheckBoxState NewState) { bClearPrevious = NewState == ECheckBoxState::Checked; })
                [MakeLabel(TEXT("生成前清除上一次生成的 PPC 控制 Actor"), TEXT("Clear previously generated PPC controller actors before generation"))]
            ]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f)
            [
                SNew(SButton)
                .Text_Lambda([this]() { return Tr(TEXT("生成控制 Actor 和子网格体 Actor"), TEXT("Generate Controller Actor and Child Mesh Actors")); })
                .HAlign(HAlign_Center)
                .OnClicked(this, &SPointPlacerControlWidget::GenerateMeshes)
            ]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
            [
                SNew(SButton)
                .Text_Lambda([this]() { return Tr(TEXT("将生成的模型贴地"), TEXT("Snap Generated Meshes To Ground")); })
                .HAlign(HAlign_Center)
                .ToolTipText_Lambda([this]() { return Tr(TEXT("生成后再点击。只处理带 Bichuntea_PPC 标签的控制 Actor 与子 Actor，地面必须开启碰撞。"), TEXT("Click after generation. Only controller/child actors tagged Bichuntea_PPC are processed. Ground meshes must have collision enabled.")); })
                .OnClicked(this, &SPointPlacerControlWidget::SnapGeneratedMeshesToGround)
            ]

            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
            [
                SNew(SButton)
                .Text_Lambda([this]() { return Tr(TEXT("Z轴还原"), TEXT("Reset Z Axis")); })
                .HAlign(HAlign_Center)
                .ToolTipText_Lambda([this]() { return Tr(TEXT("将带 Bichuntea_PPC 标签的子网格体 Actor 的世界 Z 坐标还原为控制 Actor 的世界 Z 坐标。"), TEXT("Reset generated child mesh Actor world Z to the controller Actor world Z. Only Bichuntea_PPC tagged generated items are processed.")); })
                .OnClicked(this, &SPointPlacerControlWidget::ResetGeneratedMeshesZToControllerZ)
            ]
        ]
    ];
}

void SPointPlacerControlWidget::InitializeOptions()
{
    LanguageOptions.Add(MakeShared<FPointLanguageOption>(EBichunteaPPCLanguage::Chinese, TEXT("中文 / Chinese")));
    LanguageOptions.Add(MakeShared<FPointLanguageOption>(EBichunteaPPCLanguage::English, TEXT("English / 英文")));
    SelectedLanguage = LanguageOptions[0];

    UnitOptions.Add(MakeShared<FPointUnitOption>(EPointUnit::Millimeter, TEXT("mm")));
    UnitOptions.Add(MakeShared<FPointUnitOption>(EPointUnit::Centimeter, TEXT("cm")));
    UnitOptions.Add(MakeShared<FPointUnitOption>(EPointUnit::Decimeter, TEXT("dm")));
    UnitOptions.Add(MakeShared<FPointUnitOption>(EPointUnit::Meter, TEXT("m")));

    SelectedCoordinateUnit = UnitOptions[0];
    SelectedMeshSizeUnit = UnitOptions[0];
    SelectedMeasurementUnit = UnitOptions[0];
}

FText SPointPlacerControlWidget::Tr(const TCHAR* Chinese, const TCHAR* English) const
{
    if (SelectedLanguage.IsValid() && SelectedLanguage->Language == EBichunteaPPCLanguage::English)
    {
        return FText::FromString(English);
    }
    return FText::FromString(Chinese);
}

TSharedRef<STextBlock> SPointPlacerControlWidget::MakeLabel(const TCHAR* Chinese, const TCHAR* English) const
{
    return SNew(STextBlock)
        .Text_Lambda([this, Chinese, English]() { return Tr(Chinese, English); });
}

TSharedRef<SWidget> SPointPlacerControlWidget::MakeLanguageComboBox()
{
    return SNew(SComboBox<TSharedPtr<FPointLanguageOption>>)
        .OptionsSource(&LanguageOptions)
        .InitiallySelectedItem(SelectedLanguage)
        .OnGenerateWidget(this, &SPointPlacerControlWidget::GenerateLanguageOptionWidget)
        .OnSelectionChanged_Lambda([this](TSharedPtr<FPointLanguageOption> NewSelection, ESelectInfo::Type)
        {
            if (NewSelection.IsValid())
            {
                SelectedLanguage = NewSelection;
            }
        })
        [
            SNew(STextBlock)
            .Text_Lambda([this]()
            {
                return SelectedLanguage.IsValid() ? FText::FromString(SelectedLanguage->Label) : FText::FromString(TEXT("中文 / Chinese"));
            })
        ];
}

TSharedRef<SWidget> SPointPlacerControlWidget::GenerateLanguageOptionWidget(TSharedPtr<FPointLanguageOption> InOption) const
{
    return SNew(STextBlock).Text(InOption.IsValid() ? FText::FromString(InOption->Label) : FText::GetEmpty());
}

TSharedRef<SWidget> SPointPlacerControlWidget::MakeUnitComboBox(
    TSharedPtr<FPointUnitOption>* SelectedOptionPtr,
    TFunction<void(TSharedPtr<FPointUnitOption>)> OnChanged)
{
    return SNew(SComboBox<TSharedPtr<FPointUnitOption>>)
        .OptionsSource(&UnitOptions)
        .InitiallySelectedItem(*SelectedOptionPtr)
        .OnGenerateWidget(this, &SPointPlacerControlWidget::GenerateUnitOptionWidget)
        .OnSelectionChanged_Lambda([OnChanged](TSharedPtr<FPointUnitOption> NewSelection, ESelectInfo::Type)
        {
            if (NewSelection.IsValid())
            {
                OnChanged(NewSelection);
            }
        })
        [
            SNew(STextBlock)
            .Text_Lambda([SelectedOptionPtr]()
            {
                return (*SelectedOptionPtr).IsValid() ? FText::FromString((*SelectedOptionPtr)->Label) : FText::FromString(TEXT("mm"));
            })
        ];
}

TSharedRef<SWidget> SPointPlacerControlWidget::GenerateUnitOptionWidget(TSharedPtr<FPointUnitOption> InOption) const
{
    return SNew(STextBlock).Text(GetUnitText(InOption));
}

FText SPointPlacerControlWidget::GetUnitText(TSharedPtr<FPointUnitOption> InOption) const
{
    return InOption.IsValid() ? FText::FromString(InOption->Label) : FText::FromString(TEXT("mm"));
}


FString SPointPlacerControlWidget::GetPointDataTableObjectPath() const
{
    UDataTable* Table = SelectedPointDataTable.Get();
    return IsValid(Table) ? Table->GetPathName() : FString();
}

FString SPointPlacerControlWidget::GetMeshDataTableObjectPath() const
{
    UDataTable* Table = SelectedMeshDataTable.Get();
    return IsValid(Table) ? Table->GetPathName() : FString();
}


TSharedRef<SWidget> SPointPlacerControlWidget::MakePointDataTablePanel()
{
    return SNew(SBorder)
        .Padding(8.0f)
        .BorderImage(FCoreStyle::Get().GetBrush(FName("ToolPanel.GroupBorder")))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
            [MakeLabel(TEXT("点位 DataTable：Name 列作为匹配名称，数据列为 X，Y，Z；Row Name 仅为内部行号"), TEXT("Point DataTable: Name column is the matching name; data columns are X, Y, Z; Row Name is only an internal key"))]
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
            [
                SNew(SObjectPropertyEntryBox)
                .AllowedClass(UDataTable::StaticClass())
                .ObjectPath_Lambda([this]() { return GetPointDataTableObjectPath(); })
                .OnObjectChanged(this, &SPointPlacerControlWidget::OnPointDataTableChanged)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 4.0f, 0.0f)
                [SNew(SButton).Text_Lambda([this]() { return Tr(TEXT("打开表格编辑"), TEXT("Open Table Editor")); }).OnClicked(this, &SPointPlacerControlWidget::OpenPointDataTableEditor)]
                + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 4.0f, 0.0f)
                [SNew(SButton).Text_Lambda([this]() { return Tr(TEXT("导入 CSV 替换"), TEXT("Import CSV Replace")); }).OnClicked(this, &SPointPlacerControlWidget::ImportPointCsv)]
                + SHorizontalBox::Slot().AutoWidth()
                [SNew(SButton).Text_Lambda([this]() { return Tr(TEXT("导出 CSV"), TEXT("Export CSV")); }).OnClicked(this, &SPointPlacerControlWidget::ExportPointCsv)]
            ]
        ];
}

TSharedRef<SWidget> SPointPlacerControlWidget::MakeMeshDataTablePanel()
{
    return SNew(SBorder)
        .Padding(8.0f)
        .BorderImage(FCoreStyle::Get().GetBrush(FName("ToolPanel.GroupBorder")))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
            [MakeLabel(TEXT("模型尺寸 DataTable：Name 列作为匹配名称，数据列为网格体，长，宽，高；Row Name 仅为内部行号"), TEXT("Mesh/Size DataTable: Name column is the matching name; data columns are Static Mesh, Length, Width, Height; Row Name is only an internal key"))]
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
            [
                SNew(SObjectPropertyEntryBox)
                .AllowedClass(UDataTable::StaticClass())
                .ObjectPath_Lambda([this]() { return GetMeshDataTableObjectPath(); })
                .OnObjectChanged(this, &SPointPlacerControlWidget::OnMeshDataTableChanged)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 4.0f, 0.0f)
                [SNew(SButton).Text_Lambda([this]() { return Tr(TEXT("打开表格编辑"), TEXT("Open Table Editor")); }).OnClicked(this, &SPointPlacerControlWidget::OpenMeshDataTableEditor)]
                + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 4.0f, 0.0f)
                [SNew(SButton).Text_Lambda([this]() { return Tr(TEXT("导入 CSV 替换"), TEXT("Import CSV Replace")); }).OnClicked(this, &SPointPlacerControlWidget::ImportMeshCsv)]
                + SHorizontalBox::Slot().AutoWidth()
                [SNew(SButton).Text_Lambda([this]() { return Tr(TEXT("导出 CSV"), TEXT("Export CSV")); }).OnClicked(this, &SPointPlacerControlWidget::ExportMeshCsv)]
            ]
        ];
}

void SPointPlacerControlWidget::OnPointDataTableChanged(const FAssetData& AssetData)
{
    SelectedPointDataTable = Cast<UDataTable>(AssetData.GetAsset());
}

void SPointPlacerControlWidget::OnMeshDataTableChanged(const FAssetData& AssetData)
{
    SelectedMeshDataTable = Cast<UDataTable>(AssetData.GetAsset());
}


FReply SPointPlacerControlWidget::CreateReferenceDataTables()
{
    FString PointPath;
    FString MeshPath;
    if (UPointPlacerControlLibrary::CreateReferenceDataTables(PointPath, MeshPath))
    {
        SelectedPointDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, *PointPath));
        SelectedMeshDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, *MeshPath));
        UPointPlacerControlLibrary::OpenDataTableEditor(SelectedPointDataTable.Get());
        UPointPlacerControlLibrary::OpenDataTableEditor(SelectedMeshDataTable.Get());
    }
    return FReply::Handled();
}


FReply SPointPlacerControlWidget::OpenPointDataTableEditor()
{
    UPointPlacerControlLibrary::OpenDataTableEditor(SelectedPointDataTable.Get());
    return FReply::Handled();
}

FReply SPointPlacerControlWidget::OpenMeshDataTableEditor()
{
    UPointPlacerControlLibrary::OpenDataTableEditor(SelectedMeshDataTable.Get());
    return FReply::Handled();
}

FReply SPointPlacerControlWidget::ImportPointCsv()
{
    UPointPlacerControlLibrary::ImportPointCsvToDataTable(SelectedPointDataTable.Get());
    return FReply::Handled();
}

FReply SPointPlacerControlWidget::ExportPointCsv()
{
    UPointPlacerControlLibrary::ExportPointDataTableToCsv(SelectedPointDataTable.Get());
    return FReply::Handled();
}

FReply SPointPlacerControlWidget::ImportMeshCsv()
{
    UPointPlacerControlLibrary::ImportMeshCsvToDataTable(SelectedMeshDataTable.Get());
    return FReply::Handled();
}

FReply SPointPlacerControlWidget::ExportMeshCsv()
{
    UPointPlacerControlLibrary::ExportMeshDataTableToCsv(SelectedMeshDataTable.Get());
    return FReply::Handled();
}

FReply SPointPlacerControlWidget::MeasureSelectedMesh()
{
    FVector MeasuredSize;
    const EPointUnit Unit = SelectedMeasurementUnit.IsValid() ? SelectedMeasurementUnit->Unit : EPointUnit::Millimeter;
    if (!UPointPlacerControlLibrary::MeasureSelectedSceneStaticMeshes(Unit, MeasuredSize))
    {
        FMessageDialog::Open(EAppMsgType::Ok, Tr(TEXT("请先在世界大纲或视口中选择一个已经缩放的静态网格体 Actor 或组件。"), TEXT("Please select a scaled StaticMeshActor or StaticMeshComponent in the World Outliner or viewport first.")));
        return FReply::Handled();
    }

    LastMeasuredSize = MeasuredSize;
    return FReply::Handled();
}

FReply SPointPlacerControlWidget::SnapGeneratedMeshesToGround()
{
    UPointPlacerControlLibrary::SnapGeneratedMeshesToGround();
    return FReply::Handled();
}

FReply SPointPlacerControlWidget::ResetGeneratedMeshesZToControllerZ()
{
    UPointPlacerControlLibrary::ResetGeneratedMeshesZToControllerZ();
    return FReply::Handled();
}

FReply SPointPlacerControlWidget::GenerateMeshes()
{
    FPointPlacerControlOptions Options;
    Options.PointDataTable = SelectedPointDataTable.Get();
    Options.MeshDataTable = SelectedMeshDataTable.Get();
    Options.PointCoordinateUnit = SelectedCoordinateUnit.IsValid() ? SelectedCoordinateUnit->Unit : EPointUnit::Millimeter;
    Options.MeshSizeUnit = SelectedMeshSizeUnit.IsValid() ? SelectedMeshSizeUnit->Unit : EPointUnit::Millimeter;
    Options.bRandomYaw = bRandomYaw;
    Options.RandomSeed = RandomSeed;
    Options.bClearPrevious = bClearPrevious;
    Options.ControlActorLabel = TEXT("PPC");

    UPointPlacerControlLibrary::ImportDataTablesAndPlaceStaticMeshes(Options);
    return FReply::Handled();
}
