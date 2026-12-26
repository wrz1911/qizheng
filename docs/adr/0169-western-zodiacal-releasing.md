# ADR-0169：西洋黄道释放（Zodiacal Releasing）基础

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `ZodiacalReleasingOptions`、
  `ZodiacalReleasingPeriod`、`ZodiacalReleasingSet` 与
  `zodiacal_releasing`；实现显式起运时间/黄经下的 L1/L2 周期、L2 的
  LB（loosing of the bond）与末项截断；不修改 `Chart`、既有相位表、
  应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0162](0162-western-profections.md)（时间主领域）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“黄道释放”条目
- 决定：先交付无需宫头与星历的 L1/L2 核心；起运点由调用方显式给出
  时间与黄经；不实现 L3/L4、峰值、Fortune/Spirit 自动起运或解释层

> 后续扩展：[ADR-0178](0178-western-zodiacal-releasing-deeper-levels.md)
> 将 `max_level` 扩展到 1..4，增加 L3/L4 递归周期、各级 LB 与截断；
> 默认层级与 L1/L2 语义不变；[ADR-0179](0179-western-zodiacal-releasing-lot-start.md)
> 增加福点/精神点自动起运与精神点同宫前移；
> [ADR-0180](0180-western-zodiacal-releasing-peak-flags.md) 增加自动起运
> 路径的峰值/角宫标记。

## 背景

黄道释放（Zodiacal Releasing）是希腊化时间主术：从福点或精神点的
星座起，按黄道顺序释放；每个星座的年限是其所主行星的“小年”
（minor years）：

| 星座 | 小年 | 星座 | 小年 |
|---|---:|---|---:|
| 白羊 | 15 | 天秤 | 8 |
| 金牛 | 8 | 天蝎 | 15 |
| 双子 | 20 | 射手 | 12 |
| 巨蟹 | 25 | 摩羯 | 27 |
| 狮子 | 19 | 水瓶 | 30 |
| 处女 | 20 | 双鱼 | 12 |

十二星座合计 211 年；释放经过双鱼后继续从白羊循环。公开传统把
L1 称为年、L2 子周期按月份计：L2 的每个子周期长度等于该星座的小年
数（以月为单位），十二个子周期合计 211 个月；L1 若长于 17 年 7 个月，
L2 在走完这 211 个月后会遇到 loosing of the bond（LB）：不回到起始
星座，而是跳到其对面的星座，再按黄道顺序继续。较短的 L1 不会触发 LB，
其最后的 L2 子周期按父周期结束点截断。L1 本身不产生 LB，只按星座
顺序循环。

公开资料对年长有 360 天与 365.2422 天等不同约定；旧说以 360 天为
古典年，现代软件也常改用回归年。本项目把年长做成显式选项，默认采用
360 天古典年，调用方可覆写。起点方面，本轮不自动计算福点/精神点，
也不处理二者同宫时精神点前移的规则；起运时间与黄经必须由调用方给出。

## 决定

1. 新增 `ZodiacalReleasingOptions`（`year_days = 360.0`、
   `max_level = 2`）、`ZodiacalReleasingPeriod`、
   `ZodiacalReleasingSet` 与 `zodiacal_releasing`。结果以 L1 周期为
   根，子周期保存在 `children`；周期保存层号、星座、守护星、起止
   TDB、L2 的 LB 标记与子周期。
2. 起运黄经先归一到 `[0, 360)`，再取所在星座；起运黄经只决定起始
   星座，不按度数缩短首段。L1 从起运星座起按黄道顺序生成，每段长度为
   `小年 × year_days`；经过双鱼后继续从白羊循环，不在 L1 触发 LB。
3. L2 在每个 L1 内从该 L1 的星座起按黄道顺序生成；L2 单位长度为
   `year_days / 12`，每个 L2 子周期长度为 `小年 × year_days / 12`。
   如果 L1 长度超过 211 个 L2 单位，十二星座走完后跳到该 L1 起始星座
   的对宫并继续按黄道顺序；跳转后的第一个子周期标记
   `is_loosing_of_the_bond=true`，其余子周期为假。L1 较短时最后一个
   L2 截断到 L1 终点。
4. `span_years` 为分析跨度，`end_jd_tdb = start_jd_tdb + span_years ×
   year_days`；最后一个 L1 与其中最后一个 L2 都截断到分析终点。`max_level`
   只允许 1 或 2；为 1 时 L1 的 `children` 为空。
5. 输入校验：起运时间、起运黄经、跨度、年长均须有限；跨度与年长须
   为正；`max_level` 须为 1 或 2；起运与跨度乘积的终点须有限。错误返回
   `expected`，不静默回退。函数只使用显式时间、黄经与选项，不读取
   `Chart`、不调用星历、不修改 `Chart`、既有相位表、盘种、界面或 LAP。
6. 本 ADR 不实现：L3/L4；峰值/角宫标记；Fortune/Spirit 或任意点的
   自动起运；二者同宫时精神点前移；其他小年表或 211 循环之外的替代
   规则；起运前/后的宫位、相位、尊贵或解释文本；盘面显示、搜索或
   LAP。上述内容应另行设计，不能把本轮结果视为完整黄道释放体系。
7. 测试：
   - 桩盘以处女 20 年为例核对 L1、L2 的 15 个子周期（含 211 个月后
     的 LB 跳转与最后截断）、星座/守护星、起止 TDB 与 LB 标记；
   - 核对 30 年跨度下的 L1 循环、L1 与 L2 的截断、`max_level=1`、
     起运黄经不缩短首段与自定义 `year_days`；
   - 错误路径覆盖非有限起运/黄经/跨度/年长、零或负跨度/年长、
     非法 `max_level` 与终点溢出；
   - 真实 DE440s 用本命福点作为显式起运黄经，核对起运星座、L1 长度、
     L2 首段与末段截断。
8. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 后果

- 领域层现在可以单独求黄道释放的 L1/L2 周期与 LB；调用方可用
  `part_of_fortune` 或 `hermetic_lots` 取得福点/精神点黄经后传入，不需要
  宫头或星历参与周期计算。
- 缺口对照中的“黄道释放”从“缺”变为“部分”，总计数由 7 完整、8 部分、
  10 缺更新为 7 完整、9 部分、9 缺（7/25 完整、16/25 有入口）。尚未
  实现的部分与上述未实现清单一致。

## 来源与边界

- 小年表、L1/L2、211 单位、LB、360 天古典年与 365.2422 天变体，参考
  [Zodiacal Releasing: The Chapters of Fortune and Spirit](https://astrobot.chat/en/library/knowledge/techniques/ancient/zodiacal_releasing)；
  另参考 [Vettius Valens, Anthology Book IV](https://ia803105.us.archive.org/24/items/livingsignsii/Vettius%20Valens%20Book%20IV_text.pdf)
  关于子周期与末段截断的公开文本。本仓库只按公开规则自行编码，不复制
  其代码、数据表、字符串表或资源。
- 起运点使用显式时间与黄经；福点/精神点的计算沿用既有
  `part_of_fortune` 与七赫尔墨斯点 API，不把其他来源的盘面或解释混入
  本结果。
- 年长默认 360 天，这是明确的项目入口口径；若调用方使用 365.2422 天，
  必须显式覆写并在结果中读取实际 `year_days`。
