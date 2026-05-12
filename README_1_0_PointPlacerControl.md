# 1.0 official release

- Plugin descriptor and project install folder use `PointPlacerControl`.
- Project-level installer installs to `Plugins/PointPlacerControl`.
- Version values remain `Version: 1` and `VersionName/AppVersion: 1.0`.
- Public UI name is `Point Placer Control(PPC)`.
- Visible tool text uses point-placement wording for coordinate settings.
- Generated control Actor is `PPC`.
- Generated child StaticMeshActors and StaticMeshComponents are tagged `Bichuntea_PPC`.
- Mesh size application converts target length/width/height to UE cm, calculates scale from the static mesh bounding box, and applies child Actor relative location/rotation/scale directly under the PPC controller.
