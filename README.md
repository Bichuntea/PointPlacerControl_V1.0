# Point Placer Control(PPC) 1.0

Project-level source UE5 editor plugin for placing point-driven static meshes from project DataTables.

## Install

Install or copy this source plugin into:

```text
<ProjectRoot>/Plugins/PointPlacerControl
```

If an older plugin exists under `<ProjectRoot>/Plugins/PointPlacerControl`, remove it before rebuilding the project.

After installation:

1. Right-click the `.uproject` and generate project files.
2. Build `<ProjectName>Editor` through Visual Studio or VSCode.
3. Open Unreal Engine and enable **Point Placer Control(PPC)**.
4. Open the tool from **Window > Point Placer Control(PPC)**.

## DataTables

The tool creates reference DataTables under:

```text
/Game/PPC/
```

Point table columns:

```csv
Name,X,Y,Z
P001,0,0,0
P002,1000,0,0
```

Mesh/size table columns:

```csv
Name,StaticMesh,Length,Width,Height
P001,/Game/Meshes/SM_Column.SM_Column,1000,1000,3000
P002,/Game/Meshes/SM_Box.SM_Box,800,800,2500
```

The two tables are matched by the `Name` column. UE DataTable `Row Name` is only an internal row key.

## Notes

- Coordinate unit and mesh size unit are selectable and default to `mm`.
- The controller Actor generated in the World Outliner is named `PPC`.
- Generated child StaticMeshActors and their StaticMeshComponents are tagged with `Bichuntea_PPC`.
- 1.0 applies child actor relative transforms directly under the controller, so moving the controller moves all generated meshes and table length/width/height are applied as target final dimensions.