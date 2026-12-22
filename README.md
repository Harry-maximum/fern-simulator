# 澳银观察室 · Fern Simulator

> **M0.2 外观试验，已停止** · [交接记录](docs/handoff/README.md) · [试作 GLB](gallery/Iron-Throne-experiment.glb) · [试作渲染](docs/handoff/views/register.png) · [M0.1 主分支](https://github.com/Harry-maximum/fern-simulator)
>
> 当前分支的命令行程序和报告使用 M0.2，样株默认为第 115 天。查看器默认值、下方录像、初版 GLB 和早期验收报告保留 M0.1 状态。两版存档不兼容。视觉验收未通过。

用同一株鹿角蕨做两个平行实验。将时间拨到第 28 天，打开「并排对照」，选择「盾叶」，把灯面 PPFD 从 300 改到 75。左侧保留基准株，右侧会重放这片新盾叶的受光、资源分配和展开过程。切换亲本与同胞，能看到冠指长度、角叶宽度、分叉夹角和银白程度的变化。

**第一批工程样本**以文献中的 *Platycerium veitchii* 和市售“铁王座”图鉴为参照。包含可旋转的桌面三维样株、两片生长中的叶、可重放资源账与虚拟同种家系。日龄从实验起点算起。母株身份、外形绝对尺度、遗传率与真实长速仍待实测。

[观看 23 秒实验录像](gallery/study.mp4) · [三维模型 GLB](gallery/Iron-Throne.glb) · [验收结果](ACCEPTANCE.md) · [生物学证据与公式](SCIENCE.md)

<img src="gallery/portrait.png" alt="银白色盾叶向左上展开，三片角叶从右侧伸出，植株固定在木板与水苔上" width="560">

[单看盾叶](gallery/shield.png) · [角叶叉口](gallery/fork.png) · [成熟角叶背面](gallery/reverse.png)

## 运行

基本依赖为 C++17 编译器、Make 和 Python 3.9+。核心与普通测试只用标准库。本次验证环境为 Apple Silicon、Apple Clang 21、Godot 4.5.1 和 Blender 4.5.9 LTS。其他桌面系统未实测。

```sh
make test
make sample
make glb
```

使用 Godot 4.5.1 桌面程序启动。也可先运行 `make`，再用编辑器打开 `client/project.godot`。查看器直接执行本机构建的 `build/fern`。

```sh
export GODOT="/Applications/Godot.app/Contents/MacOS/Godot"
make check-viewer
make view
```

- 左键拖动旋转，右键平移，滚轮放大。按 R 复位，空格播放或暂停。切换「孢子区」后自动转到成熟角叶背面。「逆光」只操作摄影棚。
- 养护按钮改变整个实验窗口的设定，然后从相同初值重算。左侧基准永远使用 A、300 PPFD、每 3 天给水、初始 120 mg N 当量。两株共享所选日龄和个体微差种子。比较遗传时可把右侧环境调回基准。
- “换个体微差”改变叶片扰动与发育速度。更换同胞才会改变配子来源。各数值供程序实验，**请勿据此给真株配肥或断水**。
- 本机制作 Mac 应用可运行 `tools/package-macos.sh`。脚本复制本地 Godot.app、项目及当前架构的核心到 `build/澳银观察室.app`。外壳没有经过发行签名或公证。

![三维实验查看器](gallery/viewer.png)

## 命令行与续跑

```sh
./build/fern --plant 0 --seed 42 --days 28 --ppfd 75 --dry 14 --feed 120 --out build/d28
./build/fern --plant 0 --seed 42 --days 365 --ppfd 75 --dry 14 --feed 120 \
    --resume build/d28/state.frn1 --out build/d365
./build/fern --plant 3 --breeding 20261222 --weather 0.08 --days 76 --detail 3 --out build/f1
python3 art/export.py build/f1 build/f1.glb
```

| 参数 | 默认 | 含义 |
|---|---:|---|
| `--plant` | 0 | 0 高冠 A，1 宽叶 B，2 起为独立的 A × B 同胞 |
| `--breeding` / `--seed` | 20261222 / 42 | 育种批次种子、个体微差与天气的公共起点，内部随机流分域 |
| `--days` / `--detail` | 115 / 2 | 目标日 0–3650，几何档 1–5。`make sample` 指定档 3 |
| `--ppfd` / `--hours` / `--angle` | 300 / 12 / 0 | 灯面光量子通量密度、每日光期、灯相对板的水平夹角（度） |
| `--diffuse` / `--weather` / `--rh` | 0.16 / 0 / 0.65 | 漫射比例、按日光照扰动幅度、相对湿度，均为比例 |
| `--water` / `--interval` / `--dry` | 65 / 3 / 0 | 单次毫升、给水间隔天数、首次给水前的天数 |
| `--feed` | 120 | 一次投放的缓释氮当量 mg。零新增时仍有起始储备 |
| `--out` / `--no-mesh` | build/sample / 关 | 独立输出目录、跳过渲染数据 |
| `--resume` | 空 | 从日末快照继续，保留原实验参数，只输出续跑时段。目标日为绝对日 |

每次运行写出 `sample.json`、`hourly.csv`、`growth.csv` 和 `state.frn1`，默认还写七个 `.frn` 几何包。每次实验用独立目录，避免覆盖既有输出。快速复现见[基准时间线](reports/reference.csv)。近距离材质、木纹、星状毛、摄影棚和可编辑 Blender 源场景通过下面的命令重建。

```sh
export BLENDER="/Applications/Blender.app/Contents/MacOS/Blender"
make render
make check-contact
"$BLENDER" -b --factory-startup -t 8 --python-exit-code 1 --python art/studio.py -- \
    build/sample build/studio --views=portrait,front,side,shield,fork,reverse,crown
```

## 模块边界

| 文件 | 负责的计算 |
|---|---|
| [genetics.hpp](core/genetics.hpp) | 两份片段、孢子和配子体、亲本来源、测试突变、表型潜力、稳定随机流 |
| [surface.hpp](core/surface.hpp) · [shield.hpp](core/shield.hpp) · [crown.hpp](core/crown.hpp) · [mount.hpp](core/mount.hpp) | 共顶点叉口、贴合曲面与自由冠指、角叶扭转、背面孢子区、挂板及介质 |
| [capture.hpp](core/capture.hpp) · [growth.hpp](core/growth.hpp) | 固定受光几何、小时通量、日末资源限制与发育提交 |
| [checkpoint.hpp](core/checkpoint.hpp) · [main.cpp](core/main.cpp) | 日末原子快照、输入校验、逐小时账和几何输出 |
| [viewer.gd](client/viewer.gd) · [leaf.gdshader](client/leaf.gdshader) | Godot 交互、实时近似材质、配对观察和录像 |
| [studio.py](art/studio.py) · [export.py](art/export.py) | 同一网格的 Blender 摄影棚、显式微结构、通用 GLB 导出 |

**FRN1** 采用米制、右手系，+X 向右、+Y 向上、+Z 离板。每个包以小端 `FRN1 / uint32 顶点数 / uint32 三角形数` 开始，顶点依次为 9 个 float32（XYZ、线性 RGB、背面孢子掩模、UV），随后是逆时针三角形的 uint32 索引。Godot 反转绕序，Blender 只旋转一次坐标系。GLB 使用顶点色和分面正反材质，显式绒毛及节点材质保留在 Blender 中。

本仓库中的画面和几何均由代码生成。文献和园艺照片仅作观察参考，不随仓库分发。
