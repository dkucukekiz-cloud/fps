# Content

This folder holds the Unreal Engine content (`.uasset`, `.umap`) of the project.

**Status: empty.** No binary assets exist yet. Binary assets cannot be authored in the text-only
development environment used so far; they are created on a Windows machine with Unreal Editor
(see `Documentation/04_AssetManifest.md` for the required asset list and
`Documentation/03_BlueprintTasarimi.md` for the Blueprints to create).

Planned layout:

| Path | Content |
| --- | --- |
| `Maps/` | `NightPatrol_Main` (open world, World Partition) and test maps |
| `Core/` | Input actions, data assets, save data, settings |
| `Hero/` | Hero mesh, skeleton, animations, animation blueprint, costumes |
| `City/` | Building style library, roads, props, landmarks, materials |
| `Characters/` | NPCs, enemies, bosses |
| `Audio/` | Music, ambience, sound effects, MetaSounds |
| `UI/` | HUD, menus, map widgets |
| `Missions/` | Mission data, dialogue, cinematics |
| `VFX/` | Niagara systems (web, rain, impacts) |
