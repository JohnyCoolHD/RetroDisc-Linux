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

### Compiling

To build a binary targeting the x86-64-v1 baseline, use:

```bash
cmake -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_FLAGS="-march=x86-64 -mtune=generic" \
  -DCMAKE_CXX_FLAGS="-march=x86-64 -mtune=generic"

cmake --build build --parallel
```

On most systems, this is sufficient.

### Troubleshooting: Arch Linux, CachyOS and optimized system libraries

Some distributions, including CachyOS, may use optimized system libraries or toolchains targeting x86-64-v2, v3, or v4 by default.

In that case, setting `-march=x86-64` alone may not be sufficient: the linker can still include startup files or runtime libraries from the host system that have a higher ISA baseline.

To avoid this, build against generic Arch Linux runtime libraries in a separate sysroot. This does not replace or modify the host system's installed libraries.

1. Create `~/retrodisc-baseline/sysroot`.
2. Download the generic Arch Linux packages for `glibc`, `libstdc++`, and `libgcc` without installing them.
3. Extract their contents into the sysroot.
4. Make sure the sysroot contains the generic runtime libraries and startup files under `usr/lib`.
5. Create the loader symlink:

```bash
mkdir -p ~/retrodisc-baseline/sysroot/lib64

ln -sf ../usr/lib/ld-linux-x86-64.so.2 \
  ~/retrodisc-baseline/sysroot/lib64/ld-linux-x86-64.so.2
```

Build the project using the generic runtime:

```bash
SYSROOT="$HOME/retrodisc-baseline/sysroot"

cmake -S . -B build-v1 \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_FLAGS="-march=x86-64 -mtune=generic" \
  -DCMAKE_CXX_FLAGS="-march=x86-64 -mtune=generic" \
  -DCMAKE_EXE_LINKER_FLAGS="-B$SYSROOT/usr/lib/ -L$SYSROOT/usr/lib/ -Wl,--dynamic-linker=/lib64/ld-linux-x86-64.so.2" \
  -DCMAKE_SHARED_LINKER_FLAGS="-B$SYSROOT/usr/lib/ -L$SYSROOT/usr/lib/"

cmake --build build-v1 --parallel
```

The resulting executable is `build-v1/RetroDisc`.

### Verify the executable

```bash
readelf -n build-v1/RetroDisc
```

The expected result is:

```text
x86 ISA needed: x86-64-baseline
x86 ISA used:   x86-64-baseline
```

Also inspect the dynamic dependencies:

```bash
readelf -l build-v1/RetroDisc | grep interpreter
readelf -d build-v1/RetroDisc | grep NEEDED
```

**Important:** The ISA check confirms the executable's instruction-set baseline. It does not by itself guarantee compatibility with every Linux distribution or every version of glibc and libstdc++. Test the executable on the oldest target system you intend to support.

## Overlay test without the launcher

    ./RetroDisc --datapath /tmp/test-card
