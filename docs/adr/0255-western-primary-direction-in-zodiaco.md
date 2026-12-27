# ADR-0255：西洋主限：黄道投影（in zodiaco）到四角点

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `PrimaryDirectionFrame`
  （`InMundo`/`InZodiaco`）与 `primary_direction_frame_name`，
  `PrimaryDirectionOptions` 末尾追加 `frame`（默认 `InMundo`），
  `PrimaryDirectionSet` 末尾追加 `frame` 回显；`primary_directions` 在
  `InZodiaco` 时以视黄经投影（黄纬视为 0）求十曜到中天/天底/上升/下降
  的直接/逆向弧。默认 in-mundo 的结果、字段与语义不变
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖、页面或 LAP
- 后续扩展：[ADR-0264](0264-western-primary-direction-between-bodies.md)
  以同一 `PrimaryDirectionOptions::frame` 追加行星至行星的 Placidus 比例
  半日弧；本 ADR 的星体至四角点 in-zodiaco 结果与语义不变
- 承接：[ADR-0202](0202-western-primary-direction-arcs.md) 的范围 7
  “不包含黄道投影方向”与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 24 域“特殊盘型”的“黄道投影”缺口
- 决定：为既有十曜→四角点主限增加 in-zodiaco 坐标口径；不实现行星至
  行星主限、平行/反平行、半日弧/极球法或页面

## 背景

ADR-0202 实现了 in-mundo 主限：由十曜的视黄经与视黄纬、日期真黄赤
交角求日期真赤道 `RA`/`δ`，再用本命地理纬度求斜升差
`AD = asin(tan φ tan δ)`、斜升 `OA = RA - AD`、斜降 `OD = RA + AD`，
最后按四角点公式求日周弧。传统主限另有 in-zodiaco 口径：星体被视为
黄道上的点，忽略黄纬，把该黄经投影到黄道后再按同一日周运动带到四角点。
两套口径在数学上只差“是否使用星体实际黄纬”，已有输入已经足够，
不需要新星历、数据或页面。

## 决定

1. 新增 `PrimaryDirectionFrame`（`InMundo`、`InZodiaco`）；
   `primary_direction_frame_name` 返回“实际位置”“黄道投影”，未知枚举值
   返回空视图。
2. `PrimaryDirectionOptions` 末尾追加 `frame`，默认
   `PrimaryDirectionFrame::InMundo`；`PrimaryDirectionSet` 末尾追加
   `frame` 回显采用的坐标。既有字段、默认值、40 条结果顺序与 in-mundo
   数值不变。
3. `InZodiaco` 时，对每颗星体只取视黄经 `λ`，与黄纬 `0` 及日期真黄赤
   交角求日期真赤道 `RA`/`δ`；此后 `AD`、`OA`/`OD`、四角点弧
   `RA - RAMC`、`RA - (RAMC + 180°)`、`OA - (RAMC + 90°)`、
   `OD - (RAMC + 270°)`、归一到 `[0, 360)`、`1e-9°` 精确阈值、
   `direct`/`converse` 弧与年份/日期换算完全沿用 ADR-0202。
4. 输入要求：
   - `InMundo` 与 ADR-0202 相同：十曜齐全、黄经与黄纬有限、黄纬在
     `[-90, 90]`；
   - `InZodiaco`：十曜齐全且视黄经有限；黄纬被忽略，可为非有限值或
     越界值而不改变结果；
   - 两种模式都要求本命 TDB、地理经度有限，地理纬度在 `(-90, 90)`，
     GAST 有限，真黄赤交角在 `(0, 90)`，且每颗星体的
     `tan φ tan δ` 落在 `[-1, 1]`（否则该星体不能在本命纬度升落）。
5. 非法 `frame` 枚举值返回错误 `primary directions requires a valid
   frame`；其他错误沿用 ADR-0202 的 `primary directions` 上下文。
6. 不包含：行星至行星主限、恒星黄道主限、其他方向点、平行/反平行、
   半日弧/极球法、其他时间键、解释文本、页面或 LAP。

## 依据

- in mundo / in zodiaco 的主限区分沿用 ADR-0202 引用的公开定义
  [Primary direction (astrology)](https://en.wikipedia.org/wiki/Primary_direction_%28astrology%29)
  与 Alan Leo 的公开文本
  [Primary Directions](https://archive.org/download/alan-leo-primary-directions/Alan%20Leo%20Primary%20Directions.pdf)；
- 黄经到赤经/赤纬的转换与 ADR-0202、本仓库占星地理线/Parans 一致，
  直接使用既有日期真黄赤交角口径；黄纬置 0 即黄道投影；
- 本仓库只按公开球面天文关系自行推导与实现，不复制第三方代码、表格、
  示例或数值，也不声称与任何商业软件的主限口径一致。

## 验证

- `qizheng.western` 桩盘（RAMC 130°、40°N/30°E、GAST 100°、
  真黄赤交角 23.4392911°）：
  - 40 条 in-zodiaco 结果全部按 `λ`、`β=0` 独立重算 `RA`/`δ`/`AD`/
    `OA`/`OD` 与四角点弧核对，容差 `1e-9°`；
  - 黄纬为 0 的星体在两种 `frame` 下弧相同；黄纬 5° 的木星至少一个
    角点与 in-mundo 不同，证明黄纬只在 in-mundo 参与；
  - 将十曜黄纬全部置为非有限值后 in-zodiaco 仍成功且弧不变，
    in-mundo 返回错误；
  - 太阳→中天为 0 弧、→天底为 180°；frame 名称、回显、选项回显与
    非法枚举错误路径。
- `qizheng.chart_jpl` 真实 DE440s 本命盘：
  - 按 `λ`、`β=0` 独立重算 40 条 in-zodiaco 弧并核对；
  - 十曜黄纬置为非有限值后 in-zodiaco 结果不变，默认 in-mundo 仍拒绝。
- 三套构建零警告、CTest（18/18、19/19、19/19）与 LAP 冒烟通过；
  Markdown 链接无缺失；应用界面与截图未改动。

## 后果

- 第 24 域仍为“部分”：已有 in-mundo 与 in-zodiaco 到四角点；仍无
  行星至行星主限、平行/反平行、半日弧/极球法、页面或 LAP；25 域计数
  保持“完整 8、部分 17、缺 0”；
- 默认 in-mundo 输出与既有 API 行为不变，只在选项/结果末尾追加字段并
  新增枚举与名称函数；
- 后续可在同一 `frame` 口径上扩展行星至行星或平行/反平行，但不得把
  本结果宣称为完整主限。

## 来源与边界

本 ADR 只使用公开的主限概念、球面天文公式与本仓库既有地球定向口径。
没有引入新的第三方星历、数据表、表格、示例或运行时依赖。
