# ADR-0265：西洋宫制 Sripati

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`HouseSystem` 末尾追加 `Sripati`；
  `house_cusps` 以 Porphyry 宫头为基准，按相邻 Porphyry 宫头的中点求
  Sripati 宫头；应用 `house_system_name` 追加 "Sripati" 名称映射；
  不修改 `Chart`、既有宫制结果、应用选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`app/src/western_view_model.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0155](0155-western-house-systems-extension.md)、
  [ADR-0157](0157-western-house-systems-completion.md)、
  [ADR-0241](0241-western-vehlow-meridian-house-systems.md)、
  [ADR-0242](0242-western-pullen-sinusoidal-house-systems.md) 的宫制序列，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“仍更多少见宫制”
  缺口
- 决定：新增传统印度 bhāva-cakra 系的 Sripati 宫制，按公开公式
  `S_i = (P_{i-1} + P_i) / 2`（P 为 Porphyry 宫头，沿黄道顺行弧取中点）
  计算；象限顺序退化时显式报错，不静默回退

## 背景

当前 `HouseSystem` 已有 15 种宫制，涵盖 Placidus、整宫制、Porphyry、
Equal、Alcabitius、Campanus、Regiomontanus、Koch、Equal(MC)、Morinus、
Topocentric、Vehlow、Meridian、Pullen SD 与 Pullen SR。缺口清单记录
“仍有更多少见宫制”。公开资料把 Sripati 描述为传统印度（Jyotish）
bhāva-cakra 宫制：先按 Porphyry 求宫头，再取相邻 Porphyry 宫头的中点
作为 Sripati 宫头：

`H'[i] = (H[i−1] + H[i]) / 2`（沿黄道顺行弧，模 360°；`H[0]` 取
`H[12]`）。

该公式只依赖四个角点与象限三等分，不需要额外迭代或星历；它也能在
极区工作，因为 Porphyry 本身不使用半日弧。本仓库按公开公式实现，并
沿用自身 `HouseCusps` 的“宫头为宫的起点边界”语义。

## 决定

1. 在 `HouseSystem` 末尾追加 `Sripati`（保持既有枚举值不变）。
2. 复用 Porphyry 宫头计算：
   - 以 `angles` 求上升 `A`、中天 `M`，令 `I = M + 180°`、
     `D = A + 180°`；
   - 四个黄道象限 `A→I`、`I→D`、`D→M`、`M→A` 各三等分，得到
     `P_1..P_12`（与既有 `HouseSystem::Porphyry` 逐位一致）；
   - 令 `P_0 = P_12`；Sripati 宫头
     `S_i = normalize(P_{i-1} + normalize(P_i − P_{i-1}) / 2)`，
     即沿顺行黄道弧取相邻 Porphyry 宫头的中点；
   - 结果写入 `HouseCusps::cusp_longitudes_deg[0..11]`，与其他宫制相同，
     按第一宫到第十二宫的顺序排列。
3. 由于 `S_i` 位于 `P_{i-1}` 与 `P_i` 之间，上升点 `A = P_1` 与中天
   `M = P_10` 分别在 Sripati 第 1 宫与第 10 宫内部；宫头 1 与宫头 10
   **不**等于 `A`/`M`。这是本宫制的公开公式结果，不按“宫头 1 必为上升”
   的旧假设修正。
4. 与 Pullen 宫制一致，先验证四角点顺序：令
   `Q1 = normalize(I − A)`、`Q2 = normalize(D − I)`；当
   `|Q1 + Q2 − 180°| > 1e-9°` 时返回错误
   `Sripati house cusps require ordered ecliptic quadrants`，不静默回退或
   输出重叠宫头。正常的低中纬与高纬（本仓库测试覆盖 89°N）不受影响。
5. Porphyry 宫头抽取为内部共用辅助；既有 `HouseSystem::Porphyry` 的结果
   逐位不变。其他 15 种宫制、`angles`、`house_of_longitude` 与
   `Chart` 不变。
6. 应用只在 `house_system_name` 增加 "Sripati" 名称映射；输入面板与 LAP
   选择器仍只提供 Placidus/整宫制，不新增页面或视觉效果。不包含
   `Chart` 选择、盘面显示、LAP 选项或其他未见宫制（如 Horizontal、
   Krusinski、Savard、Sunshine 等）。

## 验证

- 桩盘参考：
  - 在 `tests/western_test.cpp` 的 `kAdditionalHouseReference` 增加
    `Sripati` 表项（六个参考地点），期望宫头由 Porphyry 参考宫头按
    `S_i = mid(P_{i-1}, P_i)` 独立算出，阈值 `1e-4°`；
  - 性质测试：六个参考地点与 `0°/65°N/89°N` 条件下逐宫头核对相邻
    Porphyry 宫头中点、十二宫宽之和为 360°、上升落入第 1 宫、中天落入
    第 10 宫；
  - 退化情形：`last=240°`、纬度 70° 时四角点顺序不满足
    `Q1+Q2=180°`，返回错误；同一输入下既有 Pullen 测试也要求错误；
  - 既有 Porphyry 与其他宫制的参考值测试全部保持通过。
- 三套构建零警告、CTest（18/18、19/19、19/19）与 LAP 冒烟通过；
  Markdown 链接与 `git diff --check` 通过；应用界面与截图未改动。

## 后果

- 宫制由 15 种增加到 16 种；Sripati 可在领域层使用，应用选择器仍只
  提供 Placidus/整宫制，更多少见宫制（Horizontal、Krusinski、Savard、
  Sunshine 等）尚未实现；
- 既有 `HouseSystem` 枚举值、Porphyry 结果、`Chart` 与所有默认调用不变；
  新增应用名称映射不改变界面布局。

## 来源与边界

Sripati 宫制的相邻 Porphyry 宫头中点公式参考
[libephemeris houses.py](https://github.com/g-battaglia/libephemeris/blob/31a1b6d004d5f2c4d62795296e878a12d640f4b0/libephemeris/houses.py)
的公开算法说明（传统印度 bhāva-cakra，关联 Śrīpati；现代描述见
Holden, *The Elements of House Division*, 1977）；该文件为 AGPL-3.0，
本仓库只依据公开公式自行实现，不复制其代码、数据表、字符串或资源；
本仓库既有 Porphyry 与宫制参考表沿用自身 ADR-0155/0157 的独立来源。
