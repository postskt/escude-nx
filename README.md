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

## License / 使用许可

Copyright © postskt and contributors

SPDX-License-Identifier: AGPL-3.0-only

本引擎采用 [GNU Affero 通用公共许可证第 3 版](LICENSE)（仅限第 3 版），允许商业使用和私人修改。分发时须遵守许可证中的源码提供和同许可要求。如果修改版支持通过网络远程交互，须向所有远程交互用户显著提供免费获取该版本对应源码的途径。游戏素材不在授权范围内，第三方依赖沿用各自许可。

This engine is licensed under the [GNU Affero General Public License, version 3 only](LICENSE). Commercial use and private modification are permitted. Follow the source and copyleft requirements when conveying copies. If your modified version supports remote network interaction, prominently offer all users interacting with it remotely free access to its Corresponding Source. Game assets are excluded. Third-party dependencies retain their respective licenses.
