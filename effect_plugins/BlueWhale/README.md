# Blue Whale

**v0.1.0-r2** · 新实例的过采样默认 **Off**。需要减少混叠时，可手动选择 4× 或 8×。加载已有工程会恢复原有设置，切换档位不改变插件延迟。

Melancholy Dolphin · Windows x64 · VST3 / Standalone · 0.1.0

Blue Whale 是一款受 BOSS BD-2 启发的吉他过载。建议接在吉他 DI 与音箱、箱体模拟之间。插件本身不含箱体。第一次试音可以把重拨峰值调到约 −12 dBFS，用默认设置交替轻拨和重扫，再试着收小琴上的音量。

## 打开与演奏

- VST3 版请把完整的 `Blue Whale.vst3` 文件夹复制到宿主扫描目录，例如 `C:\Program Files\Common Files\VST3`，保留 Contents 子目录。在 FL Studio 重新扫描插件，加载到混音器效果插槽。
- 独立版直接运行 `Blue Whale.exe`。先调低监听音量，选择声卡的乐器输入和输出，确认路由后再解除输入静音。
- 点击蓝鲸所在的宽踏板切换旁通。CHECK 灯亮表示效果开启，灯灭时蓝鲸闭眼。GAIN 控制表情，输入峰值驱动水柱。
- 拖动旋钮调整，悬停查看百分比，双击恢复默认值。窗口支持等比缩放。DIVE 展开右侧面板，CLOSE 收起后各项效果继续工作。RESET FX 只重置扩展参数。

| 控制 | 默认 | 用法 |
| --- | --- | --- |
| LEVEL | 50% | 调节总输出，零位静音。推箱头时逐渐提高，注意后级余量。 |
| TONE | 42% | 顺时针增加高频。 |
| GAIN | 30% | 同时改变两级放大器的负反馈。零位仍有基础增益。 |
| Mode | CLASSIC | DEEP 加强低频，SMOOTH 柔化高频颗粒。 |
| Oversampling | OFF | OFF 以宿主采样率运算，4x 和 8x 减少非线性混叠。 |

## DIVE 水下面板

扩展默认关闭。每次先单独试一种效果，熟悉听感后再组合。

- **TIDE** 在中点保留基础动态。往右推，轻拨更干净、重拨失真更多。往左推，起音保留清晰度，延音逐渐增加过载。以左右声道较高的输入包络联动调节增益。
- **BREATH** 由拨弦起音触发。INHALE 从低增益渐强，EXHALE 从高增益渐弱，WAVE 周期循环。TIME 为渐变时长或单个周期，范围 20–4000 ms。DEPTH 决定变化幅度。开启后在鲸头上方喷水区域上下拖动也可调整 TIME，短按仍然切换旁通。密集连奏可能共用一次包络。
- **BUBBLE** 选择送入过载的频段。OFF 全频，LOW / MID / HIGH 单频段，LOW+MID / MID+HIGH 相邻两段，EDGES 同时处理低频和高频。拖动两颗气泡分别调整低分频点 40–1000 Hz 和高分频点 1100–14000 Hz。分频使用一阶互补滤波，有自然过渡带。未选中的频率保留原信号，与过载信号对齐后一起经过 LEVEL。
- **ABYSS** 把第二级输出经过带限、饱和及约 6.7 ms 延迟送回第一级。建议从 20% 起步。高设置会出现明显共振，停奏后反馈自动衰减。反馈回路有限幅，ABYSS 从 0 到 10% 逐渐引入额外的输出峰值保护。关闭反馈时保留完整的 LEVEL 推动范围。

| 起点 | GAIN | TONE | 模式 | DIVE |
| --- | --- | --- | --- | --- |
| 轻拨清音、重扫破音 | 30% | 42% | CLASSIC | TIDE +45% |
| 延音渐强 | 38% | 35% | SMOOTH | INHALE，800 ms，DEPTH 75% |
| 保留贝斯低音 | 50% | 40% | DEEP | MID+HIGH，低分频点 180 Hz |
| 共振长音 | 45% | 34% | SMOOTH | ABYSS 55%，WAVE，1600 ms，DEPTH 30% |

## 实现与限制

参考 [Aion FX Sapphire 电路资料](https://aionfx.com/app/files/docs/sapphire_documentation.pdf) 和 [双级过载电路说明](https://bench.swellamps.com/overdrive-discrete-1995/)。采用双联增益和 RC 反馈网络，分立放大器以有限开环增益和非对称饱和近似，级间二极管用指数方程查表。固定音色网络、TONE 及约 128 Hz 的低频补偿采用简化滤波模型。尚未进行原踏板实机对录标定。DEEP 和 SMOOTH 为原创调音。

单声道和立体声均支持。三种采样档及旁通对齐到 65 个采样点，48 kHz 下约 1.35 ms。OFF 关闭过采样，保留延迟补偿以便切换。切档时预热新路径并交叉淡化。14 个宿主参数见同目录 `parameters.json`，Tide 的归一化中点 0.5 对应自然动态。

## 构建与验证

在工作区根目录的同一 PowerShell 会话执行。

```powershell
./Enter-DevShell.ps1
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DBLUE_WHALE_TESTS=ON
cmake --build build --config Release --target BlueWhale_VST3 BlueWhale_Standalone BlueWhaleChecks BlueWhaleHost --parallel 1 -- /nr:false
& './build/effect_plugins/BlueWhale/Release/BlueWhaleChecks.exe' 'effect_plugins/BlueWhale'
& './build/effect_plugins/BlueWhale/BlueWhaleHost_artefacts/Release/BlueWhaleHost.exe' 'build/effect_plugins/BlueWhale/BlueWhale_artefacts/Release/VST3/Blue Whale.vst3'
```

检查程序对照参数清单、控件交互和 DSP 响应，生成文件位于 `build/effect_plugins/BlueWhale/Release/checks/`。测试宿主扫描实际 VST3 并检查参数召回、单声道及立体声处理、采样率切换和自动化。尚未在 FL Studio 内实测。

`BlueWhale.wav` 为 24 秒合成拨弦对比，按段调整音量，未经过箱头和箱体。每三秒切换一次。

| 秒 | 内容 |
| --- | --- |
| 0–3 | 干声 |
| 3–6 | CLASSIC，GAIN 12% |
| 6–9 | CLASSIC，GAIN 45% |
| 9–12 | CLASSIC，GAIN 94% |
| 12–15 | GAIN 40%，TIDE −100% |
| 15–18 | GAIN 30%，INHALE，600 ms，DEPTH 90% |
| 18–21 | GAIN 55%，BUBBLE MID+HIGH |
| 21–24 | GAIN 45%，ABYSS 80% |
