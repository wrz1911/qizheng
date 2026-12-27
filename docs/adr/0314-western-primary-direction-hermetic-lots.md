# ADR-0314：西洋主限十曜至七赫尔墨斯点

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionLot`、`PrimaryDirectionLotSet` 与
  `primary_directions_to_hermetic_lots(chart, options)`；
  `src/western.cpp` 复用 `primary_directions`、
  `hermetic_lots` 与非角宫头的比例半日弧公式；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩盘/真实 DE440s 独立重算；复用
  `PrimaryDirectionOptions`；不修改 `Chart`、既有主限 API、星历、盘种、
  界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0159](0159-western-hermetic-lots.md) 的七赫尔墨斯点、
  [ADR-0310](0310-western-primary-direction-house-cusps.md) 的非角宫头
  比例半日弧，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域
  “其他方向点（恒星、虚点、中点、阿拉伯点）未做”
- 决定：新增“十曜至七赫尔墨斯点”的窄主限分支：七个方向点取
  `hermetic_lots` 的黄经并视为黄纬 0，星体与方向点按 Placidus 比例
  半日弧求直接/逆向弧；固定 70 条。恒星、月球交点/莉莉丝/近地点、中点、
  其他阿拉伯点（177 项全表）与其他体系不作本轮范围

## 背景

主限领域已有十曜至四角点、行星至行星、黄道平行/反平行、十曜至十二宫头、
rapt parallel 与 mundane parallel；第 24 域仍记“其他方向点（恒星、虚点、
中点、阿拉伯点）”未实现。七赫尔墨斯点（福点、精神点、爱欲点、必然点、
勇气点、胜利点、复仇点）已由 ADR-0159 以独立领域 API 提供，其公式与
`part_of_fortune` 共用昼夜判定，并有独立测试覆盖。把七点接入主限方向是
最小、可验证的方向点扩展：方向点只给黄经（黄纬 0），沿用
[ADR-0310](0310-western-primary-direction-house-cusps.md) 已确立的
非角宫头比例半日弧公式即可，不需要新增天文物或第三方数据。

## 决定

1. 新增类型与函数：
   - `PrimaryDirectionLot`：`body`、`lot`、`direct_arc_deg`、
     `converse_arc_deg`、`direct_years`、`converse_years`、
     `direct_jd_tdb`、`converse_jd_tdb`；
   - `PrimaryDirectionLotSet`：`natal_jd_tdb`、`ramc_deg`、
     `arc_deg_per_year`、`year_days`、`frame`、`directions`；
   - `primary_directions_to_hermetic_lots(chart, options)`。
2. 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
3. 方向点取 `hermetic_lots(chart)` 的七个黄经，黄纬视为 0；十曜按
   `options.frame` 取实际黄纬（`InMundo`）或 0（`InZodiaco`）。
4. 每颗星与每个点的半天弧/子午距按既有 Placidus 比例半日弧几何求
   `AD`、`DSA/NSA`、`H = signed(RAMC − RA)` 与 `MD`；
   `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`。
5. 结果按 `body`（`kBodyOrder`）→`lot`（`LotKind` 顺序：福、精神、爱欲、
   必然、勇气、胜利、复仇）排列，固定 70 条；两条弧在 `[0,180]`，通常
   不互补，1e-9° 内视为 0；`direct_years` 非负、`converse_years` 非正
   （精确时均为 0），日期 `natal_jd_tdb + years × year_days`。
6. 校验：先调用 `primary_directions(chart, options)`，继承选项、本命
   时刻、GAST、真黄赤交角、地点、十曜坐标与可升落前提；再调用
   `hermetic_lots(chart)`，继承七古典行星、上升、宫头、地球定向与地点
   前提；两类错误带 `primary directions to hermetic lots` 上下文返回。
   七个方向点与十曜的半天弧必须可计算（否则带点名/星名报错）。不读取
   速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、既有主限
   API、盘种或界面。
7. 不包含：恒星、月球交点/莉莉丝/近地点、宿命点/反宿命点/东升点/西降点、
   中点、177 项阿拉伯点全表、其他方向点（十二宫头与七赫尔墨斯点之外）、
   其他时间键、解释文本、页面或 LAP。

## 验证

- 桩盘（`tests/western_test.cpp`）：取已知昼生七点黄经
  （190°、10°、110°、280°、260°、130°、240°），地点赤道、GAST 0、
  `Angles{100°,10°}` 与等宫宫头；独立按 RA/δ、DSA/NSA、H、MD 与
  比例半日弧重算全部 70 条直接/逆向弧、年数与 TDB；木星取 5°黄纬验证
  `InMundo` 与 `InZodiaco` 差异；`InZodiaco` 对非太阳星体的黄纬 NaN
  忽略（太阳黄纬因 `hermetic_lots` 要求仍须有限）、`InMundo` 报错；
  覆盖零速率、缺曜与上升非有限错误。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：逐条独立重算 70 条，核对
  表头、顺序、两套 `frame`（非太阳黄纬 NaN 忽略与 `InMundo` 报错）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 主限方向点从四角/十二宫头扩展到七赫尔墨斯点；结果不写入 `Chart`，
  应用暂无页面、盘种、LAP 或截图。
- 应用可后续以视图模型/LAP 语义状态接入，视觉细节另由人工配合。

## 来源与边界

- 七赫尔墨斯点的定义、顺序、昼夜公式与前提沿用
  [ADR-0159](0159-western-hermetic-lots.md)；
- 非角宫头的 Placidus 比例半日弧公式沿用
  [ADR-0310](0310-western-primary-direction-house-cusps.md)；
- 本仓库只采用公开数学关系自行实现与验证，不复制第三方代码、表格、
  示例数据或字符串；本轮不新增外部数据或来源。
