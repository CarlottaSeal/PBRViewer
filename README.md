# PBRViewer

A small glTF viewer for the PBR material channel of [IglooEngine](https://github.com/CarlottaSeal/IglooEngine) (C++ / DirectX 12). It loads every model under `Run/Data/Models`, lays them out on a grid and lights them with a sun plus image-based lighting from the `.hdr` files in `Run/Data/Environments`.

![Viewer](Docs/viewer.jpg)

The rendering lives in the engine; this project is the test bed for it:

- glTF 2.0 metallic-roughness materials: base color, metallic-roughness (ORM packing included), normal, occlusion and emissive maps, double-sided flag
- GGX direct lighting from a movable sun
- Image-based lighting with the split-sum approximation: the equirect HDR is GGX-prefiltered into its mip chain on the CPU at load, diffuse is order-2 SH
- The same materials also go through the engine's deferred GI path ([LuminaGI](https://github.com/CarlottaSeal/LuminaGI))

## Building

The solution references the engine as a sibling folder named `Engine`:

```
SD/
  Engine/      git clone https://github.com/CarlottaSeal/IglooEngine Engine
  PBRViewer/   this repository
```

Open `PBRViewer.sln` in Visual Studio 2022, build Release x64, and run from `Run/` (the build copies the executable there).

## Controls

| Key | Action |
| --- | --- |
| WASD, Z / C | Move, down / up |
| Mouse | Look |
| Shift | Move fast |
| J / L, I / K | Sun yaw, sun pitch |
| V | Next environment (cycles through "none" as well) |
| R | Toggle model spin |

`--env <n>` picks the starting environment and `--view <n>` frames model `n`.

## Adding a model

Drop the `.glb` / `.gltf` into `Run/Data/Models` and put an XML next to it with the same name:

```xml
<StaticModelInfo
    objFile="Data/Models/DamagedHelmet.glb"
    pbr="true"
    flipUV="true"
    unitsPerMeter="2"
    x="left" y="up" z="forward"
/>
```

## Credits

- Buggy, CesiumMilkTruck, DamagedHelmet, MetalRoughSpheres: [Khronos glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets), under the licenses listed there.
- This work is based on "PICA PICA - Robot 01" (https://sketchfab.com/3d-models/pica-pica-robot-01-438e3a1589a6411a8e704471930389e1) by SEED.EA (https://sketchfab.com/SEED.EA) licensed under CC-BY-NC-4.0 (http://creativecommons.org/licenses/by-nc/4.0/).
- HDR environments: [Poly Haven](https://polyhaven.com) (CC0).
