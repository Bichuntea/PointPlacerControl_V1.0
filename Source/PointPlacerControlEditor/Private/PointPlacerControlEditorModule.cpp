#include "PointPlacerControlEditorModule.h"

#include "SPointPlacerControlWidget.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "FPointPlacerControlEditorModule"

const FName FPointPlacerControlEditorModule::PointPlacerControlTabName(TEXT("PointPlacerControl"));

void FPointPlacerControlEditorModule::StartupModule()
{
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
        PointPlacerControlTabName,
        FOnSpawnTab::CreateRaw(this, &FPointPlacerControlEditorModule::OnSpawnPluginTab))
        .SetDisplayName(LOCTEXT("TabTitle", "Point Placer Control(PPC)"))
        .SetTooltipText(LOCTEXT("TabTooltip", "Point Placer Control(PPC): use project DataTables to place point-driven static meshes."))
        .SetIcon(FSlateIcon());

    UToolMenus::RegisterStartupCallback(
        FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FPointPlacerControlEditorModule::RegisterMenus));
}

void FPointPlacerControlEditorModule::ShutdownModule()
{
    UToolMenus::UnRegisterStartupCallback(this);
    UToolMenus::UnregisterOwner(this);
    FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(PointPlacerControlTabName);
}

void FPointPlacerControlEditorModule::RegisterMenus()
{
    FToolMenuOwnerScoped OwnerScoped(this);

    UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
    FToolMenuSection& Section = Menu->FindOrAddSection("WindowLayout");

    Section.AddMenuEntry(
        "OpenPointPlacerControl",
        LOCTEXT("MenuEntry", "Point Placer Control(PPC)"),
        LOCTEXT("MenuEntryTooltip", "Open Point Placer Control(PPC)."),
        FSlateIcon(),
        FUIAction(FExecuteAction::CreateRaw(this, &FPointPlacerControlEditorModule::OpenPluginWindow)));
}

void FPointPlacerControlEditorModule::OpenPluginWindow()
{
    FGlobalTabmanager::Get()->TryInvokeTab(PointPlacerControlTabName);
}

TSharedRef<SDockTab> FPointPlacerControlEditorModule::OnSpawnPluginTab(const FSpawnTabArgs& SpawnTabArgs)
{
    return SNew(SDockTab)
        .TabRole(ETabRole::NomadTab)
        [
            SNew(SPointPlacerControlWidget)
        ];
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FPointPlacerControlEditorModule, PointPlacerControlEditor)
