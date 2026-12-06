# COMPILE-FDCX.md — building the FDCX node

Build reference for `fdcxd` / `fdcx-cli` / `fdcx-qt`. The build uses the **`depends` system on
both platforms** (self-contained, reproducible libraries) — the same flow, only the `HOST` triplet
changes. Generic upstream docs: `depends/README.md`, `doc/build-unix.md`, `doc/build-windows.md`.

## Source

FDCXHash lives in its own repository, a submodule at `src/fdcx-hash`, so clone with it:

```bash
git clone --recursive https://github.com/fdcx-chain/fdcx-core.git
```

In an existing clone: `git submodule update --init`.

## Prerequisites (Debian)

`depends` build tools (no `-dev` libraries needed — `depends` builds every library itself). This
matches `depends/README.md`; `bison` and `ninja-build` are needed by the `depends` build of Qt (the
GUI dep), not by the node's own top-level CMake (which uses Make):

```bash
sudo apt install cmake curl make patch bison g++ ninja-build pkgconf python3 xz-utils
```

For the Windows cross-compile, also install the MinGW toolchain and select its **posix** variant:

```bash
sudo apt install g++-mingw-w64-x86-64-posix
sudo update-alternatives --config x86_64-w64-mingw32-g++   # choose the *-posix line
sudo update-alternatives --config x86_64-w64-mingw32-gcc   # choose the *-posix line
```

## Build flags

FDCX builds with `-DBUILD_GUI=ON -DWITH_ZMQ=ON -DWITH_USDT=ON -DENABLE_IPC=OFF -DBUILD_TESTS=OFF -DBUILD_TX=ON
-DBUILD_UTIL=ON -DBUILD_WALLET_TOOL=ON` (plus
`NO_IPC=1` for `depends`). `CMAKE_BUILD_TYPE` is `RelWithDebInfo` (the `depends` default).

| Flag | Notes |
| --- | --- |
| `-DBUILD_GUI=ON` | Builds `fdcx-qt`. Omit for a headless build (skips Qt — much faster). |
| `-DWITH_ZMQ=ON` | Enables the node's ZMQ block/tx notification interface (consumed by pool/explorer software). |
| `-DWITH_USDT=ON` | USDT tracepoints for perf/debug tracing. Optional. |
| `-DENABLE_WALLET=ON` | Default. Wallet support. |
| `-DBUILD_TESTS=ON` | Default. Builds `test_bitcoin`; add `-DBUILD_TESTS=OFF` for a faster build. |
| `-DBUILD_TX=ON -DBUILD_UTIL=ON -DBUILD_WALLET_TOOL=ON` | Build `fdcx-tx`, `fdcx-util`, `fdcx-wallet`. Their default follows `BUILD_TESTS`, so with `-DBUILD_TESTS=OFF` they are left out unless turned on. The installer needs `fdcx-tx` and `fdcx-wallet`. |
| `-DENABLE_IPC=OFF` + `NO_IPC=1` | Drops the unused multiprocess binaries + Cap'n Proto. `NO_IPC=1` gates `depends` (the cmake flag alone doesn't); Windows skips it by default. |

## Linux (native host, via depends)

```bash
# HOST defaults to x86_64-pc-linux-gnu
make -C depends NO_IPC=1 -j"$(nproc)"
cmake -B build --toolchain depends/x86_64-pc-linux-gnu/toolchain.cmake -DENABLE_IPC=OFF -DBUILD_GUI=ON -DBUILD_TESTS=OFF -DBUILD_TX=ON -DBUILD_UTIL=ON -DBUILD_WALLET_TOOL=ON -DWITH_ZMQ=ON -DWITH_USDT=ON
cmake --build build -j"$(nproc)"
```

Output in `build/bin/`: `fdcxd`, `fdcx-cli`, `fdcx-qt`, `fdcx-tx`, `fdcx-util`, …

## Windows (cross-compile from Linux, via depends)

Use a separate build dir so it doesn't clobber the Linux `build/`:

