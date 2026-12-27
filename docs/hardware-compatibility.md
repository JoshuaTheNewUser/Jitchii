# Hardware compatibility and performance

Lichii is an experimental Nintendo Switch and Switch 2 emulator. Hardware requirements vary substantially by game, renderer, driver, and emulated system generation. The figures below are low-memory development targets, not guarantees that every title will run.

## System memory

| Host RAM | Guidance |
|---|---|
| 6 GB | Minimum low-memory target. Expect tight memory headroom, paging, longer shader compilation, and some games not to run reliably. Close other applications. |
| 10 GB | Recommended low-end target. Provides more room for the operating system, emulator, game data, shader caches, and integrated graphics. |
| 16 GB or more | Preferable for demanding games, Switch 2 titles, and multitasking. |

These figures describe installed system RAM, not graphics VRAM. Integrated GPUs share system RAM, so the emulator limits their reported graphics-memory budget according to host memory and the Vulkan driver's available heap budget. The limit is a cache budget, not memory reserved at startup.

A game's emulated memory layout is separate from the amount of physical RAM installed in the PC. Meeting the host-RAM target does not guarantee that a particular Switch 2 title will fit or perform well.

## Graphics API and GPU support

The desktop renderer in this codebase is Vulkan-based. A GPU advertising DirectX 11 / Feature Level 11_0 alone is **not sufficient** to establish compatibility. The installed graphics driver must expose Vulkan and all mandatory Vulkan device features used by this build.

- Install a current, vendor-provided graphics driver where the operating system supports one.
- Check the GPU's actual Vulkan API version and feature support; do not use the DirectX feature level as a substitute.
- Integrated and entry-level GPUs may work when their Vulkan driver meets the requirements, but performance and game compatibility will vary.
- There is no Direct3D 11 rendering backend in this project. Supporting Direct3D 11 would require implementing and maintaining a separate renderer.

A GPU that only supports DirectX 11 and has no suitable Vulkan driver is unsupported by the current desktop renderer.

## Low-end performance guidance

- Start with **Use recommended settings**. The preset uses a half-resolution internal scale, low GPU accuracy, conservative integrated-GPU memory budgeting, asynchronous shader compilation, and persistent shader/pipeline caches.
- Lowering internal resolution reduces GPU pixel workload, but can make the image softer and cannot fix CPU bottlenecks.
- Keep the disk shader cache enabled. The first run may still stutter while shaders and pipelines are created.
- Avoid aggressive VRAM mode on systems with 6–10 GB RAM.
- Close memory-heavy applications before starting demanding games.
- Test each game separately. A game can be incompatible or CPU-limited even when the GPU and memory meet these targets.

## Windows 7 note

Windows 7 compatibility is a separate build target and remains experimental. A GPU may support Vulkan on a newer Windows version but lack a compatible Vulkan driver for Windows 7. The operating system, driver, and GPU must all support the same Vulkan features; a DirectX 11 driver alone does not make the Windows 7 build compatible.
