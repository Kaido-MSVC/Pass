# Third-party components

Pass is Copyright (c) 2026 Kaido-MSVC (author) and is released under the
MIT License; see LICENSE.txt. The components below keep their own licenses.

## Qt 6.12.1

Pass dynamically links Qt 6.12.1 (Core, Gui, Widgets, Svg and deployed plugins).
Qt is Copyright (C) The Qt Company Ltd. and other contributors.
License: GNU Lesser General Public License version 3 (LGPLv3), which incorporates
the GNU GPL version 3. Full texts: LICENSES/LICENSE.LGPLv3 and LICENSES/LICENSE.GPLv3.
Notices for third-party code inside Qt: LICENSES/qt-third-party/.
Qt source and licensing information:
https://www.qt.io/licensing/open-source-lgpl-obligations
https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/

Qt DLLs are shipped unmodified, remain separate and can be replaced with compatible
versions. Help > About Qt in the application shows Qt's own notice.

## Microsoft Visual C++ Redistributable

Microsoft Visual C++ Redistributable is distributed through its official installer;
its Microsoft license terms apply. Windows BCrypt is a system component.

Additional deployed Qt plugins may have their own third-party notices; see the
Qt distribution and source modules for the corresponding component notices.

## EFF Long Wordlist

Copyright Electronic Frontier Foundation. Created by Joseph Bonneau.
Source: https://www.eff.org/files/2016/07/18/eff_large_wordlist.txt
SHA-256 (original bytes): addd35536511597a02fa0a9ff1e5284677b8883b83e986e43f15a3db996b903e
License: Creative Commons Attribution 4.0 International (CC BY 4.0), according to
https://www.eff.org/copyright (no alternate notice in the source file).
https://creativecommons.org/licenses/by/4.0/
Full legal text is included in LICENSES/EFF-CC-BY-4.0.txt.
The original wordlist is embedded unchanged; runtime parsing removes dice codes
without changing the words or order. Pass is not endorsed by EFF.


## Offline strength estimator (zxcvbn-c)

Copyright (c) 2015-2017 Tony Evans; dictionaries derive from Dropbox zxcvbn (MIT).
Vendored zxcvbn-c (MIT), adapted from Pass-SSL v2.2.2; see third_party/zxcvbn-c/PASS-INTEGRATION.md and LICENSES/zxcvbn-*-MIT.txt. No OpenSSL dependency.

## Qt corresponding source and replacement

Qt DLLs and plugins remain unmodified, separate and replaceable. To use a
compatible user-built Qt, close Pass and replace the Qt DLLs and matching
plugins together in the extracted application directory; keep their relative
paths. Rebuild Pass against that Qt if its ABI changes. Reverse engineering
for debugging modifications to these libraries is permitted. No signature or
activation check prevents running a compatible replacement.

Corresponding source for the shipped Qt 6.12.1 modules is available from Qt's
official server (these are third-party source downloads, separate from the
Pass application source in this repository):
- https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/qtbase-everywhere-src-6.12.1.tar.xz
- https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/qtsvg-everywhere-src-6.12.1.tar.xz

Both are unmodified upstream modules. Pass's source, CMake project,
resources and build scripts are published under the Plus tag. See README.md
for the pinned Windows toolchain and LICENSES/INDEX.md for the license files.

## Components no longer distributed

Mesa llvmpipe (opengl32sw.dll) with its LLVM code, and Microsoft
D3DCompiler_47.dll, were shipped up to v2.0 Plus. v2.0.1 Plus does not contain
them. Their notices remain with that release under the tag `v2.0-plus`.
