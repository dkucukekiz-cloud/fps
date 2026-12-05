# Plugins

Project plugins are placed here. **Status: empty.**

The project currently uses only engine plugins that ship with Unreal Engine 5.8
(Enhanced Input, PCG, Motion Warping, MetaSound, Control Rig, IK Rig, Geometry Scripting).
They are enabled in `NightPatrol.uproject`.

If a plugin is added later, add it to the `.uproject` and to the module dependencies of the
modules that use it (see `Documentation/02_Mimari.md`).
