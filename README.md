# Blue Whale

Melancholy Dolphin · v0.1.0-r2 · Windows x64 · VST3 / Standalone

Blue Whale 是一款受 BOSS BD-2 启发的吉他过载单块。轻拨和重扫可以在清音与破音之间切换。打开 DIVE，还能让失真随延音逐渐增强，或只让选定的频段进入过载。

**[下载 Windows x64 发行包](https://github.com/SadBigDolphin/BlueWhale/releases/download/v0.1.0-r2/BlueWhale-0.1.0-r2-Windows-x64.zip)** · [24 秒合成拨弦试听](docs/BlueWhale.wav) · [使用说明](effect_plugins/BlueWhale/README.md) · [参数清单](effect_plugins/BlueWhale/parameters.json)

![Blue Whale 过载单块与 DIVE 扩展面板](docs/Dive.png)

## 开始演奏

解压后将完整的 `Blue Whale.vst3` 文件夹放入宿主扫描目录，重新扫描插件。也可以直接运行 `Blue Whale.exe`。建议接在吉他 DI 和音箱模拟之间。

从 CLASSIC、GAIN 30%、TONE 42%、LEVEL 50% 开始。点击蓝鲸所在的宽踏板切换旁通。蓝鲸会随拨弦力度喷水，旁通时闭眼。另有低频更丰满的 DEEP 和高频更柔和的 SMOOTH。过采样可选 OFF、4x、8x，新实例默认 Off，已有工程保留原设置。

## DIVE 扩展面板

| 功能 | 玩法 |
| --- | --- |
| TIDE | 向右增强力度差异，向左让延音比起音更容易破音。 |
| BREATH | 让过载渐强、渐弱或周期起伏。开启后上下拖动水柱可调节时间。 |
| BUBBLE | 拖动气泡设置两个分频点，选择送入过载的频段，保留其他频段的干声。 |
| ABYSS | 通过带滤波的短延迟反馈增加共振，建议从 20% 起步。 |

扩展功能默认关闭。点击 RESET FX 可以恢复扩展设置，保留主面板的音色和音量。

## 从源码构建

安装 Visual Studio 2026 的 C++ 桌面开发工具和 CMake。此版本使用 [JUCE](https://github.com/juce-framework/JUCE) 9.0.7。将 JUCE 源码放在仓库根目录的 `JUCE/` 下，也可以在配置时用 `-DJUCE_SOURCE_DIR="D:/path/to/JUCE"` 指定现有的 JUCE 目录。

在仓库根目录的同一 PowerShell 会话中运行以下命令。

```powershell
./Enter-DevShell.ps1
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DBLUE_WHALE_TESTS=ON
cmake --build build --config Release --target BlueWhale_VST3 BlueWhale_Standalone BlueWhaleChecks BlueWhaleHost --parallel 1 -- /nr:false
```

编译产物位于 `build/effect_plugins/BlueWhale/BlueWhale_artefacts/Release/`。[测试命令与模型说明](effect_plugins/BlueWhale/README.md#构建与验证)中列出了验证步骤。电路模型尚未经过原踏板实机对录标定，尚未在 FL Studio 中实测。
