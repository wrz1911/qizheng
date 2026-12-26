# ADR-0188：西洋黄道释放角宫分级与任意黄经起运

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`ZodiacalReleasingPeriod` 末尾追加
  `is_major`、`is_moderate`、`is_minor`；新增
  `zodiacal_releasing_from_chart_longitude`；两个按盘起运函数
  （`zodiacal_releasing_from_chart` 与本函数）以本命福点为锚点标记
  L1..L4；显式 `zodiacal_releasing` 保持全部标记为 false；不修改
  `Chart`、既有相位表、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0169](0169-western-zodiacal-releasing.md)、
  [ADR-0178](0178-western-zodiacal-releasing-deeper-levels.md)、
  [ADR-0179](0179-western-zodiacal-releasing-lot-start.md)、
  [ADR-0180](0180-western-zodiacal-releasing-peak-flags.md)
- 承接：[ADR-0169](0169-western-zodiacal-releasing.md)（L1..L4 与 LB）、
  [ADR-0179](0179-western-zodiacal-releasing-lot-start.md)（福点/精神点
  自动起运）、[ADR-0180](0180-western-zodiacal-releasing-peak-flags.md)
  （角宫/峰值标记）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 14 域“黄道释放”
- 决定：把福点起 1/4/7/10 四角细分为 major（1/10）、moderate（7）、
  minor（4），并新增按盘显式起运黄经的函数；峰值与分级仍只以本命福点
  为锚点，不枚举 lot

## 背景

公开资料对黄道释放的角宫期有两个层次的说明：

- 福点起的 1/4/7/10 四个星座统称峰值/角宫期（peak/angular periods），
  无论从哪个 lot 起运，判断峰值都以福点为锚点；
- 进一步把 1 或 10 称为 major peak，7 称为 moderate，4 称为 minor
  （公开资料常按 1/10、7、4 的次序）。[ADR-0180](0180-western-zodiacal-releasing-peak-flags.md)
  已交付 `is_angular`（四角）与 `is_peak`（仅第十宫），但缺口表仍列
  “major/moderate/minor 细分”与“任意点自动起运”未实现。

黄道释放也可以从任意 lot 或点起运；公开实现以 lot 黄经或 lot 名称
选择起点，并说明峰值仍相对福点判断。本仓库现有 `zodiacal_releasing`
接受显式时间与黄经但不标记分级，`zodiacal_releasing_from_chart` 只接受
Fortune/Spirit 并应用精神点同宫前移。本 ADR 补上细分级字段和一个按盘
显式黄经起运入口，不枚举 lot、不判断任意点的来源。

## 决定

1. 在 `ZodiacalReleasingPeriod` 末尾追加 `is_major`、`is_moderate`、
   `is_minor`（默认 false），保持既有字段顺序与初始化兼容：
   - `is_major`：福点起第 1 或第 10 宫星座；
   - `is_moderate`：福点起第 7 宫星座；
   - `is_minor`：福点起第 4 宫星座；
   - `is_angular` 仍表示四角（等于三类之并集），`is_peak` 仍只表示
     福点起第十宫，因此 `is_peak` 不等同于 `is_major`（1/10）。
   五个字段由 `zodiacal_releasing_from_chart` 与新的按盘显式起运函数
   递归标记 L1..L4；显式 `zodiacal_releasing` 全部保持 false。
2. 新增 `zodiacal_releasing_from_chart_longitude(chart,
   start_longitude_deg, span_years, options)`：起运时刻取
   `chart.request.jd_tdb`，起运黄经由调用方给定；周期、LB、年长、跨度
   与选项规则沿用 `zodiacal_releasing`，不应用 Fortune/Spirit 同宫前移。
   结果中的 `is_angular`、`is_peak`、`is_major`、`is_moderate`、
   `is_minor` 均以 `part_of_fortune` 求得的本命福点为锚点；不枚举 lot，
   也不判断起运点的来历。
3. 该函数返回 `ZodiacalReleasingSet`，`start_zodiac` 即给定黄经归一后
   的星座/度数；福点仅用于分级锚点，不改变周期内容。
4. 错误边界：起运黄经非有限、缺福点所需的日/月/上升/定向/地点、本命
   时间/跨度/年长/层级非法或终点溢出时返回错误，带
   `zodiacal releasing from chart longitude` 上下文。显式
   `zodiacal_releasing` 与 `zodiacal_releasing_from_chart` 的既有错误
   边界不变。
5. 本函数的按盘显式起运不实现 lot 自动枚举或名称表、其他同宫变体、
   其他小年表、解释文本、盘面或 LAP；也不修改 `Chart`、既有相位表、
   盘种或界面。

## 边界

`is_major`/`is_moderate`/`is_minor` 只依赖周期星座相对福点的宫位序号，
不依赖起运 lot；如果从精神点或其他点起运，仍以原始福点为锚点。精神点
同宫前移只属于 `zodiacal_releasing_from_chart`；按盘显式黄经函数按给定
黄经原样起运，不做 30° 移动。`is_peak` 的窄口径（第十宫）保留以兼容
ADR-0180；需要四角统称时使用 `is_angular`。

## 验证

1. 桩盘：在既有八组自动起运树与 `max_level=4` 深层递归中核对
   `is_angular`、`is_peak`、`is_major`、`is_moderate`、`is_minor` 与
   福点锚点一致；显式 `zodiacal_releasing` 的五个字段保持 false。
2. 任意显式黄经：日异宫盘以 100° 起运、日同宫盘以原始精神点 90° 起运，
   核对与直接 `zodiacal_releasing` 一致、起运星座/度数一致、全部周期
   分级以福点为锚；同宫盘 90° 不被前移为 120°。错误路径覆盖非有限
   起运黄经、缺太阳、零跨度与非法层级。
3. 真实 DE440s：核对福点/精神点自动起运树全部五个标记；再以原始精神点
   黄经调用按盘显式起运，核对起运星座不被同宫前移、周期与直接起运
   一致、五个分级字段仍以福点为锚。
4. 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
   Markdown 链接与 `git diff --check` 通过。

## 来源

- 角宫期以福点为锚、1/10 为 major、7 为 moderate、4 为 minor 的说明
  参考
  [Major Peak Period](https://www.augurine.com/tools/major-peak-period)
  与
  [ZR: Sources, Reconstruction, and Contested Points](https://github.com/katelouie/stellium/blob/4df853d127b85f9689e0c384ac9c68448f9684f4/docs/methodology/research/zodiacal-releasing.md)；
- 从任意 lot 起运且峰值仍以福点为锚的说明参考
  [Moira timelords.py](https://github.com/TheDaniel166/moira/blob/main/moira/timelords.py)
  的 `lot_longitude`/`lot_name` 公开接口与上述 stellium 资料；
- 本仓库只按公开规则自行实现分级、锚点与显式起运，不复制其代码、数据
  表、字符串表或资源。
