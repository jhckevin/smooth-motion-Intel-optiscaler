# Smooth Motion Intel for OptiScaler

<img src="art/logo.svg" width="320" alt="Smooth Motion Intel">

[简体中文](README.zh-CN.md) · [Windows x86_64 download](https://github.com/jhckevin/smooth-motion-Intel-optiscaler/releases/latest)

An independent Intel XMX frame-generation provider for OptiScaler. It receives consecutive RGB back buffers through the D3D12 frame-generation swapchain, runs the FP16 model with Vulkan on the same adapter, and returns the midpoint to the FidelityFX presentation path. The intended mode is 2× in SDR. The standalone desktop capture application is maintained [separately](https://github.com/jhckevin/smooth-motion-intel).

## Install

1. Download the Windows x86_64 ZIP from Releases. Keep a copy of the game's current OptiScaler files and settings. The archive includes the upstream OptiScaler host as `dxgi.dll`, the AMD loader and pacer, the XMX provider, and its worker.
2. Extract into an empty staging folder. Obtain the exact [R996 Windows x86_64 Full ZIP](https://github.com/jhckevin/smooth-motion-intel/releases/tag/v0.1.0-preview.3) if you have rights to use its model. Leave that ZIP intact. In PowerShell, from the staging folder, run:
   ```powershell
   .\Import-Model.ps1 -ModelArchive 'D:\Downloads\SmoothMotion-Intel-R996-Windows-x86_64-Full.zip'
   ```
   The importer checks the archive and all 237 resulting files. It publishes the model directory only after verification succeeds. Re-running the command verifies an existing installation.
3. With the game closed, place the staged files beside the **64-bit game executable** in a supported D3D12 title. Use a clean slot for the DXGI loader. Keep any previous proxy or configuration backed up separately. Run `.\Configure.ps1` **at the final location** to create a profile with absolute provider paths. If an INI already exists, `.\Configure.ps1 -DryRun` prints the entries to merge. The script refuses to overwrite an existing INI.
4. Enable the game's supported frame-generation input. The provided profile selects `FGInput=fsrfg`, `FGOutput=fsrfg`, and `Provider=SmoothMotion-XMX`. The FSR FG output label selects the provider interface. Confirm operation through a worker session under `OptiScaler/custom/SmoothMotion-XMX/ffx_fg/runtime/runs`. A rising count of `generated-recorded` entries confirms generated submissions. Actual display cadence requires separate measurement.

To roll back, close the game, remove the files introduced by this package, and restore the backed-up proxy and INI. Moving an installation requires regenerating or editing its absolute provider paths.

## Compatibility and validation

Recommended hardware is Intel Arc B390. Other adapters require compatible Vulkan matrix operations and cross-API texture/fence sharing. Their support is unverified. This preview targets SDR RGB8, the D3D12 FFX input route and 2× presentation. Additional offscreen warp phases have no validated native 4× presentation path. The worker uses the 1920×1080 graph manifest with native-size input/output textures.

The previous development host and this provider revision were tested on B390 with a 30 FPS synthetic source. In matched 300-second runs the baseline averaged 57.87, 58.14 and 58.00 distinct observed refreshes/s at 1920×1080, 2560×1440 and 2880×1800. These measurements do not establish performance with this packaged host in a specific game. See [release validation](VALIDATION.md).

## Build and licenses

From an x64 Visual Studio 2022 developer prompt with the Windows SDK and C++/WinRT headers, run `build.cmd`. It builds the provider DLL in the repository root and `worker-src/SmoothMotion-XMX-Worker.exe`. These replace their namesakes in the distribution. The upstream host is a separate, unmodified GPL component. [Component versions, source and notices](THIRD-PARTY.md) · [Original project code license](LICENSE) · [Converted model notice](MODEL-NOTICE.md).
