+++
title = "Linux runtime dependencies"
weight = 64
+++

Forge builds on AlmaLinux 9 and checks the runtime archive against
`GLIBC_2.34`, `GLIBCXX_3.4.29` and `CXXABI_1.3.13`. The launchers find the
archive's own libraries relative to the package and also load libraries from
the target system. Run the launchers from the extracted distribution.

## Ownership

| Owner | Components and requirements |
| --- | --- |
| Linux distribution | glibc and the compiler runtime, X11 and core XCB, Wayland clients, Vulkan and GL/EGL/GLX dispatch, vendor ICDs and DRI drivers, DRM/GBM, graphics-driver LLVM, audio backends, NSS/GSSAPI, and OpenSSL and the CA store where the Qt TLS backend needs them. Install the matching userspace driver for the display stack and GPU. |
| Linux distribution | XCB DRI3 and Present must match the host graphics stack. So must Expat, which Mesa's drivers load. Players don't install it: the distribution's graphics packages already depend on it. |
| Forge | The matched Qt modules and supported platform/feature plugins, OpenSceneGraph and its plugins, SDL, OpenAL Soft, FFmpeg and other engine-specific SDK libraries. The engine and Qt currently use separate ICU ABI majors. |
| Forge compatibility exceptions | Fontconfig, selected XCB extensions and xkbcommon, and shared libraries such as zlib, zstd, libxml2 and D-Bus are reviewed individually. Fontconfig reads host configuration and font data. A minimal system still needs a usable font and font configuration for the GUI. |
| SDK only | Build tools and support libraries that lack a supported runtime consumer. Forge leaves vcpkg's `libpkgconf` in the SDK. Qt Designer and ICU tools/test candidates remain visible in inventory for further qualification. |

SDL's X11 input and cursor support use the host `libXi.so.6` and
`libXcursor.so.1`. The client packages are `libxi6` and `libxcursor1` on
Debian and Ubuntu or `libXi` and `libXcursor` on Fedora and AlmaLinux.

The separate minimum smoke and graphics image definitions in
`src/native_smoke.jsl` give distro-specific package names. Install graphics
and functional-test packages only in the graphics-enriched lane. Use the
minimum lane to catch application dependencies that additional packages
could supply transitively.

## Inspect and compare an archive

```sh
forge inventory --archive openmw-Linux-64Bit.tar.gz \
  --inventory-output review/inventory.json --inventory-index review/index.json \
  --inventory-profile clockwork

forge inventory --archive next/openmw-Linux-64Bit.tar.gz \
  --inventory-output next/inventory.json --inventory-index next/index.json \
  --inventory-profile clockwork --inventory-baseline review/index.json \
  --inventory-baseline-sha256 "$baseline_index_sha256"
```

Use the index digest from the qualified run. Profiles and feature sets must
match. Keep output paths outside any tree under inspection. Use
`--inventory-provenance` with the archive's matching
`.forge-runtime/<archive-stem>.provenance.json` to recover source selection
and staging decisions. Pass `--inventory-host` to also record this machine's
linker cache. The inventory reads ELF metadata without running package files.
Candidate ELF edges and declared plugin/back-end edges are separate from
the loader observations produced by smoke tests. Internal reports and
provenance stay outside player archives.

## Investigate resolution

Check `externalNeeds` and the consumer's `needed`, `runpath` and candidate
`providers` in the inventory. For a trusted artifact, run the following
inside the extracted package on the affected distro to check a specific
binary with the wrapper's library directory.

```sh
LD_LIBRARY_PATH="$PWD/lib" ldd -r ./openmw.x86_64
LD_DEBUG=libs,versions LD_BIND_NOW=1 ./openmw --version
```

Read the output for missing relocations even when `ldd` exits successfully.
Run application-provided plugin symbols in the application or matching
probe process when isolated relocations are ambiguous. For graphics, compare
the selected paths under the packaged search path and with the host defaults.
An overlap is an observation. A missing strong symbol, incompatible
version, or failed initialization is actionable. Once a SONAME is loaded,
another component can reuse it. More specific RUNPATHs are a future option
for isolated tools after profiling and qualification.

## Add or qualify a dependency

Review the selection in `src/native_package.jsl` and the ownership rule in
`src/runtime_policy.jsl`. Name the executable, plugin, or feature requiring
it. Add a narrowly scoped dynamic declaration and functional test when the
consumer uses discovery. Compare both profiles against a digest-pinned
baseline and run the existing gates. Keep the minimum smoke images free of
extra providers that could hide a packaging omission.

```sh
forge smoke --archive openmw-Linux-64Bit.tar.gz --with-qt \
  --distros almalinux-9,ubuntu-22.04,ubuntu-24.04,debian-13,fedora-latest

forge smoke --archive openmw-Linux-64Bit.tar.gz --with-qt \
  --distros debian-13,fedora-latest --graphics-smoke --runtime-probe-dir /path/to/probes

jess run --trusted --package . tests/runtime_relocations.jsl
```

Add `--require-feature vulkan` for Clockwork. `forge probes` builds the probes
with the same ABI and SDK as OpenMW. Run it after a build, which leaves the SDK
and Qt extracted under `--deps-prefix`.

```sh
forge probes --source tests/runtime-probes --output-dir /path/to/probes
```

The graphics lane checks host RADV, ANV, Lavapipe, GLVND, EGL, GLX and the
available Mesa DRI module. Probes use a software Vulkan device and GL context.
They verify Qt XCB, Wayland and offscreen selection, plugin origin, glyphs,
image decoding, SQLite and the TLS backend, SDL X11 with XInput2 and Wayland,
OSG image, font and serializer discovery, and OpenAL null and ALSA playback. Certificate
verification, GPU-specific rendering and real desktop/audio sessions require
separate environments.

For a headless device-creation check on a machine with a real GPU, run the
probe from the extracted package directory and select that driver's native
manifest. This initializes the device without rendering a frame.

```sh
LD_LIBRARY_PATH="$PWD/lib" LD_BIND_NOW=1 VK_DRIVER_FILES=/path/to/native_icd.json \
  /path/to/probes/forge-probe-vulkan --hardware
```

The relocation fixture reproduces the original XCB failure using tiny
providers with the same SONAME as DRI3 or Present and either a missing DRI3
import or a missing Present import. It verifies eager relocation fails for
each provider independently, and succeeds once the replacements are removed.
The default Vulkan Debian 13 smoke adds the real Mesa RADV library in a
separate image layer. CI runs the full graphics and functional matrix on every
new build. Local runs opt in with `--graphics-smoke`.
