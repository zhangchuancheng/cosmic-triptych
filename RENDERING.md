# 制作与文件结构

想看海报或动画，直接到 [Releases](https://github.com/zhangchuancheng/cosmic-triptych/releases) 选择单个作品。每个离线看图包已包含图块，解压即可打开。下面的说明面向想研究渲染过程的读者。

| 目录 | 内容 |
| --- | --- |
| [gallery](gallery) | 海报预览与局部放大图 |
| [src](src) | 粒子、城市与鲸骨的生成程序，文字绘制、调色及输出脚本 |
| [work](work) | 角色贴图、提示词与播放封面，也是脚本写入中间文件的位置 |

## 《回声》连续波纹

蓝色与金色分别占据波场的两个通道。顶点着色器跟踪粒子的传播距离和角度，片元着色器累积光量。静态图与视频共用 [波的运动](src/echo32.vert) 和 [色彩及反光](src/echo32_grade.frag)，静态图按块绘制，给每块保留一圈额外像素，让光晕跨过接缝。

在仓库根目录运行以下命令。前景与出图脚本使用 Node.js 及 sharp。开发时使用 Node.js 24 和 sharp 0.35.5。

```sh
npm install --no-save --package-lock=false sharp@0.35.5
node src/echo32_plates.cjs --test
node src/echo32_publish.cjs --selftest
```

前两项自检分别检查角色前景和 PNG、图块的输出过程。正式渲染需要支持 OpenGL 3.3 的显卡、NumPy 与 ModernGL。视频输出另需 FFmpeg，当前编码参数针对支持 AV1 编码的 NVIDIA 显卡。

```sh
python -m pip install numpy moderngl
node src/echo32_plates.cjs
python src/echo_fine.py --proof 0,150,300
python src/echo_fine.py --movie
```

动画输出文件为 `work/fine-master.mp4`。原制作环境通过 Blender 的后台 Python 选择独立显卡。若使用此方式，需在 Blender 所用的 Python 环境中也能导入 NumPy 和 ModernGL，例如使用 `blender --background --factory-startup --python src/echo_fine.py -- --movie`。

同一组前景也可生成 32000 × 48000 海报。下面两步会先写入 4.608 GB 的 RGB 数据，再生成 PNG、预览和分层图块。建议预留至少 12 GB 可用空间。

```sh
python src/echo32.py
node src/echo32_publish.cjs --publish
```

部分输出脚本遇到已有同名文件会停止，另一些会直接覆盖已有预览。重做实验时请使用单独的工作副本。发布用的播放页读取仓库根目录的 `echo-waves-4320.mp4` 与 `echo-waves-compatible.mp4`。

## 《文明的指纹》

[cityflow.py](src/cityflow.py) 生成控制城市走向的场。C++ 程序使用它布置建筑和道路。随后分带处理曝光、发光、排字与多级图块。

| 作品 | 主要入口 |
| --- | --- |
| 新城 | [newcity.cpp](src/newcity.cpp) 和 [newprint.py](src/newprint.py) |
| 双面城 | [tide.cpp](src/tide.cpp) 和 [tideprint.py](src/tideprint.py) |
| 不可抵达 | [fall.cpp](src/fall.cpp)、[fall_expose.py](src/fall_expose.py) 和 [fall_publish.py](src/fall_publish.py) |

城市程序使用支持 OpenMP 的 C++17 编译器。部分脚本会调用 `g++`，并按 Windows 可执行文件名运行。排字脚本 [titles.py](src/titles.py) 与 [fall_type.py](src/fall_type.py) 引用本机的 Century Gothic Bold，仓库不分发该字体。换环境时可在对应的 `ImageFont.truetype` 调用处改用可用字体。

## 《时间的尸骸》与初版三联画

[whale.py](src/whale.py) 在 Blender 中生成鲸骨及其上方的城市。可用以下命令生成 4000 像素宽的未排字底图。

```sh
blender --factory-startup -b -P src/whale.py -- 4000 48
```

也可以从发行版下载 `render-inputs.zip`，解压到仓库根目录，确认文件位于 `work/whale.png`、`work/echo4000.png`、`work/city.png` 等路径。安装 NumPy 和 Pillow 并配置好上面的字体后，用 `python src/prints.py 2` 单独排印《时间的尸骸》，或用 `python src/prints.py` 排印整组初版海报。
