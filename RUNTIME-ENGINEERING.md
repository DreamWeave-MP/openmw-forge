# Linux runtime engineering progress

Started from Forge `cd19f542`, the same revision as the December audit. The audit and its review archive are preserved in the original checkout. Implementation is in a local worktree on `runtime-dependency-engineering`.

| Work | Status and evidence |
| --- | --- |
| Runtime inventory | ELF parsing, archive/tree inputs, deterministic dependency candidates and an unversioned-symbol fixture are implemented. The local OpenGL tree took 7.31 s and 293,772 KiB peak RSS for 268 ELF files, 348 links and 37,217,204 bytes of JSON. Streaming JSON by entry cut peak RSS from 752,872 KiB in the first implementation. |
| Staging provenance and ownership | Runtime sidecars capture OpenMW build/game assets, Qt and vcpkg inputs, RPM provenance when available, exclusions and differing competing inputs. Ownership is reporting-only. Both published and local packages can be inspected without assuming an origin for historical files. |
| Minimal and graphics qualification | Debian 13 RADV qualification extends a separate already-tested minimal image. Rich Debian/Fedora lanes inspect Vulkan and Mesa GL providers, report observed overlaps and warnings, and run eager Lavapipe enumeration. The real glibc fixture fails independently for each XCB SONAME and passes after removing both obsolete providers. |
| Expat, Fontconfig and feature coverage | Qt glyphs, PNG/JPEG, SQLite and TLS backend, SDL X11/Wayland, OSG format/font/serializer loading, OpenAL null/host ALSA and Lavapipe device passed on both cached payloads in Debian 13 and Fedora. Five font-enriched targets passed all four Expat/Fontconfig variants. Native Expat also passed eager Fontconfig binding on the five minimal targets and removed Fedora's Mesa version warning. Deleting the system provider gave a `libexpat.so.1` error. Keep bundled Fontconfig because it was missing on every minimal target. |
| Packaging, CI and documentation | The release workflow records a digest-bound index and inventory before smoke and uploads them independently of the player archive. Extended jobs use SDK-built probes and both profiles' immutable candidate archives. An optional manually selected prior-run baseline requires the exact index SHA-256 and matching profile/features. |

## Qualification inputs

- Clockwork executables came from Forge's archive for OpenMW commit `2461b2344890b2df67cf861fdcd34ad9bb001b08`. The downloaded archive SHA-256 was `4fda67f01738299cc094ea7f44218ba979f77ca06984134cea9a3686928917ac`.
- The available OpenGL executables came from the local `prev-openmw-dev` Forge package. This is a proxy for the upstream profile. Forge did not have a published mainline profile at the audit snapshot.
- Both sets were repackaged on AlmaLinux 9 using the same cached SDK and corresponding compiled executables for each comparison. The baseline included the previous DRI3 and Present exclusions. The compared packages used the same recipe inputs across the baseline, Expat-only stage and final stage. The executables were reused from those packages, so this is package qualification with cached ELF inputs.
- Actual Debian 13 Mesa 25.0.7 RADV failed with the historical DRI3 provider alone on `xcb_dri3_import_syncobj_checked` and `xcb_dri3_free_syncobj`, and with the historical Present provider alone on `xcb_present_pixmap_synced`. The corrected package selected both native providers and eager relocation passed. The synthetic regression also confirms ordinary `ldd` misses the deliberately unresolved function.

## Measured package impact

Sizes are bytes. Normalized sizes use a name-sorted tar with epoch timestamps,
numeric root ownership and `gzip -n -6`. Installed sizes sum regular file
lengths. Every sample contained 11 executables and 66 plugins.

| Payload | Stage | ELF | Libraries | Symlinks | Installed | Normalized gzip | Forge release archive |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Clockwork | Baseline | 265 | 188 | 344 | 386,828,623 | 145,908,035 | 145,921,255 |
| Clockwork | Host Expat | 264 | 187 | 342 | 386,614,714 | 145,829,356 | 145,850,855 |
| Clockwork | Host Expat and SDK-only pkgconf | 263 | 186 | 340 | 386,513,690 | 145,798,799 | 145,810,613 |
| OpenGL proxy | Baseline | 265 | 188 | 344 | 305,146,433 | 115,641,806 | 115,646,920 |
| OpenGL proxy | Host Expat | 264 | 187 | 342 | 304,932,524 | 115,566,756 | 115,575,579 |
| OpenGL proxy | Host Expat and SDK-only pkgconf | 263 | 186 | 340 | 304,831,500 | 115,531,054 | 115,535,944 |

Each package saved 314,933 installed bytes. Normalized gzip saved 109,236
bytes for Clockwork and 110,752 bytes for the OpenGL proxy. Excluding pkgconf
alone accounted for 101,024 installed bytes in each repack. The local
`libSDL2-2.0.so.0.3200.10.no-xcursor.bak` added 2,309,328 installed bytes to
the older sample. The clean cached SDK used for this comparison lacked that
file.

