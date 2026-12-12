# Runtime Orbit in Vita3K

Runtime Orbit (`MBVK00003`) draws an amber diamond and twelve orbiting satellites. It uses [vita-runtime](https://github.com/ryannoble/vita-runtime) for drawing, Vita platform services, logging and controller polling. The host and ARM builds use the same software rasterizer. The Vita executable copies its RGBA output into alternating 960×544 display buffers and waits for vblank. It reserves 12 MiB of heap and 4 MiB of CDRAM for the two buffers.

This tests a portable C scene and the emulator display path. It does not exercise the upstream vitaGL backend, shader compilation, audio, Unity, or game data. It provides no physical hardware timing evidence.

## Build and test

From the repository root, use the [Vita smoke test toolchain](vita-smoke.md), CMake and Git. The dependency lives in the ignored `.tools` directory. For a fresh checkout:

```sh
git clone https://github.com/ryannoble/vita-runtime.git .tools/vita-runtime
git -C .tools/vita-runtime checkout --detach 4f88eedd4e90b414c1aeab40b3efa4f79fb3e4e3
mise exec -- cmake -S vita/runtime -B .tools/orbit-host -DHOST_TEST=ON
mise exec -- cmake --build .tools/orbit-host
mise exec -- ctest --test-dir .tools/orbit-host -R '^marker$' --output-on-failure
mise exec -- task vita:runtime
```

The host test checks the marker's position and that it leaves the previous location. The build validates `.tools/vita-runtime-build/megabonk-vita-runtime.vpk`. Set `VITA_RUNTIME_BUILD_DIR` to override the output directory.

## Run

Use the [Vita3K desktop release](https://github.com/Vita3K/Vita3K/releases/tag/continuous) with the SDL frontend and GNU `timeout`. Put the macOS app in `.tools/Vita3K.app` or set `VITA3K` to the executable. Run from the repository root:

```sh
bash vita/runtime/verify.sh
```

Leave the controls idle. The script creates a fresh `.tools/orbit.*` directory for the virtual filesystem, config and launch log. Vita3K can still write its ordinary application logs and shader cache. The script passes the VPK directly for installation and launch, stops the emulator after 20 seconds and compares the guest's `ux0/data/runtime-orbit/log.txt` against `vita/runtime/expected.txt`. A missing or incomplete log fails the check.

On Apple silicon with Vita3K v0.2.1 `4579-3bae7db7` and Vulkan, a fresh profile without firmware produced the expected left, center, right, center, left sequence at frames 0, 60, 120, 180 and 240. The samples come from the submitted buffer after the display calls succeed, not a screenshot of the compositor. Missing firmware fonts and preloaded modules were logged but did not prevent this scene from running.

For an interactive run, launch the VPK directly. Hold Cross to freeze motion and press Start to exit.

```sh
.tools/Vita3K.app/Contents/MacOS/Vita3K --frontend sdl .tools/vita-runtime-build/megabonk-vita-runtime.vpk
```
