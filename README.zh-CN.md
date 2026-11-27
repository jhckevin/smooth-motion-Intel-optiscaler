# 适用于 OptiScaler 的 Intel XMX 版 Smooth Motion

<img src="art/logo.svg" width="320" alt="Smooth Motion Intel">

[English](README.md) · [下载 Windows x86_64 版](https://github.com/jhckevin/smooth-motion-Intel-optiscaler/releases/latest)

这是独立的 OptiScaler 帧生成插件。插件从游戏的 D3D12 交换链取得相邻两张 RGB 帧，通过同一块 Intel GPU 上的 Vulkan/XMX 后端推理，将中间帧交给 FidelityFX 展示。当前发布模式是 SDR 下的 2 倍插帧。[桌面捕获版另行维护](https://github.com/jhckevin/smooth-motion-intel)。

## 安装与启用

1. 在 Releases 下载 Windows x86_64 压缩包，解压到空目录。包内附 OptiScaler 宿主 `dxgi.dll`、AMD 加载器和展示组件、XMX 插件及推理程序。
2. 准备你有权使用的 [R996 Windows x86_64 Full 原始 ZIP](https://github.com/jhckevin/smooth-motion-intel/releases/tag/v0.1.0-preview.3)。在解压目录打开 PowerShell，运行下面的命令，并把示例路径改成你的下载位置。
   ```powershell
   .\Import-Model.ps1 -ModelArchive 'D:\Downloads\SmoothMotion-Intel-R996-Windows-x86_64-Full.zip'
   ```
   导入器核对整包哈希，并逐项校验 237 个运行文件。全部通过才启用该模型目录。再次执行可以校验已有安装。
3. 退出游戏，备份已有的加载器和 INI，然后把准备好的文件放到受支持的 D3D12 游戏的 **64 位游戏主程序旁**。`dxgi.dll` 需要独立的加载位置。在最终位置运行 `.\Configure.ps1` 生成含绝对路径的配置。已有 INI 时用 `.\Configure.ps1 -DryRun` 查看需要合并的条目；脚本会保护已有配置。
4. 在游戏中启用受支持的帧生成输入。配置选择 `FGInput=fsrfg`、`FGOutput=fsrfg`、`Provider=SmoothMotion-XMX`。OptiScaler 输出项显示 FSR FG 是因为插件使用这个接口。进入游戏后可在 `OptiScaler/custom/SmoothMotion-XMX/ffx_fg/runtime/runs` 查看日志。`generated-recorded` 持续增加表示插件已生成并提交帧，实际上屏帧率需单独测量。

回退时先退出游戏，移除本次加入的文件，再还原原来的加载器和 INI。移动安装目录后，需要更新 INI 里的绝对路径。

## 已知范围

推荐 Intel Arc B390。其他 Intel 显卡要具备所需的 Vulkan 矩阵计算和跨接口资源共享能力，尚未逐卡验证。目前面向 SDR RGB8、D3D12 FFX 输入、2 倍展示。4 倍仅有离屏相位验证。网络使用 1920×1080 计算图清单，输入和输出纹理可使用原窗口尺寸。

在之前的开发宿主上，B390 的 30 FPS 模拟源经 300 秒测试，1080p、1440p 和 2880×1800 的不同刷新编号计数分别为 57.87、58.14 和 58.00 FPS。游戏表现与本发布宿主的验证范围见[验证记录](VALIDATION.md)。

## 构建与许可

在具备 Windows SDK、C++/WinRT 头文件的 Visual Studio 2022 x64 开发命令提示符下运行 `build.cmd`。生成的插件 DLL 位于源码根目录，推理程序位于 `worker-src/SmoothMotion-XMX-Worker.exe`。原创代码沿用 Apache-2.0。OptiScaler 宿主按 GPLv3 分发，模型及第三方组件保留各自权利。[组件与源码](THIRD-PARTY.md) · [原创代码协议](LICENSE) · [模型声明](MODEL-NOTICE.md)。
