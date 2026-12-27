# ADR-0225：西洋尊贵合计（必然、互容与偶然）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `DignityTotalOptions`、
  `DignityTotal`、`DignityTotalSet` 与 `dignity_totals`；位于
  `qizheng::western` 核心库；不修改 `Chart`、星历、宫位/相位、盘种、
  应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0167](0167-western-dignity-scores-almuten.md) 的必然尊贵
  评分、[ADR-0166](0166-western-receptions.md) 的接纳与互惠接纳、
  [ADR-0223](0223-western-accidental-dignities.md) 的偶然尊贵基础评分
  与 [ADR-0224](0224-western-accidental-aspects-besieging.md) 的偶然
  尊贵扩展
- 决定：以新 API 把必然尊贵评分、同类型双向互容（庙 +5、旺 +4）与
  偶然尊贵评分按行星相加，并保留三项分解；此前各独立 API 的结果与
  默认行为不变

## 背景

第三方功能缺口中的“尊贵评分与宫神星”已实现必然尊贵的 Lilly 权重评分
（`dignity_scores`）和五处宫神星，但当时不含偶然尊贵；随后
[ADR-0223](0223-western-accidental-dignities.md) 与
[ADR-0224](0224-western-accidental-aspects-besieging.md) 已提供独立的
偶然尊贵评分。接纳与互惠接纳已由 [ADR-0166](0166-western-receptions.md)
提供，但还未把互容分值并入任何合计。

公开资料给出的 Lilly 权重：

- 必然：庙 +5、旺 +4、三分 +3、界 +2、十度 +1、陷 -5、弱 -4、
  无必然尊贵（peregrine）-5；
- 互容：互容双方按“同类型”计分——双方互在对方庙宫时每个方向 +5，
  双方互在对方旺宫时每个方向 +4；
- 偶然：见 ADR-0223、ADR-0224 的宫位、运动/速度、太阳距离、月盈亏、
  东出/西入、吉/凶星部分相成相与火土夹宫。

公开实现（Moira 标准与代码）只在同一尊贵类型下把互容视为互惠
（庙-庙或旺-旺）；混合的庙-旺不构成同类型互容，三分/界/十度的互惠
接纳也不计入上述 5/4 分。本轮沿用这一同类型口径，并保留
`receptions` 对方向、尊贵体系与七古典行星的既有判定。

## 决定

1. 新增 `DignityTotalOptions`：
   - `essential`（`DignityOptions`）：必然评分选项，同时用于互容的
     尊贵判定；
   - `accidental`（`AccidentalDignityOptions`）：偶然评分选项，默认含
     部分相成相与火土夹宫；
   - `include_mutual_reception`（默认 true）：是否计入同类型双向互容。
2. 新增 `DignityTotal`（`ruler`、`essential_score`、
   `mutual_reception_score`、`accidental_score`、`total_score`）与
   `DignityTotalSet`（`options`、`bodies`，顺序日、月、水、金、火、木、
   土）。
3. 新增 `dignity_totals(chart, options)`：
   - `essential_score` 取 `dignity_scores(chart, options.essential)`；
   - `accidental_score` 取
     `accidental_dignities(chart, options.accidental)` 的 `total_score`；
   - `mutual_reception_score`：以
     `receptions(chart, {options.essential, require_aspect=false})` 的
     有向接纳入账，对每对古典行星（`first < second`）分别检查是否双方
     都存在同一尊贵类型的接纳：庙类型双方都有时各 +5，旺类型双方都有
     时各 +4；每对、每种尊贵类型至多加一次；混合庙/旺、单向接纳、
     三分/界/十度互惠不计；互容不要求两星成相；开关关闭时该分为 0；
   - `total_score = essential_score + mutual_reception_score +
     accidental_score`；
   - 需要同时满足 `dignity_scores` 与 `accidental_dignities` 的输入要求
     （七曜齐全、黄经与速度有限、太阳黄纬有限、宫头有限且覆盖七曜、
     地球定向与真黄赤交角及地点有效等）；不读取 `Chart::aspects`、
     不调用星历、不修改 `Chart`。
4. 不包含：宫位/日主/时主、中天宫神星、宫神星加重、南北交点/固定恒星
   合相、宫位/日主/时主等其他 Lilly 项；不改变 `dignity_scores`、
   `receptions`、`accidental_dignities` 或既有宫神星的结果；本合计
   **不是完整 Lilly 尊贵总分**。

## 验证

- 桩测试：
  - 构造三类盘：庙互容（月亮处女-水星巨蟹、金星天蝎-火星金牛）核对
    双方各 +5；旺互容（月亮双鱼-金星金牛）核对双方各 +4；混合庙/旺
    （太阳巨蟹-月亮白羊）核对互容分为 0；
  - 核对 `essential_score`、`accidental_score`、`mutual_reception_score`
    与 `total_score`，以及 `total_score` 等于三项之和；
  - `include_mutual_reception=false` 时互容分为 0；自定义必然/偶然选项
    正确回显并传入各自评分；缺星、非有限速度/太阳黄纬、宫头不覆盖、
    非法地点与非法选项错误路径；
  - 真实 DE440s：以 `dignity_scores`、`accidental_dignities` 与
    `receptions` 独立核对三项与总分，并验证关闭互容开关后的结果。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- “尊贵评分与宫神星”新增跨必然/互容/偶然的合计领域 API；偶然尊贵
  总分与互容分值已有独立、可测试的汇总；该项仍为“部分”，因为
  宫位/日主/时主、中天宫神星、宫神星加重、交点/固定恒星合项等未实现；
- 25 域总体计数保持**完整 8、部分 17、缺 0**；既有必然评分、偶然
  评分、接纳、宫神星与其他领域 API 不受影响；
- 互容只取同类型庙/旺双向；混合互容与其他尊贵互惠不计入总分，若需要
  应另加显式选项，不混入默认结果。

## 来源与边界

- 必然/偶然权重与互容庙 +5、旺 +4 的公开资料：
  [Moira Dignities Backend Standard](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/DIGNITIES_BACKEND_STANDARD.md)、
  [Moira Lexicon: Mutual reception](https://moira-astro.com/lexicon/mutual-reception)
  与 [Horary dignity scoring (Zenodo)](https://zenodo.org/records/24090195)；
- 互容同类型（庙-庙、旺-旺）判定与混合庙/旺不计的实现说明参考
  [moira/dignities.py](https://github.com/TheDaniel166/moira/blob/main/moira/dignities.py)；
- 本仓库按公开权重与自身 `Chart` 数据独立设计合计类型、互容筛选与验证，
  不复制其代码、数据表、字符串表或软件资源；不包含上述未实现项目或
  `Chart`/界面/LAP 接入。

## 后续

- 偶然分的月球交点与固定恒星合相扩展由
  [ADR-0227](0227-western-ephemeris-accidental-dignities.md) 提供；
  `dignity_totals` 仍只使用核心 `accidental_dignities`，不自动联动
  星历扩展，其偶然分不含交点/固定恒星项。
- 星历层尊贵合计由
  [ADR-0229](0229-western-ephemeris-dignity-totals.md) 的
  `dignity_totals_with_ephemeris` 提供；`dignity_totals` 仍只用核心
  偶然分，不自动联动星历扩展。
