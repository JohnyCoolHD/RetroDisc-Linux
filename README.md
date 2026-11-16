# RetroDisc-Linux

Launcher for **native Linux games and applications** with a "memory card"
style persistent directory. Counterpart of RetroDisc-System (Wine/Proton),
without any prefix.

## Release layout

    Game/
    ├── RetroDisc          (this launcher)
    ├── manifest.json
    ├── config.json        (optional)
    └── gamedata/          (read-only "disc")

manifest.json:

    { "game": { "id": "my-game", "name": "My Game", "executable": "gamedata/my-game.x86_64" } }

`id` may only contain `A-Z a-z 0-9 . _ -`. A `"runtime"` key is optional;
if present it must be `"linux"`.

## Persistent data

Without `--datapath`:

    ~/Games/RetroDisc/linux/<gameId>/

With `--datapath <dir>` the given directory is the complete persistent directory.

    <persistent>/gamedata/      changes in the game folder (overlay upper)
    <persistent>/home/          HOME of the game  (saves, settings)
    <persistent>/config.json    optional, overrides <root>/config.json

The cache (`XDG_CACHE_HOME`) is **not** stored there, but in
`$XDG_CACHE_HOME` or `~/.cache` under `RetroDisc/linux/<gameId>`.

## What the game sees

| Variable          | Value                         |
|-------------------|-------------------------------|
| HOME              | `<persistent>/home`           |
| XDG_CONFIG_HOME   | `<persistent>/home/.config`   |
| XDG_DATA_HOME     | `<persistent>/home/.local/share` |
| XDG_STATE_HOME    | `<persistent>/home/.local/state` |
| XDG_CACHE_HOME    | local cache directory         |
| XAUTHORITY        | real `~/.Xauthority` if it exists and is not set |
| JAVA_TOOL_OPTIONS | `-Duser.home=<home>` appended |

These five variables cannot be overridden by `config.json`.
Working directory is the folder of the executable inside the overlay.

## config.json

    {
        "launch":      { "arguments": [ "-windowed" ] },
        "environment": { "LD_LIBRARY_PATH": "{gamedir}/lib" }
    }

Placeholders: `{gamedir}` (merged game dir), `{datapath}`, `{home}`.

## Limits

* Games that read the home directory from the passwd entry instead of `$HOME`,
  and hard-coded absolute paths, are not redirected (needs bubblewrap, later).
* The "disc" needs Unix permissions and symlinks (ext4, btrfs, squashfs/erofs
  image, ...), mounted without `noexec`. FAT/exFAT/NTFS do not work.
* RetroDisc waits for the game **and all its child processes** before it
  unmounts the overlay. A background daemon started by the game keeps it waiting.

## Build

Requires: C++20 compiler, CMake, nlohmann-json, `fuse-overlayfs`, `findmnt`.
## Compiling

```bash
cmake -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_FLAGS="-march=x86-64 -mtune=generic" \
  -DCMAKE_CXX_FLAGS="-march=x86-64 -mtune=generic"
cmake --build build --parallel
```
This way the executable works on all Versions of x86_64 architechture.

## Overlay test without the launcher

    ./RetroDisc --datapath /tmp/test-card
