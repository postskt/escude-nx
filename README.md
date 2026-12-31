# escude-nx

Switch visual novel runtime for devkitA64 and libnx. Includes the base and FD profiles, layer ordering, SD resource loading, audio, touch controls, menus and save handling. The profiles still contain game-specific numeric mappings and compiled UI labels.

## Build

Use a devkitPro shell with the Switch application Makefile template, libnx, libjpeg-turbo, libpng, zlib, libvorbis and libogg installed for Switch. Run from this directory.

```sh
bash build.sh fd    # escnx-fd.nro
bash build.sh base  # escnx-base.nro
```

## Data

The NRO requires separately prepared scene data, indexes and media. A clean checkout builds the runtime only. See source/game_profile.h for paths and source/archive_runtime.h for SD archive handling.

| Profile | SD data | SD progress |
| --- | --- | --- |
| fd | escnx_fd/ | escnx_fd_progress/ |
| base | escnx_voice/ | escnx_proc/ |

Game archives, story text, user saves, packaging tools and keys are excluded. Both profiles were compile-tested. No device test was performed for this export.
