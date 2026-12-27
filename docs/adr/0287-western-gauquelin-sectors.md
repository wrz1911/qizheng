# ADR-0287：高奎林 36 扇区（Gauquelin sectors）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `GauquelinSectorSet`、
  `gauquelin_sectors` 与 `gauquelin_sector_of`（位于 `qizheng_core`，
  `include/qizheng/western.hpp`、`src/western.cpp`）；不新增星历、数据
  文件、依赖或页面；不修改 `HouseSystem`、`house_cusps`、`Chart`、
  应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`
- 承接：[ADR-0155](0155-western-house-systems-extension.md) 的 Placidus 比例
  半日弧构造与宫制公开输入校验，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 3 节
  “高奎林扇区/Gauquelin” 缺口
- 决定：新增高奎林 36 扇区领域 API：扇区 1 起于上升点、扇区 10 起于
  中天、扇区 19 起于下降点、扇区 28 起于天底；每象限按 Placidus 比例
  半日弧九等分（与 Placidus 宫头同一构造），沿黄经递减（图表顺时针、
  日周运动）方向编号 1..36；另提供黄经到扇区号的归属查询

## 背景

项目已实现二十一种宫制（ADR-0155、ADR-0157、ADR-0241、ADR-0242、
ADR-0265、ADR-0266、ADR-0267、ADR-0268、ADR-0280、ADR-0281），但没有
高奎林 36 扇区（Gauquelin sectors）。缺口清单第 3 节“Java 端七政/盘面
差异”把“高奎林扇区/Gauquelin”列为“无”。

公开的高奎林扇区定义把圆周分为 36 个扇区（每象限 9 个），编号沿日周
运动方向从上升点出发：扇区 1 起于上升点、扇区 10 起于中天、扇区 19
起于下降点、扇区 28 起于天底；构造上把昼半弧与夜半弧各九等分并投影到
黄道（Placidus 启发，公开文献常引 Gauquelin 1955 与 Meeus《Astronomical
Algorithms》2nd ed. 第 13 章）。本项目的 Placidus 宫头已经以比例半日弧
迭代实现，因此可以在不引入新数据与星历的前提下，把同一构造推广到
每象限九等分，作为独立的领域 API 提供，不改变既有十二宫制。

## 决定

1. 在 `qizheng/western.hpp` 新增（实现位于 `qizheng_core`）：
   - `GauquelinSectorSet { std::array<double, 36> cusp_longitudes_deg; }`，
     按扇区 1..36 的起点顺序排列，每项为 [0, 360) 的黄经；
   - `gauquelin_sectors(local_apparent_sidereal_time_deg,
     true_obliquity_deg, latitude_deg)`；
   - `gauquelin_sector_of(const GauquelinSectorSet&, double longitude_deg)`。
2. 构造（设 `q1(k) = placidus_cusp(ramc, ε, φ, k/9, 0°)`、
   `q2(k) = placidus_cusp(ramc, ε, φ, 1 − k/9, 20°·k)`，k = 0..9）：
   - 扇区起点（1-based）：
     - 1 = 上升点（`angles` 的 Asc）；
     - 2..9 = `q1(8)`、`q1(7)`、…、`q1(1)`；
     - 10 = 中天（`angles` 的 MC）；
     - 11..19 = `q2(8..0) + 180°`（11 为 `q2(8)`，19 为 `q2(0)+180°`，
       即下降点）；
     - 20..28 = `q1(8..0) + 180°`（20 为 `q1(8)+180°`，28 为
       `q1(0)+180°`，即天底）；
     - 29..36 = `q2(8..1)`；
   - 与 Placidus 十二宫头的对应（扇区起点 = Placidus 宫头）：4 = 12 宫、
     7 = 11 宫、13 = 9 宫、16 = 8 宫、22 = 6 宫、25 = 5 宫、31 = 3 宫、
     34 = 2 宫（这些由同一 `placidus_cusp` 构造直接得到）。
   - 扇区 s 覆盖从 `cusp[s-1]` 沿黄经递减方向到 `cusp[s % 36]` 的弧，
     起点属于该扇区、终点属于下一扇区；构造完成后校验相邻边界沿该方向
     的宽度均为正且 36 份之和为 360°（1e-6° 容差），否则返回错误。
3. 归属：`gauquelin_sector_of` 先校验 36 个边界有限，再找满足
   `normalize(cusp[s] − λ) < normalize(cusp[s] − cusp[(s+1)%36])` 的
   扇区 s，返回 1..36；黄经非有限、边界非有限或未覆盖时返回错误。
   扇区号以高奎林编号（1..36）给出，不返回连续扇区坐标。
4. 输入校验沿用 `house_cusps`：LAST 有限、真黄赤交角在 `(0,90)`、纬度在
   `(-90,90)`；高于 Placidus 可定义纬圈（`placidus_cusp` 返回错误）时
   本函数同样返回错误（如 89°N），不静默退化为等分口径。
5. 边界：只做 36 扇区边界与归属；不修改 `HouseSystem` 与十二宫头、
   `Chart`、相位、盘种、应用界面或 LAP；不含高奎林扇区统计、分类
  （如扇区 1–3 与 10–12 的“高奎林区”）、峰度百分位、解释文本或页面。
6. 测试（`tests/western_test.cpp`）：
   - 对 LAST {0, 100, 210} × 真黄赤交角 {23.4, 10} × 纬度 {0, 40, −30}
     共 18 组，核对扇区起点的 4 个轴点等于 `angles` 的上升/中天/
     下降/天底，8 个扇区起点与对应 Placidus 宫头一致（1e-9°）；
   - 每组核对 36 个宽度为正且和为 360°（1e-6°），并对每个起点核对
     `sector_of`：起点与起点顺时针稍后（−1e-6°）属于该扇区、中点属于
     该扇区、起点逆时针稍前（+1e-6°）属于前一扇区（扇区 1 的前一扇区
     为 36）；
   - 错误路径覆盖 LAST NaN、交角 0°、纬度 90°、89°N（Placidus 不可定义）、
     黄经 NaN 与全零边界。
7. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档相对
   链接扫描无缺失，`git diff --check` 通过。

## 后果

- 缺口清单第 3 节“高奎林扇区/Gauquelin”在领域层补齐为 36 扇区边界与
  归属查询；仍不修改既有二十一种宫制、应用界面或 LAP。
- 采用 Placidus 比例半日弧九分口径（扇区 10 起于中天等轴点关系成立）；
  与“极区退化为等分 10°”的简化口径不同，后者未实现。后续若需另一种
  高奎林口径，应另立入口而非修改本入口。
- 高奎林扇区统计（扇区 1–3/10–12 区、百分位等）与界面环层留待后续
  里程碑。

## 来源与边界

公开的高奎林扇区定义（36 扇区、编号 1 = 上升、10 = 中天、19 = 下降、
28 = 天底、沿日周方向每象限九分、Placidus 启发的半弧九分构造）参考
公开说明：
[astro-calc-core 的 GauquelinSectors 文档](https://docs.rs/astro-calc-core/0.2.3/astro_calc_core/houses/struct.GauquelinSectors.html)
与
[libephemeris 初学者手册·占星宫位](https://github.com/g-battaglia/libephemeris/blob/main/beginners-manual/en/07-astrological-houses.md)。
本实现只依据上述公开口径与既有 `placidus_cusp` 自行推导，不复制第三方
代码、数据表或字符串。
