# Third-party components — 2.30.2 custom (headerfix1)

## DLT Viewer / QDlt / plugins

Copyright notices and MPL 2.0 terms are retained in the source files and the accompanying [LICENSE.txt](LICENSE.txt) / [MPL.txt](MPL.txt). This custom build was modified on 2026-12-02 to add column-header filtering and the headerfix1 painting repair. It is not an official COVESA release.

This checkout contains the complete native application/library/plugin sources at its root [CMakeLists.txt](CMakeLists.txt). The matching complete sources and build scripts accompany the binary as the separate 2.30.2 custom source archive; the archive retains the native sources under `gui-source/dlt-viewer-2.30.2`, including notices and native build inputs, with the CLI sources and build/package scripts at the outer root. The matching modified sources must remain available when redistributing this build. Git history, build caches, artifacts, private logs/databases and historical test reports are not part of that source archive. See [GUI_RELEASE_2.30.2.md](GUI_RELEASE_2.30.2.md) for the two supported layouts and packaging boundary.

## Qt 5.15.2

The default Windows package uses unmodified, dynamically linked Qt 5.15.2 libraries and plugins: Core, Concurrent, Gui, Network, PrintSupport, SerialPort, Widgets and Svg. Qt is copyright The Qt Company Ltd. and other contributors. The open-source Qt libraries and their use are covered by GNU LGPL version 3 (or the applicable alternative license supplied by Qt). Copies of GNU GPL version 3 and GNU LGPL version 3 are provided in the `licenses/Qt` directory of both archives.

Users may replace these DLLs/plugins with interface-compatible modified versions and may reverse engineer the combined application for debugging such modifications. No signing key, activation, special installation procedure or installation restriction is imposed by this portable custom build. Keep the same runtime names/architecture or rebuild the accompanying source against the desired Qt version.

The corresponding unmodified Qt 5.15.2 source, including module-specific licensing and third-party notices, is available from the Qt Project's designated archive:

- https://download.qt.io/archive/qt/5.15/5.15.2/single/qt-everywhere-src-5.15.2.zip
- https://code.qt.io/cgit/qt/
- https://doc.qt.io/qt-5/licenses-used-in-qt.html

When redistributing Qt binaries, maintain equivalent access to the matching Qt source and applicable notices; a link is not a substitute for checking the distributor's continuing obligations. Qt's bundled third-party components keep their own licenses. This package does not change Qt or claim ownership of it. Toolchain paths can be overridden, but using a different Qt version requires updating the matching source-access information and notices before redistribution.

## MinGW-w64 / GCC runtime

The default package uses the unmodified MinGW 8.1.0 x64 runtime DLLs from the matching Qt toolchain, including libgcc, libstdc++ and winpthreads. GCC runtime use is subject to GPL version 3 with the GCC Runtime Library Exception; MinGW-w64 and winpthreads include their respective permissive notices. The toolchain-supplied license texts are included under `licenses/gcc`, `licenses/mingw-w64` and `licenses/winpthreads` in both archives. When overriding the MinGW path, retain the license texts for the actual redistributed runtime version.

- https://gcc.gnu.org/releases.html
- https://gcc.gnu.org/onlinedocs/libstdc++/manual/license.html
- https://www.mingw-w64.org/

The local Python CLI requires separately installed Python 3.10+ and uses only its standard library; Python itself is not included in this package. No warranty or ECU safety/acceptance certification is provided by successful build or test results.