```bash
make -C depends HOST=x86_64-w64-mingw32 -j"$(nproc)"
cmake -B build-win --toolchain depends/x86_64-w64-mingw32/toolchain.cmake \
      -DBUILD_GUI=ON -DWITH_ZMQ=ON -DENABLE_IPC=OFF -DBUILD_TESTS=OFF -DWITH_USDT=OFF \
      -DBUILD_TX=ON -DBUILD_UTIL=ON -DBUILD_WALLET_TOOL=ON
cmake --build build-win -j"$(nproc)"
```

`-DWITH_USDT=OFF` here: USDT tracing is Linux-only (needs `sys/sdt.h`), so it's a Linux-build flag only.

Output in `build-win/bin/`: `fdcxd.exe`, `fdcx-cli.exe`, `fdcx-qt.exe`, …

### Windows release: installer and zip

A release ships both, like Bitcoin Core: `fdcx-win64-setup.exe` (Start menu, uninstaller, `fdcx:` links) and a zip of
the same programs for servers and portable use. The installer holds no test program, so a release `build-win` is
configured with `-DBUILD_TESTS=OFF`. It needs NSIS and zip:

```bash
sudo apt install nsis zip
cmake -B build-win --toolchain depends/x86_64-w64-mingw32/toolchain.cmake \
      -DBUILD_GUI=ON -DWITH_ZMQ=ON -DENABLE_IPC=OFF -DBUILD_TESTS=OFF -DWITH_USDT=OFF \
      -DBUILD_TX=ON -DBUILD_UTIL=ON -DBUILD_WALLET_TOOL=ON
cmake --build build-win -j"$(nproc)"
cmake --build build-win --target deploy
(cd build-win/release && zip -9 ../fdcx-win64.zip *.exe)
```

`deploy` strips copies of all programs into `build-win/release/` and makes `build-win/fdcx-win64-setup.exe`; the
zip is made from the same stripped copies. Rename both with the version before publishing. The programs in
`build-win/bin/` keep their symbols for the sidecars below.

## Symbols & stripping for distribution

The build is `RelWithDebInfo`, so **every** binary carries debug symbols (not just `fdcx-qt` — that's
just the extreme case: static Qt → ≈580 MB `fdcx-qt.exe`). Symbols are what turn a user's crash — e.g.
inside FDCXHash — into a real stack trace, so we **keep** them. But they don't belong **inside** the
shipped binary.

**Recommended: split the symbols into a sidecar, ship the stripped binary, keep the sidecar.** This
gives a small download AND full debuggability — you don't have to choose. Per binary:

```bash
# Linux — split debug info for every produced binary
for b in build/bin/*; do
  objcopy --only-keep-debug "$b" "$b.debug"      # 1. symbols -> sidecar
  strip "$b"                                      # 2. shrink the shipped binary
  objcopy --add-gnu-debuglink="$b.debug" "$b"     # 3. link them so a debugger auto-finds the symbols
done

# Windows (cross) — same three steps with the MinGW tools, over build-win/bin/*.exe
for b in build-win/bin/*.exe; do
  x86_64-w64-mingw32-objcopy --only-keep-debug "$b" "$b.debug"
  x86_64-w64-mingw32-strip "$b"
  x86_64-w64-mingw32-objcopy --add-gnu-debuglink="$b.debug" "$b"
done
```

- **Ship** the stripped binary — static-Qt GUI ~40–70 MB, `fdcxd` ~30–50 MB, CLIs a few MB.
- **Keep on the build box** the `.debug` sidecars, matched to that exact commit.
- **When a user crashes:** load the stripped binary + its `.debug` in `gdb` → fully symbolized trace,
  FDCXHash frames included. Nothing is lost by shipping stripped.

The M9 Guix release build does exactly this automatically (stripped binary + separate debug file), so
this manual split is only for ad-hoc/test builds. (The M9 Guix release build strips automatically —
stripped binary + a separate debug file — so this manual step is only for ad-hoc/test builds.)
