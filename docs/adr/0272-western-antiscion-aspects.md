# ADR-0272：西洋映点/对映点相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `AntiscionAspectOptions`、
  `AntiscionAspect`、`AntiscionAspectSet` 与
  `antiscion_aspects(chart, options)`；对每个有序锚点对与两种映点
  类别，取另一锚点与映点/对映点的最佳已启用相位；不修改 `Chart`、
  既有映点/赤纬 API、应用选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的映点/
  对映点定义与直接接触、[ADR-0271](0271-western-house-cusp-antiscia.md)
  的宫头映点，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  “映点与赤纬”缺口中的“对反射点的其他相位”
- 决定：新增 `antiscion_aspects(chart, options)`：对 12 锚点的每个
  有序对 `(first, second)`（`first != second`）与两种映点类别，用
  `AspectOrbs`（默认五项主相位、次相位可显式启用）求 `second` 与
  `first` 映点/对映点的最佳相位；每 (first, second, kind) 至多一条，
  按 first、second、`AntiscionKind` 枚举序排列

## 背景

映点与赤纬领域已有：

- `antiscion_longitude_deg` / `contra_antiscion_longitude_deg` 的纯公式；
- `antiscion_positions(chart)`：十曜、上升、中天的映点/对映点黄经、
  星座与落宫；
- `antiscion_contacts(chart, options)`：只判断第二锚点与第一锚点的
  映点/对映点的直接接触（即合相式接触），不判断六合/刑/拱/冲等；
- `house_cusp_antiscia(chart)`：十二宫头的映点/对映点位置（ADR-0271）。

缺口清单记录“不含……对反射点的其他相位”。本决定为十二锚点新增对
映点/对映点的完整相位判断：另一锚点与反射点之间按 `AspectOrbs` 取
最佳已启用相位（默认主相位含合相，次相位可显式启用），不改变既有
直接接触语义，也不把宫头或其他宫头相位混入。

## 决定

1. 在 `qizheng/western.hpp` 新增：
   - `AntiscionAspectOptions { AspectOrbs aspect_orbs{}; }`；
   - `AntiscionAspect`：`first`、`second`（有序锚点对，`first !=
     second`）、`kind`（`AntiscionKind`）、`aspect`（`AspectKind`）、
     `reflected_longitude_deg`、`exact_angle_deg`、`separation_deg`、
     `orb_deg`；
   - `AntiscionAspectSet`：`aspect_orbs` 与 `aspects`；
   - `antiscion_aspects(const Chart& chart,
     const AntiscionAspectOptions& options = {})`。
2. 计算规则：
   - 对每个 `first`、`second`（`first != second`）与
     `AntiscionKind::Antiscion`/`ContraAntiscion`：
     - `reflected` 为 `first` 黄经的映点 `(180° − λ) mod 360°` 或
       对映点 `(360° − λ) mod 360°`；
     - 用 `AspectOrbs` 中已启用的相位匹配 `second` 与 `reflected`，
       取 `|实际角距 − 精确相位角|` 最小者；同差按 `AspectKind` 顺序
       取前者；
     - 仅当偏差不超过对应容许度时加入结果；每 (first, second, kind)
       至多一条；
   - 结果按 first、再按 second、再按 `AntiscionKind` 枚举序排列。
3. 选项非法、缺锚点或锚点黄经非有限时返回错误；不需要宫头、地点、
   速度或相位表；不调用星历、不修改 `Chart`，不写入相位/盘种或界面；
   不判断与反射点的直接接触（另由 `antiscion_contacts` 提供）、宫头
   映点相位或入相/出相。

## 验证

- `tests/western_test.cpp`：以 12 锚点桩盘，用独立相位表重算
  12×11 有序对 × 2 类别的最佳相位，比较默认选项与启用半六合/半刑/
  补八分相（各 1°）后的数量、排序、类别、精确角、实际角距与
  `orb_deg`；
- 核对默认选项不启用次相位、启用后次相位值保留；
- 错误路径：负次相位容许度、非有限容许度与锚点黄经非有限；
- 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
  扫描无缺失，`git diff --check` 通过。

## 后果

- 映点/对映点从“直接接触”扩展为“接触 + 其他相位”的领域 API；既有
  `antiscion_contacts`、`antiscion_positions`、宫头映点与赤纬 API 不变。
- 尚未接入 `Chart`、相位表、盘面或 LAP；不包含宫头映点相位、宫头
  与其他锚点相位、入相/出相或页面。

## 来源与边界

映点/对映点的至点轴镜像定义来自
[ADR-0164](0164-western-antiscia-declination.md)；相位种类、容许度
默认与“取最小偏差、同差按 `AspectKind` 顺序”的匹配规则沿用既有
`AspectOrbs`/主盘相位语义（ADR-0156、ADR-0157 等）；本决定不引入新
的容许度默认值或相位角度。
