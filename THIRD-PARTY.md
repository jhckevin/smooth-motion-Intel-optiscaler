# Component licenses and exact sources

| Component | Distributed version and license |
|---|---|
| Smooth Motion Intel XMX integration and original worker code | Apache License 2.0, matching the standalone project. See LICENSE and NOTICE. |
| OptiScaler Windows x64 host (`dxgi.dll`) | Unmodified OptiScaler.dll from the official [v0.9.3 release](https://github.com/optiscaler/OptiScaler/releases/tag/v0.9.3), GPLv3. Original 7z SHA-256 e3ac655d60ec11b471ac8cc5f4d3758e4bce9151c86caa339d8f0700c00282e3. Host SHA-256 2369120927264bb2b120e7fb0940cb0b3242dc788417ab92fb99953555016511. |
| AMD FidelityFX loader and original pacing DLL | Unmodified binaries from the same upstream archive. The loader is renamed amd_fidelityfx_loader_dx12.dll. The AMD frame-generation DLL is renamed ffx-pacing-original.dll. License notices from the archive are in licenses/. AMD API headers retain their MIT notices. |
| Vulkan-Headers and Intel Level Zero headers | Upstream copyright and licenses are preserved in source-deps/vulkan and licenses/. The package uses the graphics drivers installed on the user's computer. |
| Model data | The converted weights are external to this release. The offline importer uses the separately obtained R996 Full archive. The included model layout updates and shaders have the scope described in MODEL-NOTICE.md. No vendor endorsement or license grant for third-party model material is implied. |

The corresponding upstream host source, including submodule revisions, is available at [OptiScaler commit 51e9fed70edd4f3cc8744a372b999437df5a33d5](https://github.com/optiscaler/OptiScaler/tree/51e9fed70edd4f3cc8744a372b999437df5a33d5). To obtain the source and upstream build files:

```sh
git clone --recurse-submodules --branch v0.9.3 https://github.com/optiscaler/OptiScaler.git
```

Header snapshots: FidelityFX SDK c6efa6bf7f2027b3ec94f28578bb5965eabb9e55, Vulkan SDK 1.4.341.0, Level Zero v1.19-r1.19.12. See the upstream [FidelityFX SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK), [Vulkan-Headers](https://github.com/KhronosGroup/Vulkan-Headers) and [Level Zero](https://github.com/oneapi-src/level-zero).
