# ADR-0178：西洋黄道释放 L3/L4 递归周期

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：扩展 `zodiacal_releasing`，使 `max_level`
  支持 1..4；L2/L3/L4 按同一规则递归生成子周期、LB 标记与末段截断；
  默认 `max_level` 仍为 2，既有 L1/L2 输出不变；不修改 `Chart`、
  相位表、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0169](0169-western-zodiacal-releasing.md)；不引入
  星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0169](0169-western-zodiacal-releasing.md)（黄道释放基础）
  与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 14 域“黄道释放”
- 决定：只在既有显式起运接口上扩展 L3/L4 递归；每一层沿用同一小年表、
  十二星座顺序、211 单位满圈后的 LB 跳转和末段截断；不把峰值/角宫、
  Fortune/Spirit 自动起运或同宫前移混入本函数

> 后续扩展：[ADR-0179](0179-western-zodiacal-releasing-lot-start.md)
> 增加福点/精神点自动起运与精神点同宫前移；
> [ADR-0180](0180-western-zodiacal-releasing-peak-flags.md) 增加福点
> 锚点的峰值/角宫标记。

## 背景

黄道释放的基础实现（ADR-0169）已支持显式起运时间/黄经下的 L1 与 L2，
并把 L3/L4、峰值、Fortune/Spirit 自动起运与同宫前移列为未实现项。
公开规则把释放按层级细分：L1 以年计、L2 以月计、L3 以日计、L4 更细；
每一层从父周期所在星座起按黄道顺序排列，子周期长度为该星座小年数乘以
该层单位。若父周期在走完十二星座后还有剩余时间，则跳到父星座的对宫继续，
跳转后的第一个子周期是 loosing of the bond（LB）；短父周期的末段子周期
在父周期终点截断。

本仓库的 `ZodiacalReleasingPeriod` 已经用递归的 `children` 保存子周期，
`level` 与 `is_loosing_of_the_bond` 也是逐周期字段。因此 L3/L4 主要是把
原先专门展开 L2 的实现改成按层级递归，同时保持默认层级和既有 L1/L2
的数值结果不变。峰值/角宫还需要福点锚点，自动起运还需要宫头/福点/精神点，
它们与本次递归扩展相互独立，留待后续决定。

## 决定

1. `ZodiacalReleasingOptions::max_level` 支持 1..4，默认仍为 2；
   `max_level` 不在 1..4 时返回错误。`ZodiacalReleasingPeriod` 的
   `is_loosing_of_the_bond` 可出现在 L2、L3 或 L4，L1 恒为 false。
2. 递归规则：
   - 第 1 层单位长度为 `year_days`，第 2/3/4 层依次为
     `year_days / 12`、`year_days / 144`、`year_days / 1728`；
   - 每个周期若未达到 `max_level`，其子周期从自身星座起按黄道顺序生成，
     子周期长度为该星座小年数乘下一层单位；
   - 走完十二星座后若仍有剩余，跳到父星座（即该周期的星座）的对宫继续，
     跳转后的第一个子周期标记 `is_loosing_of_the_bond`；其余为假；
   - 每个子周期的终点都截断到父周期终点，最高层或分析终点处不再生成
     更深子周期；L1 不产生 LB；
   - 每个父周期至多触发一次 LB：父周期长度最多为其子单位的
     `30 × 12 = 360` 倍，而一个十二星座子周期为 211 个单位；走完一圈后
     剩余最多 149 个单位，小于第二圈的 211 个单位。
3. 不改变 L1 从起运黄经所在星座起算、按 `span_years` 截断、默认
   360 天古典年以及可自定义 `year_days` 的既有语义；`max_level=2`
   的调用结果与 ADR-0169 完全一致，调用方显式请求 3 或 4 时才生成更深层。
4. 不实现峰值/角宫标记、Fortune/Spirit 或任意点自动起运、福点与精神点
   同宫时精神点前移、其他小年表、起运前后的宫位/相位/尊贵判断、解释
   文本、盘面、搜索或 LAP。
5. 测试：
   - 桩测试以处女 20 年、默认 360 天年为例：水瓶 L2 应有 21 个 L3
     子周期；首个 L3 水瓶 75 天并含 21 个 L4 子周期；L3 的 LB 在
     527.5 天后跳到狮子，末个 L3 白羊被截断到 L2 终点；L4 首个水瓶
     子周期为 6.25 天，L4 的 LB 在 211 个 L4 单位后跳到狮子，末个
     L4 白羊被截断到首个 L3 的 75 天终点；`max_level=3` 不生成 L4；
     `max_level=5` 返回错误；
   - 真实 DE440s 以本命福点为显式起运黄经，请求 `max_level=4`，核对
     四层嵌套、L4 为叶子，并核对 L1/L2 的星座与边界与默认调用一致。
6. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源与边界

层级 1..4 与“每层从父星座起、周期按小年数继续细分”的公开说明参考
[Zodiacal Releasing (Aphesis) 文档](https://github.com/g-battaglia/kerykeion/blob/b81527d689991f806f8ea991364b7c3fed4c4c41/site/docs/zodiacal_releasing_factory.md)；
小年表、L1/L2、211 单位、LB、360 天古典年与末段截断沿用 ADR-0169 的
公开来源与项目既有口径。本仓库只按公开规则自行实现递归，不复制上述
项目的代码、数据表、字符串表或资源；结果仅表示周期树，不是完整黄道
释放判断或解释。
