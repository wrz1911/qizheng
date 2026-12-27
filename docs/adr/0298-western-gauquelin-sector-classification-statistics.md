# ADR-0298：西洋高奎林 36 扇区的正区/中性区分区与盘级统计

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `GauquelinZone`、`gauquelin_zone_name`、
  `gauquelin_sector_zone`、`GauquelinBodySector`、
  `GauquelinSectorStatistics` 与 `gauquelin_sector_statistics(chart)`；
  不修改 `gauquelin_sectors`/`gauquelin_sector_of`、`HouseSystem`、`Chart`、
  既有宫制、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历数据、
  依赖或页面
- 承接：[ADR-0287](0287-western-gauquelin-sectors.md) 的高奎林 36 扇区
  边界与归属，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 中
  “高奎林扇区/Gauquelin”行“无应用层环层/统计”的领域层缺口
- 决定：按公开高奎林标准把扇区 1–3、10–12、19–21、28–30 划为正区
  （plus zone），其余 24 个扇区为中性区；新增纯分类函数与由本命盘求
  十曜扇区归属、扇区计数、正区/中性区计数的统计入口

## 背景

高奎林 36 扇区已有边界与黄经归属（ADR-0287），但缺口清单的
“高奎林扇区/Gauquelin”行仍记“无应用层环层/统计”。公开 Gauquelin 标准
把 36 扇区（各 10°）分成 12 个正区扇区——各角点之后的三个扇区
（上升点后 1–3、中天后 10–12、下降点后 19–21、天底后 28–30）——和
24 个中性区扇区；本库此前没有分区或盘级计数。

本决定只补领域层的分区与计数，不做统计检验（如卡方/显著性）、不做
应用环层，也不引入其他扇区数（18 等）变体。

## 决定

1. 在 `qizheng/western.hpp`（实现位于 `qizheng_core`）新增：
   - `enum class GauquelinZone : std::uint8_t { Neutral, Plus }`；
   - `gauquelin_zone_name(zone)`：返回“中性区”“正区”，未知枚举值为空；
   - `gauquelin_sector_zone(sector)`：扇区 1..36 → `GauquelinZone`；
     正区为 `{1,2,3}`、`{10,11,12}`、`{19,20,21}`、`{28,29,30}`
     （各角点起的三个扇区），其余为中性区；扇区不在 1..36 时返回错误，
     错误带 `gauquelin sector zone` 上下文；
   - `GauquelinBodySector { Body body; double longitude_deg;
     std::uint8_t sector; GauquelinZone zone; }`；
   - `GauquelinSectorStatistics { GauquelinSectorSet sectors;
     std::array<GauquelinBodySector, kBodyCount> bodies;
     std::array<std::size_t, 36> sector_counts;
     std::size_t plus_zone_count; std::size_t neutral_zone_count; }`；
   - `gauquelin_sector_statistics(chart)`：由 `chart.orientation.gast_deg`
     与 `chart.request.location` 求地方视恒星时，调用
     `gauquelin_sectors(last, true_obliquity, latitude)` 求边界；十曜按
     `chart.bodies[0..9]`（`kBodyOrder`）读取黄经、归一后调用
     `gauquelin_sector_of`，按 `gauquelin_sector_zone` 分类并统计每扇区
     星体数与正区/中性区计数；`sector_counts` 索引 0 = 扇区 1。
2. 校验：`Chart::orientation.gast_deg` 有限、真黄赤交角在 (0,90)、地点
   经度有限且纬度在 (-90,90)、该纬圈上 Placidus 可定义（高纬不可定义时按
   `gauquelin_sectors` 的错误返回）、十曜黄经有限；错误带
   `gauquelin sector statistics` 上下文。
3. 只读取地球定向、地点与十曜黄经；不读 `Chart::aspects`、宫头或速度，
   不调用星历、不修改 `Chart`；不包含统计检验/显著性判断、其他扇区数、
   解释文本、应用界面或 LAP。

## 验证

- `tests/western_test.cpp`（`qizheng.western`）新增块：
  - 1..36 全部扇区的正区/中性区与公开标准一致，0/37 报错；区域名称与
    未知枚举空名称；
  - 以 `gauquelin_sectors` 的 10 个扇区起点（1/2/3/4/10/19/28/29/35/36）
    构造十曜黄经：核对边界归属、`zone`、`sector_counts`（逐扇区）、
    正区 7 / 中性区 3 与扇区表回显；
  - 十曜全部落在扇区 1 起点：`sector_counts[0]=10`、正区 10、中性区 0；
    黄经 +360° 后仍归入扇区 1 且归一化；
  - 错误路径：GAST NaN、交角 0、纬度 95°/89°N、地点经度 NaN、十曜黄经
    NaN；
- `tests/chart_jpl_test.cpp` 真实 DE440s：核对 `gauquelin_sector_statistics`
  的每颗星体扇区/分区与 `gauquelin_sectors` + `gauquelin_sector_of` +
  `gauquelin_sector_zone` 独立重算一致，扇区计数合计 10、正区+中性区=10。

## 后果

- 高奎林 36 扇区从“边界/归属”扩展为“归属 + 分区 + 盘级计数”；应用层
  环层/统计面板与 LAP 接入仍未实现（界面视觉细节需人工配合）。
- 未实现：统计显著性检验、其他扇区数（非 36）、其他正区口径（部分传统
  把角点后 1–6 区都视作增强）、宫位制切换下的重算、解释文本。

## 来源与边界

扇区边界与归属沿用 [ADR-0287](0287-western-gauquelin-sectors.md)；正区
口径沿用公开高奎林标准（扇区 1–3、10–12、19–21、28–30，其余中性；
“primary plus zones … sectors 1-3 after rise and 10-12 after upper
culmination”及对角点的对应）。本仓库自行实现分类与计数，不复制第三方
代码、数据表或字符串。
