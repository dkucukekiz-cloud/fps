# Build

Packaging resources for the game build.

| Path | Purpose |
| --- | --- |
| `Windows/` | Windows specific packaging files (application icon, manifest, resource files) |

The compiled output is written to `Binaries/`, `Saved/` and the archive directory chosen in
`Scripts/PackageWindows.bat`; those folders are not tracked by Git.

**Status:** `Windows/` is empty. Before the first Shipping build, add the application icon
(`Game.ico`) or the packaged game uses the default Unreal icon.
