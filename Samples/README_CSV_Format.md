# Point Placer Control(PPC) CSV Reference

v21 uses two UE project DataTables. The plugin panel creates reference DataTables under a single Content folder: `/Game/PPC/`.

Important: UE DataTable Editor always shows a built-in **Row Name** column. That column cannot be removed by a plugin, but v21 does not use it for matching. The plugin uses the data column **Name** in both tables.

## Point table CSV

```csv
Name,X,Y,Z
P001,0,0,0
P002,1000,0,0
P003,1000,1000,0
```

- `Name` is the matching key used by the plugin.
- `X/Y/Z` use the coordinate unit selected in the plugin UI. Default is `mm`.

## Mesh/size table CSV

```csv
Name,StaticMesh,Length,Width,Height
P001,/Game/Meshes/SM_Column.SM_Column,1000,1000,3000
P002,/Game/Meshes/SM_Box.SM_Box,800,800,2500
P003,,600,600,1800
```

- `Name` must match the point table `Name`.
- `StaticMesh` is a UE object path. Empty values are allowed in the sample but must be assigned before generation.
- `Length/Width/Height` use the mesh size unit selected in the plugin UI. Default is `mm`.

## Workflow

1. Click **Create Reference DataTables** in Point Placer Control(PPC).
2. Select the generated point and mesh/size DataTables.
3. Use **Open Table Editor** to edit them inside UE, or **Export CSV** / **Import CSV Replace** to edit externally.
4. Click **Generate Controller Actor and Child Mesh Actors**.
5. The World Outliner shows controller `PPC` with child StaticMeshActor entries below it.
6. To measure scaled scene meshes, select generated or manually scaled StaticMeshActor(s) in the level, then click the measurement button.
