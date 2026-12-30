+++
title = "Scheduled releases"
weight = 30
description = "OpenMW Forge: Scheduled releases"
+++


This is a **separate** GitHub Actions workflow, not part of the Forge source
validation lane. It runs on standard `ubuntu-24.04` GitHub-hosted runners and
builds the payload inside AlmaLinux 9 Docker containers.

```yaml
on:
  schedule:
    - cron: '23 */4 * * *'
  workflow_dispatch:
```

## Select the OpenMW source

The scheduled **Das UberBranch** workflow builds **Clockwork Vulkan** from
`https://gitlab.com/OursCodeur/openmw.git` at `clockwork-alpha`. A manual
`workflow_dispatch` can choose `clockwork` (default) or `upstream` (official
`https://gitlab.com/OpenMW/openmw.git` at `master`). Both profiles execute
**the same** Forge build, GoogleTests, package, distro smoke, and publication
logic. The only source-specific parameters are encoded in
`ci/release-profiles.jsl`: source repository/ref, required CMake features,
release identity, and package namespace. Dependencies and builder-image
selection remain independent of renderer validation. Both source profiles
consume the same Linux vcpkg SDK: SDL2 is built with its `vulkan` feature
and X11/Wayland window backends enabled. This makes Vulkan window creation
available to Clockwork without enabling Vulkan rendering in upstream/master.
The manifest change invalidates the dependency SDK identity and requires a new
SDK build; CI does not perform frame capture or renderer verification.

SDL2 builds X11 Xcursor support only when `libXcursor-devel` is installed while it
compiles, and without it X11 and XWayland get one-bit cursors. Forge refuses an SDK whose
`include/SDL2/SDL_config.h` lacks `SDL_VIDEO_DRIVER_X11_XCURSOR`, both when it
exports one and before it configures OpenMW against one. To check a shipped build:
`strings lib/libSDL2-2.0.so.0 | grep libXcursor` prints `libXcursor.so.1`. It requires
XInput2 and XFixes from `libXi-devel` as well, so that relative mouse mode reads raw motion
instead of warping the pointer.
vcpkg's binary cache doesn't notice a change to the builder's `-devel` packages,
so such a change also gets a new cache namespace in `src/native_deps.jsl`.

OpenMW binaries in the build tree carry only the install RPATH, `$ORIGIN/../lib`, so on
their own they can't load the SDK's OSG or Qt. Clockwork runs one of them, `openmw-spirv`,
during the build to generate its shader variants and SPIR-V sets. Forge therefore puts the
SDK's `installed/<triplet>/lib` and Qt's `lib` directories on `LD_LIBRARY_PATH` for every
`cmake --build` and for the GoogleTests. The packaged RPATH stays the same.

