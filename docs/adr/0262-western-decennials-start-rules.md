# ADR-0262：西洋希腊十年起算规则自动推导

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `DecennialsStartRule` 与
  `decennials_start_rule_name`；在 `DecennialsOptions` 与
  `DecennialsSet` 末尾追加 `start_rule`；`decennials` 支持宗派光体、
  另一光体、上升之后行星、上升主星（首年小限主星）自动推导起算主星，
  显式 `first_ruler` 保留并回显为 `ExplicitFirstRuler`；位于
  `qizheng::western` 核心库；不修改 `Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0170](0170-western-decennials.md) 与
  [ADR-0259](0259-western-decennials-explicit-start-ruler.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0170](0170-western-decennials.md) 的基础周期、
  [ADR-0256](0256-western-decennials-l3-l4.md) 的 L3/L4、
  [ADR-0259](0259-western-decennials-explicit-start-ruler.md) 的显式
  `first_ruler`，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 15 域
  “希腊十年”的“自动推导起算变体”缺口
- 决定：提供显式的 `start_rule` 推导规则（另一光体、上升之后行星、
  上升主星），不自动判断宗派光体是否受克；`first_ruler` 仍是显式覆盖，
  两者冲突时返回错误

## 背景

[ADR-0259](0259-western-decennials-explicit-start-ruler.md) 允许调用方用
`first_ruler` 指定起算主星，默认仍取宗派光体（昼太阳、夜月亮），并注明
不自动推导副光体、上升主星或首年小限主星等变体。公开资料列出的争议
起算包括：宗派光体受克时改用另一光体、上升度之后的行星、首年小限主星。
这些规则都可以由本命盘直接求得（另一光体、上升度之后第一颗七古典行星、
上升星座的古典守护星），但“宗派光体是否受克”需要额外判定体系，公开
资料也未唯一规定。本轮把可由盘面直接求得的三种规则做成显式选项，而不
把“受克改另一光体”的触发条件写死。

## 决定

1. 新增 `DecennialsStartRule`（`std::uint8_t` 枚举）：
   - `SectLight`：宗派光体（昼生太阳、夜生月亮），默认；
   - `OtherLight`：另一光体（昼生月亮、夜生太阳）；
   - `PlanetAfterAscendant`：上升度之后第一颗七古典行星；
   - `AscendantRuler`：上升星座的七古典守护星（整宫首年小限即年龄 0 的
     第一宫取上升星座，故等价于首年小限主星）；
   - `ExplicitFirstRuler`：采用 `first_ruler` 显式给出的主星，仅作为有效
     规则在结果中回显，配合 `first_ruler` 使用。
2. 新增 `decennials_start_rule_name`：返回“宗派光体”“另一光体”“上升
   之后行星”“上升主星”“显式主星”，未知枚举值为空。
3. `DecennialsOptions` 末尾追加
   `DecennialsStartRule start_rule = DecennialsStartRule::SectLight;`；
   `DecennialsSet` 末尾追加同名字段回显有效规则。
4. 解析规则：
   - 给出 `first_ruler` 时：`start_rule` 须为 `SectLight` 或
     `ExplicitFirstRuler`；与 `OtherLight`/`PlanetAfterAscendant`/
     `AscendantRuler` 组合返回错误；`first_ruler` 仍须为七古典主星；
     有效规则记为 `ExplicitFirstRuler`；
   - 未给出 `first_ruler` 时：按 `start_rule` 推导；`ExplicitFirstRuler`
     没有 `first_ruler` 返回错误；未知枚举值返回错误。
5. `OtherLight` 只取非宗派光体，不自动判断宗派光体是否受克；是否采用
   “受克时改另一光体”的完整规则由调用方决定。
6. `PlanetAfterAscendant`：要求 `Chart::angles.ascendant_deg` 有限；把
   上升度归一到 `[0, 360)`，在七古典行星中取
   `normalize_degrees(行星黄经 - 上升黄经)` 严格大于 0 且最小者；恰在
   上升度上的行星不计入；两颗行星在该最小弧上并列返回错误；没有任何
   严格位于上升度之后的行星时返回错误。
7. `AscendantRuler`：要求 `Chart::angles.ascendant_deg` 有限；用
   `zodiac_position` 取上升星座，按传统庙主关系取守护星：白羊/天蝎火星、
   金牛/天秤金星、双子/处女水星、巨蟹月亮、狮子太阳、射手/双鱼木星、
   摩羯/水瓶土星。`day_chart` 始终按太阳几何高度判定，不受
   `AscendantRuler`/`PlanetAfterAscendant` 所需的 `angles` 影响。
8. 起算主星确定后，其余六曜仍按本命黄经从起算主星起的顺行弧排序，
   `sequence`、129 个月 L1、L2 小年月数、L3/L4 按小年比例递归与末段
   截断全部不变；默认 `SectLight` 与 ADR-0259 的显式 `first_ruler` 结果
   逐位不变。
9. 不判断宗派光体是否受克（不自动改用另一光体），不实现其他起算规则、
   其他主星序列、重复 129 天周期变体、月制/年制变体、盘面/LAP 接入或
   解释文本；既有 `Chart`、星历、盘种、应用界面不变。

## 验证

- 桩盘（昼/夜盘、上升 0° 与 100°/45°）：
  - 默认与既有显式 `first_ruler` 结果、`start_rule` 回显不变
    （显式时 `ExplicitFirstRuler`）；
  - `OtherLight`：昼盘取月亮（序列同夜盘默认）、夜盘取太阳，`day_chart`
    仍按太阳高度判定；
  - `PlanetAfterAscendant`：上升 0° 时严格在后的第一颗是水星（太阳恰好
    在上升度上不计入），上升 100° 时是木星，逐项核对七项序列、L1 主星
    与起止 TDB；
  - `AscendantRuler`：上升 0°（白羊）取火星、45°（金牛）取金星，核对
    序列、周期与 `start_rule`；
  - 错误：非法规则枚举、`first_ruler` 与推导规则冲突、`ExplicitFirstRuler`
    缺少 `first_ruler`；`PlanetAfterAscendant`/`AscendantRuler` 在上升度
    非有限时报错；`SectLight`/`OtherLight` 在上升度非有限时仍成功；
    上升之后的最小弧并列与全部行星恰在上升度时报错；
  - 名称函数逐一核对五种规则名与未知值空串。
- 真实 DE440s：
  - 默认 `start_rule` 为 `SectLight`；
  - 核对 `OtherLight` 的起算主星与独立重排序列、`AscendantRuler` 由
    上升星座独立求庙主、`PlanetAfterAscendant` 由上升度与七曜黄经独立
    求最近正弧；三者的七项序列与 8 个 L1 主星/起止 TDB 均与默认盘的
    时间边界一致，`day_chart` 不变；
  - 显式 `first_ruler` 结果回显 `ExplicitFirstRuler`。
- 三套构建零警告、CTest（18/18、19/19、19/19）与 LAP 冒烟通过；
  Markdown 链接与 `git diff --check` 通过；应用界面与截图未改动。

## 后果

- 第 15 域仍为“部分”：起算主星的四种推导方式（含显式）可用于调用方
  选择；仍未自动判断宗派光体受克、其他年制、重复 129 天周期变体、
  盘面/LAP 接入；25 域计数不变；
- 默认 `SectLight` 与既有 `first_ruler` 调用完全不变；新增枚举、两个
  末尾字段与规则冲突/缺少上升度等错误路径。

## 来源与边界

争议起算规则（另一光体、上升之后行星、首年小限主星）参考
[Decennials: Planetary Periods of Life](https://astrobot.chat/en/library/knowledge/techniques/ancient/decennials)
的 Disputed cases 说明；传统庙主关系与本仓库既有 `kProfectionSignRulers`
一致。本仓库只按公开说明自行设计可选规则，不复制其代码、数据表、字符串
表或软件资源；“另一光体”在本接口中不附带受克条件，“首年小限主星”
按整宫首年（年龄 0）等于上升星座庙主解释，这些是本项目显式约定，不声称
是所有资料中的唯一口径。
