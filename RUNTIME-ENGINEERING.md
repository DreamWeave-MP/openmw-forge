# Linux runtime engineering progress

Started from Forge `cd19f542`, the same revision as the December audit. The audit and its review archive are preserved in the original checkout. Implementation is in a local worktree on `runtime-dependency-engineering`.

| Work | Status and evidence |
| --- | --- |
| Runtime inventory | ELF parsing, archive/tree inputs, deterministic dependency candidates and an unversioned-symbol fixture are implemented. The local OpenGL tree took 7.31 s and 293,772 KiB peak RSS for 268 ELF files, 348 links and 37,217,204 bytes of JSON. Streaming JSON by entry cut peak RSS from 752,872 KiB in the first implementation. |
| Staging provenance and ownership | Runtime sidecars capture OpenMW build/game assets, Qt and vcpkg inputs, RPM provenance when available, exclusions and differing competing inputs. Ownership is reporting-only. Both published and local packages can be inspected without assuming an origin for historical files. |
| Minimal and graphics qualification | Debian 13 RADV qualification extends a separate already-tested minimal image. Rich Debian/Fedora lanes inspect Vulkan and Mesa GL providers, report observed overlaps and warnings, and run eager Lavapipe enumeration. The real glibc fixture fails independently for each XCB SONAME and passes after removing both obsolete providers. |
| Expat, Fontconfig and feature coverage | Pending independent runtime experiments. The audit showed a warning and a compatibility risk, with no approved removal. |
| Packaging, CI and documentation | Pending qualification and implementation in separate commits. |

The available OpenGL package is a local proxy. Forge did not have a published mainline profile at the audit snapshot. A fresh release build or hardware test needs separate evidence before its results can be reported as verified.