The SDK builds OSG from openmw/osg at `e568aace` (PR #55, "correct-image-size"). The earlier pin
sized block-compressed images wrongly, so OpenMW's private DDS mapping fell back to a copy and
`ResourceImageManager.maps_dds_privately` failed.

The builder image installs `vulkan-validation-layers`. Clockwork's frame-graph GoogleTests
leave out a barrier on purpose and expect synchronization validation to report the hazard, so
without the layer they fail. The layer and its matching `spirv-tools-libs` come from the
AlmaLinux 9.7 vault at pinned versions, while everything else stays on 9.5. The 9.5 layer
(1.3.283) does not follow timeline-semaphore waits, so it reported hazards between frames that
OpenMW does wait for. Changing the layer changes the toolchain image, and with it the SDK cache
key, so the first run after the change rebuilds the dependency SDK.

The build and publish jobs run after jobs that may be skipped, so their `if` conditions start
with `!cancelled()`. They used `always()`, but GitHub re-evaluates a running job's `if` when a
run is cancelled and keeps the job if it is still true, so cancelling never stopped a build.

Only runs on `main` publish. A run started on another branch builds, tests and uploads its
candidate artifact, then skips the publish job.

Release tags follow the source identity: **Clockwork** publishes to
[`das-uberbranch`](https://github.com/DreamWeave-MP/openmw-forge/releases/tag/das-uberbranch)
and **upstream/master** publishes to
[`upstream`](https://github.com/DreamWeave-MP/openmw-forge/releases/tag/upstream).
The two profiles retain independent artifact namespaces and provenance, but share
the exact same dependency SDK, build and publication machinery. When switching from historical release tags, delete the old GitHub Releases
before rerunning the publisher. Deleting a release may leave its Git tag behind;
the standalone integrator safely retargets the historical `das-uberbranch` tag
to the new Forge `main` when necessary. No old releases or assets are migrated.
The publisher refuses to overwrite an existing release belonging to a different
OpenMW source.

Each run resolves its selected source to a full commit SHA and records that
revision in its archives, `SOURCE.txt`, and `PROVENANCE.json`. `jobs = 'auto'`
uses the available build-container CPUs; the release profile can instead cap
parallelism with an integer.

Clockwork releases set `lto = true` in their profile, which passes `--lto` to the build.
Links run one at a time and take much longer than normal ones; the binaries are smaller and
slightly faster. Upstream builds don't use it. The setting is part of the build-input
fingerprint, so changing it rebuilds the release.

## What qualifies a build

1. Verify the source, immutable builder, Jess runtime, and versioned build-input
   fingerprint; use a complete existing release when its identity matches.
2. Compile the engine with the selected profile's flags; run GoogleTests.
3. Produce matching runtime and debug archives and audit packaged ELF/ABI and
   dependency closure.
4. Execute package/launcher smoke tests on AlmaLinux 9 and Ubuntu 24.04.
   Clockwork also runs on Debian 13. Before launch, Forge runs `ldd -r` on
   Debian's Mesa Radeon Vulkan driver with the archive's library path active.
   This catches incompatible bundled libraries without GPU access. Recheck with
   `./openmw-forge-linux-x64 smoke --archive FILE --distros debian-13 --require-feature vulkan --with-qt`.
   These test binary and package viability; **there is no renderer startup,
   frame-rate, Lavapipe, example-suite, or Vulkan capture test**.
5. Upload the candidate with `SOURCE.txt`, `PROVENANCE.json`, and `SHA256SUMS`;
   the publish job revalidates the full identity and all SHA-256 entries before
   updating the selected prerelease. `SHA256SUMS` is uploaded last as a
   completion marker.

No `VULKAN-QUALIFICATION.txt` asset is generated or required for either source.
Vulkan support is still checked at configuration/compiled-feature/package
level for Clockwork, as appropriate for a build pipeline.

## Running qualification on the PR branch

Push a commit whose message contains `[qualify-clockwork]` to
`pr-04-clockwork-full-build`. The one shared workflow runs a full Clockwork
build with `force_rebuild=true`, but **skips the write-permissioned publication
job** for push events. Ordinary pushes do not launch a build.

For a deliberate publishing run, dispatch `das-uberbranch.yml` with
`release_profile=clockwork` (or `upstream`) from a GitHub-registered workflow.
GitHub scheduled workflows always run from the default branch, so the changed
four-hour schedule will not take effect until this branch is merged. Do not
activate release publishing on a PR by giving the push trigger write access.

A failed publishing job can be retried via `candidate_run_id` and, when needed,
`force_republish`. Candidate recovery requires the **same profile, source SHA,
recipe fingerprint, and checksum-verified release payload** as the current
preflight. A failed build never generates a publishable candidate.

## Local dry run

```sh
jess run --trusted --package . tools/uberbranch.jsl --release-profile clockwork --dry-run
jess run --trusted --package . tools/uberbranch.jsl --release-profile upstream --dry-run
```

The standalone toolchain/SDK preparation and build-only paths remain available:

```sh
jess run --trusted --package . tools/uberbranch.jsl --release-profile clockwork --prepare-deps --dry-run
jess run --trusted --package . tools/uberbranch.jsl --release-profile clockwork --build-only --dry-run
```

The split lets a verified SDK remain cached even if a later engine build fails.
No profile-specific renderer qualification stage or duplicate CI build path is
maintained.
