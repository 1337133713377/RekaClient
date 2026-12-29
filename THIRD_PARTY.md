# Third-party software

Rekaclient is a modified version of [Flarial Client](https://github.com/flarialmc/dll-oss) (GNU AGPL-3.0).
It also contains the work of other people. Thank you!

## Inside `Rekaclient.exe`

| Name | Author | License |
| --- | --- | --- |
| [curl](https://curl.se) | Copyright (c) 1996 - 2025, Daniel Stenberg and many contributors | [curl](#curl-license) |
| [Dear ImGui](https://github.com/ocornut/imgui) (modified) | Copyright (c) 2014-2025 Omar Cornut | [MIT](#mit-license) |
| [EnTT](https://github.com/skypjack/entt) | Copyright (c) 2017-2024 Michele Caini | [MIT](#mit-license) |
| [{fmt}](https://github.com/fmtlib/fmt) | Copyright (c) 2012 - present, Victor Zverovich and {fmt} contributors | [MIT](#mit-license) |
| [FreeType](https://freetype.org) | Portions of this software are copyright (c) The FreeType Project (www.freetype.org). All rights reserved. | [FreeType License](https://freetype.org/license.html) |
| [GLM](https://github.com/g-truc/glm) | Copyright (c) 2005 - G-Truc Creation | [MIT](#mit-license) |
| [JSON for Modern C++](https://github.com/nlohmann/json) | Copyright (c) 2013-2023 Niels Lohmann | [MIT](#mit-license) |
| [JsonCpp](https://github.com/open-source-parsers/jsoncpp) | Copyright (c) 2007-2010 Baptiste Lepilleur | [MIT](#mit-license) |
| [kiero](https://github.com/Rebzzel/kiero) | Copyright (c) 2014-2021 Rebzzel | [MIT](#mit-license) |
| [libhat](https://github.com/BasedInc/libhat) | Copyright (c) 2022-2024 Brady Hahn | [MIT](#mit-license) |
| [Lua](https://www.lua.org) | Copyright (C) 1994-2024 Lua.org, PUC-Rio | [MIT](#mit-license) |
| [LuaBridge3](https://github.com/kunitoki/LuaBridge3) | Copyright 2020, Lucio Asnaghi, and the authors of LuaBridge | [MIT](#mit-license) |
| [magic_enum](https://github.com/Neargye/magic_enum) | Copyright (c) 2019 - 2024 Daniil Goncharov | [MIT](#mit-license) |
| [miniz](https://github.com/richgel999/miniz) | Copyright 2013-2014 RAD Game Tools and Valve Software, Copyright 2010-2014 Rich Geldreich and Tenacious Software LLC | [MIT](#mit-license) |
| [MinHook](https://github.com/TsudaKageyu/minhook) | Copyright (C) 2009-2017 Tsuda Kageyu; Hacker Disassembler Engine: Copyright (c) 2008-2009, Vyacheslav Patkov | [BSD 2-Clause](#bsd-2-clause-license) |
| [miniaudio](https://miniaud.io) | David Reid | Public domain |
| [safetyhook](https://github.com/cursey/safetyhook) | cursey | [Boost Software License 1.0](https://www.boost.org/LICENSE_1_0.txt) |
| [stb](https://github.com/nothings/stb) | Sean Barrett | Public domain |
| [zlib](https://zlib.net) | Copyright (C) 1995-2024 Jean-loup Gailly and Mark Adler | [zlib](https://zlib.net/zlib_license.html) |
| [Zydis](https://github.com/zyantific/zydis) | Copyright (c) 2014-2024 Florian Bernd, Copyright (c) 2014-2024 Joel Höner | [MIT](#mit-license) |

| Font or picture | Author | License |
| --- | --- | --- |
| Space Grotesk | Copyright 2020 [The Space Grotesk Project Authors](https://github.com/floriankarsten/space-grotesk) | [SIL Open Font License 1.1](https://scripts.sil.org/OFL) |
| Minecraft (font) | Copyright 2017 by Jacob Debono | "Free for Commercial Use" |
| Various icons | Flaticon ([www.flaticon.com](https://www.flaticon.com)) | See their website |

| 3D model | Author | License |
| --- | --- | --- |
| [Butterfly knife](https://sketchfab.com/3d-models/butterfly-knife-b25e6886da224169b733edcb9aae1600) (modified) | [小明一米七 (2251387929a)](https://sketchfab.com/2251387929a) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| [Karambit](https://sketchfab.com/3d-models/karambit-b3d7b23c4b834c3891030085ae3d001c) (modified) | [abbyrobb1417](https://sketchfab.com/abbyrobb1417) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| [M9 - army bayonet knife](https://sketchfab.com/3d-models/m9-army-bayonet-knife-b1d4e3823eb247a19dad7da85cece1f2) (modified) | [Maxim Lukyanov (Kakobychno)](https://sketchfab.com/Kakobychno) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |

What we changed: [cosmetics/models](cosmetics/models/README.md). These three models stay under their own license, not under the one of Rekaclient.

The other models and pictures of the cosmetics are drawn by the code of the `cosmetics` folder. One file there is not ours: `VanillaPlayer.cpp` contains the definition of the player from [bedrock-samples](https://github.com/Mojang/bedrock-samples), (c) Mojang AB, which Mojang publishes for the people who make packs. It stays subject to the [Minecraft EULA](https://www.minecraft.net/eula), not to the license of Rekaclient.

## Only in the source code

These came with the source code of Flarial Client. They are not part of `Rekaclient.exe`.

- [asio](https://think-async.com/Asio/), Boost Software License 1.0
- [Crow](https://github.com/CrowCpp/Crow), BSD 3-Clause
- [doomgeneric](https://github.com/ozkl/doomgeneric), GNU GPL 2.0 or later: see [its notice](src/Client/Module/Modules/Doom/README.md)
- [HTTPRequest](https://github.com/elnormous/HTTPRequest), public domain
- [xorstr](https://github.com/JustasMasiulis/xorstr), Apache License 2.0

## License texts

### MIT License

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

### BSD 2-Clause License

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

### curl License

Permission to use, copy, modify, and distribute this software for any purpose with or without fee is hereby granted, provided that the above copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF THIRD PARTY RIGHTS. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

Except as contained in this notice, the name of a copyright holder shall not be used in advertising or otherwise to promote the sale, use or other dealings in this Software without prior written authorization of the copyright holder.