The remaining ELF providers kept identical digests and version requirements.
Both flavors still reach `GLIBC_2.34`, `GLIBCXX_3.4.29` and
`CXXABI_1.3.13`. Expat was the only added external ELF requirement.
Fontconfig had 11 strong unversioned `XML_*` imports. Fedora Mesa selected
the native versioned Expat and the prior version-information warning
disappeared. Removing native Expat from a disposable Debian 13 image produced
an unresolved `libexpat.so.1`. Removing the Qt offscreen plugin from a
disposable final package also failed with the expected platform error.

Final repack SHA-256 values were
`fa62d668505b30a3ea0950d4c7e02aab34461cfa0b63b16d196a0857e9b4633f` for
Clockwork and
`4149ddfeab68bfd6b3963a9cc27dade0f3235534a3ed4a7a443ee1560479accf` for the
OpenGL proxy.

The final Clockwork archive inventory took 16.57 s and 410,392 KiB peak RSS
and produced 46,565,995 bytes of JSON. The OpenGL archive took 13.23 s and
325,112 KiB peak RSS and produced 37,494,081 bytes of JSON. Times include the
immutable archive snapshot, safe extraction, file hashing, symbols,
serialization and baseline comparison.

## Scope of the remaining ownership work

- The final staged payloads have no duplicate SONAME providers. Five colliding ICU SDK input filenames are unversioned development aliases. Both distinct ICU majors have legitimate consumers and remain installed. The provenance identifies which SDK's unversioned names won selection.
- The report still identifies 96 libraries with no static path from a reviewed root. This is a review queue. It includes families with discovery-based loading. Qt Designer, QML/Quick and ICU tooling candidates need separate family checks and a release-profile build before a broader staging change.
- Fedora's system Fontconfig avoids cache/configuration warnings seen with the bundled provider. It was unavailable in every minimum image and only the font-enriched lanes demonstrated native Fontconfig's functionality. Retaining the packaged provider keeps the minimum contract. Whether to add a new native Fontconfig requirement merits a separate change.
- Graphics and audio checks observed overlap with packaged zlib, zstd, libxml2, D-Bus and systemd-related libraries. Use per-SONAME and per-consumer investigation before changing those exceptions. No new fatal relocation was observed for those families on the two graphics targets.
- No graphics SDK upgrade was required. An unchanged wrapper retains existing launch and debugging semantics. A future experiment with narrower search paths must check the process loader's reuse of already-loaded SONAMEs.
- Complete release qualification requires verified fresh upstream and Clockwork profile builds, a hosted release-workflow run with a same-profile qualified baseline, and game rendering on real GPU/desktop combinations. A fresh mainline compile, AMD hardware and the Clockwork KDE workspace-switch issue are outside the measured results here.

The Expat and pkgconf selections are isolated changes. When diagnosing a
regression, revert only the affected selection, repackage the identical ELF
inputs, and repeat the same-profile inventory comparison and failing smoke
lane. The original DRI3/Present exclusions and Debian RADV check remain part
of the baseline for those comparisons.

## Regression coverage

The source and packed JPK suites passed 206 cases in aggregate. The
standalone executable passed 263 integration assertions, including release
preflight, candidate recovery, SDK cache validation, artifact integrity,
archive inspection, deterministic output and output isolation. Strict
Jess validation, style, 16 embedded asset comparisons, both release-profile
dry runs and `actionlint` also passed.

The two final staged payloads passed all 15 host checks and all 10 functional
probes on stock Debian 13 and Fedora graphics lanes. Those results include
software device and context initialization. The probes did not exercise
a TLS handshake, hardware Vulkan rendering, a real audio server or a KDE
desktop session.

The X11 SDL probe initially passed on both graphics lanes while SDL silently
fell back after `libXi.so.6` was missing. The stricter test checks that SDL
loads both host input and cursor libraries and negotiates XInput2 on the X
server. It failed on both original graphics images and passed on both
enriched images for each package. Minimal closure checks used the original
minimal image requirements.

Headless Vulkan instance and logical-device creation also passed on the
local Fedora-derived Bazzite 45 host with its Intel UHD Graphics (Mesa ANV,
`/usr/lib64/libvulkan_intel.so`) and NVIDIA GeForce RTX 2070 Super
(`/usr/lib64/libGLX_nvidia.so.0`). The process used Clockwork's packaged
library directory and eager binding. Each run was pinned to its native ICD
manifest. The hardware check did not render a frame or open a display.

| Distribution | Clockwork minimal | OpenGL proxy minimal | Eager host and functional checks |
| --- | --- | --- | --- |
| AlmaLinux 9 | Passed | Passed | Untested |
| Ubuntu 22.04 | Passed | Passed | Untested |
| Ubuntu 24.04 | Passed | Passed | Untested |
| Debian 13 | Passed | Passed | Passed both |
| Stock Fedora 45 | Passed | Passed | Passed both |
| Debian 12, Arch, openSUSE Tumbleweed, Void glibc | Untested | Untested | Untested |

Each minimum pass included dependency closure for 263 ELF entries and startup
for the 11 executable and wrapper pairs, including launcher, editor and wizard.
The separate default Debian Clockwork RADV lane passed on the final repack.
The same lane's relocation check failed for each incompatible historical
provider independently and reported its selected path and missing symbol.
The deliberate old XCB, missing Expat, missing Qt offscreen plugin and
missing XInput2 controls failed as intended.
