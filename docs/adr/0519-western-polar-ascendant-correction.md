# ADR-0519：修正极区上升点与相关宫制轴线

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`src/western.cpp` 将原上升点公式保留为内部
  `raw_angle_radians`/`raw_degree_angles`，`angle_radians`/`degree_angles`
  增加极区上升点修正（原交点在西方地平线时翻转 180°；黄道与地平线在
  子午圈上相切的退化情形取东点 `LAST + 90°`；接近 0°/360° 的极小值归零），
  中天保持原公式值；Sunshine 的 Treindl 与 Makransky 两解改用原始角度以
  保留既有轴线规则与 Swiss 2.10.03 参考行为；Savard-A 在极区按原始
  `AC−MC` 判定方向并交换 4/10 宫头以符合 Swiss；`include/qizheng/western.hpp`
  更新 `angles` 文档；`tests/western_test.cpp` 新增极区角度与高纬宫头参考；
  不改 `HouseSystem`、`Chart`、`ChartOptions`、应用或 LAP 的公开形状
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、`README.md`、`AGENTS.md`、
  `docs/THIRD-PARTY-GAP.md`；不新增公开函数、星历、数据或页面
- 关联：本轮 Sunshine 实现（ADR-0514/0515/0516/0517）中发现该问题；
  行为对照为 Swiss Ephemeris 2.10.03 的 `E` 宫制 `ascmc[0]`/`ascmc[1]` 与
  高纬宫头参考

## 背景

`angles()` 的公开文档承诺返回上升点与中天。原实现直接用
`atan2(cos LAST, -(sin LAST cos ε + tan φ sin ε))`；但该式在极区
（`|φ| + ε > 90°`）可能给出黄道与西方地平线的交点（下降点），而中天
仍按原式返回。此前宫制测试多在高纬用属性关系或与 `angles()` 自身比较，
没有独立参考值，因此这个 180° 误差未被发现。Sunshine 的轴线规则也依赖
原始角度，需要和公共 `angles()` 的修正分开处理。

## 决定

1. 保留原公式为内部 `raw_angle_radians`/`raw_degree_angles`；公开
   `angles()` 与宫制使用的 `degree_angles` 改为修正版本：
   - 原上升点公式在 `|cos LAST|` 与 `|sin LAST cos ε + tan φ sin ε|`
     均小于 `1e-12` 时，取东点 `LAST + 90°`；
   - 否则由原上升点黄经求赤经与当地时角 `H = (LAST − RA) mod 360°`；
     若 `0° < H < 180°`（该点在西方地平线），上升点加 180°；
   - 中天保持 `atan2(sin LAST, cos LAST cos ε)`，不随之翻转；
   - 上升点/中天在 `1e-12 rad` 内接近 0 或 `2π` 时归零，避免星座与
     宫制边界在 0°/360° 处因浮点噪声落到相邻 30° 区间。
2. Sunshine（`SunshineTreindl`/`SunshineMakransky`）继续使用原始角度与
   各自已有的轴线规则（包括 Treindl 的双轴翻转与 Makransky 的只翻上升），
   因此其 12 宫头参考值与 ADR-0514/0517 一致，不受公共 `angles()` 修正
   影响。
3. Savard-A 在 `|φ| ≥ 90° − ε` 且原始 `normalize(AC − MC) ≥ 180°` 时按
   Swiss 的极区约定把宫头 4/10 对调（4 = 原始中天、10 = 原始中天+180°），
   其余宫头沿用原计算；非极区与既有结果不变。
4. 其他宫制的现有算法不改写。修正后的 `degree_angles` 让它们接收正确的
   上升点；`240°/70°N` 的 Pullen SD/SR、Sripati、Krusinski、Savard-A 原先
   因四角顺序检查返回错误，现在顺序成立并计算 12 宫头，与 Swiss 2.10.03
   的参考一致。其余宫制（如 Campanus、Regiomontanus、Topocentric、APC）
   在极区仍有既有的专有翻转口径差异，不在本轮范围。
5. 不改变 `angles()` 的签名、`HouseCusps` 结构、`HouseSystem` 枚举、应用、
   LAP、页面或星历；本修正只改变极区输入下的角度/宫头结果，非极区结果
   保持原值（边界归零仅影响 < 1e-12 rad 的数值噪声）。

## 验证

- `tests/western_test.cpp` 的 `angles()` 参考（Swiss 2.10.03 `E` 的
  `ascmc[0]`/`ascmc[1]`）：LAST 270°、ε 23.44、φ 80° → 上升 0°、中天 270°；
  LAST 90°、φ 80° → 180°/90°；LAST 30°、φ −89° → 182.220937091°/
  32.181397713°；LAST 123.456、φ 40° 仍为 206.641223237°/121.234109898°；
  退化 LAST 270°、ε 23.4、φ 66.6° → 0°/270°；边界 LAST 270°、ε 15°、
  φ 67° → 0°/270°。
- 开发期 912 组网格（LAST 0..345 步长 15、纬度 −89..89 的 19 档、
  ε {23.44, 15}）与 pyswisseph 2.10.03 `houses_armc(..., b'E')` 的
  `ascmc[0]/ascmc[1]` 全部一致，最大差约 4.95e-10°。
- 高纬宫头：Pullen SD/SR、Sripati、Krusinski、Savard-A 在
  LAST 240°/ε 23.4/φ 70° 的 12 宫头与 Swiss 2.10.03 一致（1e-6°）；
  Savard-A 的 4/10 宫头按原始轴向后与 Swiss 一致。对应测试由“期望报错”
  改为参考值核对。
- Sunshine Treindl/Makransky 的 12 宫头参考保持通过；轴关系断言改为与
  修正后的 `angles()` 一致（Treindl 的 cusp1=上升、cusp10=原始中天在轴
  交换时 +180°；Makransky 的 cusp1=上升、cusp10=原始中天）。
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.18 秒、
  `qizheng.chart_jpl` 4.23 秒、`qizheng.app` 8.49 秒）；文档相对链接
  6535 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
- 兼容性：`angles()` 的签名不变；非极区结果不变；极区上升点由下降点
  改为上升点（修正）；`degree_angles` 变化会同步影响使用它的宫制；
  Sunshine 参考值不变；未新增公开符号。
