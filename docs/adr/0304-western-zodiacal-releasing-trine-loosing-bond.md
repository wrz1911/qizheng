# ADR-0304：黄道释放 LB 的“向三角宫位”跳转变体

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增
  `ZodiacalReleasingLoosingBond`（`Opposite`/`Trine`）与
  `zodiacal_releasing_loosing_bond_name`；`ZodiacalReleasingOptions`
  追加 `loosing_bond`（默认 `Opposite`，既有行为），
  `ZodiacalReleasingSet` 追加 `loosing_bond` 回显；`zodiacal_releasing`
  在子周期走完十二星座后按选项跳到父星座对宫或本仓库自定的三角宫位
  （父星座起第四宫，+4 星座）；不修改 `Chart`、既有默认结果、星历、
  盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0169](0169-western-zodiacal-releasing.md) 的年度释放与 LB
  定义、[ADR-0178](0178-western-zodiacal-releasing-deeper-levels.md) 的
  L2..L4 逐层 LB，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 14 域“其他同宫变体与其他变体未实现”
- 决定：以显式选项提供第二种 LB 跳转目标：`Trine` 时子周期走完十二星座
  后跳到父星座起第四宫（+4 星座）继续按黄道顺序；默认 `Opposite` 仍跳
  对宫（+6 星座），输出与既有版本一致；公开来源只写“向三角宫位”而未
  指明两个三角宫位中取哪一个，本仓库固定取顺行方向的下一个三角宫位

## 背景

黄道释放（Zodiacal Releasing）的每个子周期从父星座起按黄道顺序展开；
当父周期长于 211 个该层子单位时，走完十二星座后需要“解结”（LB,
loosing of the bond）跳到新起点继续。本仓库自 ADR-0169 起按默认口径跳
到父星座**对宫**（+6 星座），并在 ADR-0178 把 LB 推广到 L2..L4。

公开来源（Vettius Valens《Anthology》IV.4，Riley 译本）记载：

> Some astrologers allot the remaining chronocratorships beginning with
> the sign in trine [rather than opposition], but this does not seem
> scientific to me.

缺口清单第 14 域也把“其他同宫变体与其他变体”列为未实现。为在保持既有
默认行为不变的前提下覆盖这一公开变体，本轮以显式选项加入“向三角宫位”
LB。Valens 文本只说“向三角宫位”，未说明两个三角宫位取哪一个；本仓库
按顺行方向固定取父星座起第四宫（+4 星座），并在接口与文档中注明这是
本仓库的口径，不声称是唯一历史做法。

## 决定

1. 新增枚举：
   - `ZodiacalReleasingLoosingBond::Opposite`：默认，既有行为；子周期
     走完十二星座后跳到父星座起第六宫（对宫）并继续按黄道顺序；
   - `ZodiacalReleasingLoosingBond::Trine`：子周期走完十二星座后跳到
     父星座起第四宫（+4 星座）并继续按黄道顺序。
2. 新增 `zodiacal_releasing_loosing_bond_name`，返回“对宫”“三角宫位”；
   未知枚举值为空。
3. `ZodiacalReleasingOptions` 末尾追加 `loosing_bond`，默认
   `Opposite`；`ZodiacalReleasingSet` 末尾记录实际采用的
   `loosing_bond`。非法枚举值返回
   `zodiacal releasing loosing_bond is invalid`。
4. 实现只改变子周期满十二星座后的起点：`Opposite` 仍为 `+6`，
   `Trine` 为 `+4`；`is_loosing_of_the_bond` 仍只标记跳转后的第一个
   子周期；L1 仍不产生 LB；每个父周期至多一次 LB 的既有结构不变。
5. `zodiacal_releasing_from_chart` 与
   `zodiacal_releasing_from_chart_longitude` 通过既有 `zodiacal_releasing`
   自动继承该选项，并回显所采用的 `loosing_bond`；不新增独立接口。
6. 默认 `Opposite` 下所有既有结果、顺序与数值不变。

## 测试

`tests/western_test.cpp`（`qizheng.western`）在既有黄道释放测试块中新增：
以 `kStartJd = 2451545.0`、起运黄经 150°（处女）、跨度 20 年、`year_days
= 360`、`max_level = 4` 对比默认与 `Trine`：

- 默认结果 `loosing_bond == Opposite`，L1 的 L2 子周期数仍为 15，
  L2[12] 为双鱼（处女对宫），再往后的 L2[5]（水瓶）之 L3[12] 为狮子；
- `Trine` 结果 `loosing_bond == Trine`，L1 的 L2 子周期数为 14（雷同的
  父长度下跳转后可用子周期更少），L2[12] 为摩羯（处女起第四宫）、标记
  `is_loosing_of_the_bond`，L2[13] 为截断的水瓶；其 L2[5] 之 L3[12] 为
  双子、L3[11] 为摩羯、L3[13] 为巨蟹；
- 名称函数返回“对宫”“三角宫位”，未知枚举为空；
- 非法 `loosing_bond` 枚举返回错误；
- 既有黄道释放与其余测试全部继续通过。

## 后果

- 黄道释放领域在默认的“向对宫 LB”之外，新增显式可选的“向三角宫位 LB”；
  默认输出不变，按盘起运入口自动继承。
- 仍未实现：其他 LB 细化（如把日度按三角分配）、其他同宫变体、
  其他小年表或年制换算、页面或 LAP。
- 三角宫位固定取 +4 星座属于本仓库自定口径；若未来获得更明确的公开
  依据，可再调整或追加枚举。

## 来源与边界

年度释放、LB 与 L2..L4 结构沿用 [ADR-0169](0169-western-zodiacal-releasing.md)
与 [ADR-0178](0178-western-zodiacal-releasing-deeper-levels.md)；
Valens《Anthology》IV.4 关于“some astrologers ... sign in trine”的
记载参见公开的
[Hellenistic timing techniques](https://raw.githubusercontent.com/zodiacs-org/engine/main/docs/timing-hellenistic.md)
整理；本仓库只按该公开文字自行实现跳转规则，不复制第三方代码、数据表
或字符串。
