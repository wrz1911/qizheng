# ADR-0522：西洋 Regiomontanus 极球法星体间主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionRegiomontanusBetween`、
  `PrimaryDirectionRegiomontanusSet` 与
  `primary_directions_between_bodies_regiomontanus(chart, options)`；
  `src/western.cpp` 新增内部 `regiomontanus_pole_deg`（带符号位置圈极）
  与 `regiomontanus_w_deg`（斜升坐标），实现 90 条有序对的正逆弧、
  年数与 TDB 映射；`tests/western_test.cpp` 新增北/南半球、
  `InMundo`/`InZodiaco`、锚点与错误路径测试；同步
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不改既有 Placidus API、`Chart`、应用或 LAP 的接口
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据、页面或 LAP
- 关联：公开定义参照 Rumen Kolev 对 Regiomontanus 主限的说明（位置圈
  经过星体与南北地平点；Under the Pole 以化极盘将位置圈视为新地平）与
  moira 主限几何的公开实现（仅用于数学口径与开发期对照，未复制代码）；
  既有 Placidus 比例半日弧见 ADR-0264

## 背景

`docs/THIRD-PARTY-GAP.md` 第 24 项长期记录“仍无 Regiomontanus 极球法或
其他半日弧体系”。既有 `primary_directions_between_bodies` 只实现 Placidus
比例半日弧（正逆弧均在 `[0,180]`）。Regiomontanus 极球法与 Placidus 的
差异在于：先取星体位置圈（经过该星与南北地平点的大圆）极的带符号赤纬
为极高度 `P`，再用该极下的斜升坐标差求弧。

## 决定

1. 新增 `PrimaryDirectionRegiomontanusBetween` /
   `PrimaryDirectionRegiomontanusSet` 与独立函数
   `primary_directions_between_bodies_regiomontanus`，复用
   `PrimaryDirectionOptions` 的时间键与 `InMundo`/`InZodiaco` 口径；
   不改既有 Placidus 返回结构与类型。
2. 带符号极高度：南地平点
   `S = (sin φ cos RAMC, sin φ sin RAMC, −cos φ)`，星体赤道单位向量
   `X = (cos δ cos RA, cos δ sin RA, sin δ)`，`Q = S × X`，
   `P = asin(Q_z/|Q|)`（度）；北半球东侧 `P` 为正、西侧为负，南半球
   相反；`|Q| ≤ 1e-12`（星体在南北地平点）返回错误。
3. 斜升坐标 `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`；
   若 `tan P · tan δ` 超出 `[−1,1]`（含舍入容差）返回错误。
4. 直接弧 `normalize(W_{P_s}(promissor) − W_{P_s}(significator))`；
   逆向弧 `normalize(W_{P_p}(significator) − W_{P_p}(promissor))`；
   两弧均在 `[0,360)`，1e-9° 内视为 0；与 Placidus 比例半日弧不同，
   两弧不必互补，也不折叠到 `[0,180]`。
5. `direct_years` 非负、`converse_years` 非正（精确时均为 0）；
   `direct_jd_tdb`/`converse_jd_tdb` 以 `options.arc_deg_per_year` 与
   `options.year_days` 映射，与既有主限一致。
6. 结果固定 90 条，按 `kBodyOrder` 排列 significator、再按
   `kBodyOrder` 排列 promissor 并跳过同一星体；`InMundo` 需要黄纬有限
   且在 `[-90,90]`，`InZodiaco` 只用黄经（黄纬视为 0，可为非有限值）。
7. 初始校验与既有星体间主限一致，再逐极校验 10×10 个斜升坐标组合：
   任一天球极、南北地平点、`tan P · tan δ` 越界、非法选项、缺曜或
   非有限输入返回带
   `Regiomontanus primary directions between bodies` 上下文的错误。
8. 验证：测试图（φ=40°、RAMC=130°）以独立的“绝对极 + 东/西判定”公式
   逐对核对 90 对正逆弧（1e-6°）；锚点 Sun→Saturn
   7.464176455°/352.339908492°、Sun→Pluto、Jupiter→Saturn、
   Mercury→Venus、Mars→Jupiter、Sun→Moon=180°；南纬 −35° 锚点；
   `InZodiaco` 锚点 Jupiter→Saturn 94.928352909°/265.071647091°；
   开发期 6000 组随机样例两种公式一致（最大差 4.7e-11°）；天球极、
   南北地平点、高纬 80°、非法选项、缺曜与非有限输入返回错误。
9. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.18 秒、
   `qizheng.chart_jpl` 4.31 秒、`qizheng.app` 8.52 秒）；文档相对链接
   6552 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
10. 兼容性：只新增公开符号与函数，不改既有 Placidus 函数、`Chart`、
    宫制、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- Rumen Kolev, “What are the Primary Directions?”, Babylonian Astrology
  （公开说明：Regiomontanus 主限使用 Under the Pole，星体的极与
  Regiomontanus/Campanus 体系的口径相关）。
- considerations 期刊 14-2 “Regiomontanus Primaries”（公开检索片段用于
  确认 Regio-O-Pole 与 `RAMC_PO` 口径；archive.org 当前不可达）。
- moira 开源主限几何实现（`moira/primary_directions/` 的公开实现）用于
  数学口径对照与开发期验证；未复制其代码、数据或字符串。
