# 鹿角蕨模拟器交接记录

2026-12-22 停止开发。铁王座样株没有通过视觉验收。公开仓库保留可复现实验和来源索引，未收录外部模型、实株照片或商业计划。

| 版本 | 内容 | 使用范围 |
| --- | --- | --- |
| [M0.1 基线](https://github.com/Harry-maximum/fern-simulator/tree/f9bd52e9491a5f6f11c365632153c4124df1d532) | 主分支的 C++ 模拟、Godot 查看器、Blender 生成脚本、录像与样例 | 可回放参数对照，模型和环境响应均未实测校准 |
| [M0.2 试作](https://github.com/Harry-maximum/fern-simulator/tree/codex/iron-throne-sculpt-v2) | 盾叶曲面、冠尖分叉、角叶扭转、挂板与材质试验，[GLB 样株](https://github.com/Harry-maximum/fern-simulator/blob/codex/iron-throne-sculpt-v2/gallery/Iron-Throne-experiment.glb) 和 [试验报告](https://github.com/Harry-maximum/fern-simulator/tree/codex/iron-throne-sculpt-v2/reports) | 归档用。查看器、录像和原有展示模型仍为初版。两个版本的存档不能混用 |

## 外观复盘

在本地浏览器打开 [compare.html](views/compare.html) 可查看实株、初版和试作的同机位对照。保留同目录的两张 PNG。照片在线加载自 [LDS² 铁王座图鉴](https://ldsfern.com/species/veitchii-iron-throne)，如外链失效，可直接打开图鉴。初版和试作分别取模拟第 76 天和第 115 天，按芽点对齐。没有实物标尺，只有单张正面参照，纵深由人工估计。两图用于比轮廓，不能用于推断生长速度。

| 初版 | 试作一 | 试作二 | 试作三 |
| --- | --- | --- | --- |
| ![初版](views/m0.png) | ![试作一](views/pass-1.png) | ![试作二](views/pass-2.png) | ![试作三](views/register.png) |

[全株](views/portrait.png) · [侧面](views/side.png) · [盾基](views/base.png) · [冠尖](views/teeth.png) · [局部](views/macro.png)

- 实株宽盾先收成几束叶肉，再分出长短不一的细叉。试作叉口偏规整，末端的宽钝小齿和侧向裂片仍有差距。
- 试作盾基的卷边、贴板关系与芽点附近的层次不足。单角度照片无法确认背面遮挡。
- 现存试作图为 Blender 草稿渲染，关闭了独立毛束。银白被毛的近观质感没有验收。GLB 保留顶点色和网格，不能复现完整的 Blender 着色节点。

## 外部素材筛选

已停止沿用手工拟合的样株。下列判断只来自公开预览。Tripo 的单品详情连接超时，3D 溜溜网下载需要登录。未取得下列源文件，未确认部件是否独立，未获单品商用授权，未接入生长系统。

| 素材 | 预览结论 | 获取源文件后需先确认 |
| --- | --- | --- |
| [Tripo 17b797e8](https://studio.tripo3d.ai/3d-model/staghorn-fern-mounted-on-rock-with-antler-like-fronds-and-grey-green-l-17b797e8-77a7-417a-a7c9-5d0033db5b89) | 白色盾基、上举的多级冠叉和独立侧叶最接近参照 | 右侧手部是否与角叶相连，去掉遮挡后叶片是否完整 |
| [Tripo 898ec1f3](https://studio.tripo3d.ai/zh/3d-model/staghorn-fern-mounted-on-wood-with-soil-and-small-succulents-featurin-898ec1f3-d630-4dc4-b616-d8601387e6f0) | 上部多级分叉可作对照，前排叶片遮挡盾冠 | 分叉是否保留扁平叶肉，叉口是否粘连 |
| [Tripo 2c8d7b98](https://studio.tripo3d.ai/zh/3d-model/staghorn-fern-mounted-on-a-board-with-silver-green-fronds-2c8d7b98-a7bf-4a71-aee9-9a1d38470e73) | 放射叶脉与银绿色可作材质参考 | 区分烘焙明暗和真实的绒毛细节 |
| [3D 溜溜网 AJI1978484](https://www.3d66.com/relations/am7xa4.html) | 上板宽盾、下垂角叶，页面标注 4.9 万余面、带贴图、FBX / OBJ / MAX | 可作为另一株型的参照，需核对贴图与分叶结构 |

[Tripo 图库](https://studio.tripo3d.ai/zh/3d-model-gallery/staghorn-fern) 的公开展示不能单独证明游戏商用权。按 [Tripo 用户条款第 5.2 节](https://www.tripo3d.ai/terms) 核对生成类别、第三方权利和使用范围。溜溜网按[单品授权方案及用途](https://service.3d66.com/rule/48.html)核对。先前检查的 [Mint 上板款](https://mint.gg/free-3d-models/staghorn-fern-mounted) 只有一个连通壳体，叶片与木板连在一起，且冠形不合适，已淘汰。

若恢复项目，先用授权清晰的现成模型在 Blender 中检查正面、侧面、背面和叉口线框。确认盾叶与角叶能分开编辑，芽点可定位，才适合绑定逐叶生长。灯光、给水和施肥的对照实验可独立复用。

## 复现实验

在独立检出目录中运行以下命令。需要 C++17、Make、Python 3 和 Blender 4.5。也可将 `BLENDER` 环境变量指向可执行文件。

```sh
git clone --branch codex/iron-throne-sculpt-v2 https://github.com/Harry-maximum/fern-simulator.git fern-experiment
cd fern-experiment
make test
make check-contact
make glb
"${BLENDER:-blender}" -b --factory-startup --python-exit-code 1 --python art/studio.py -- build/sample build/review --draft --views=register,portrait,side,base,teeth,macro
```

M0.2 改变了受光和蒸腾面积，原有 14 天断水组的失水幅度随之改变。保留该组，并增加 21 天组来复核严重缺水阈值。工程检查覆盖 12 组输入、48 个采样点、24 组配对，以及 365 天重放。叶面相交检查覆盖 128 个样例、640 个叶面，排除了共享顶点的相邻面，不覆盖木板、水苔、毛束或所有随机种子。上述检查不能证明真实植株外观、养护规律或杂交结果。

## 前期技术资料

下列文件保存立项阶段的假设和任务拆分，部分物种选择和接口早于 M0.1。运行方式以各分支的代码为准。

| 专题 | 研究 | 规格与验收 |
| --- | --- | --- |
| 模型 | [形态参照](research/01-形态参照与建模验收.md) | [参考株采集](specs/03-参考株采集与验收单.md) |
| 环境 | [光水肥](research/02-光水肥实证与响应.md) | [环境对照](specs/04-环境对照验收单.md) |
| 育种 | [遗传与变异](research/03-杂交遗传与变异.md) | [谱系验收](specs/05-遗传与谱系验收单.md) |
| 工程 | [三维几何与引擎](research/04-三维几何与引擎决策.md) | [接口契约](specs/01-状态与接口契约.md) · [任务分工](specs/02-Agent任务与依赖.md) |
