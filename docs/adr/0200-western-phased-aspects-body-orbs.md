# ADR-0200：西洋星体容许度与入相/出相分析

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：将 `AspectApplication` 提升为公共枚举，新增
  `aspect_application_name`、`OrbCombination`、`PhasedAspectOptions`、
  `PhasedAspect`、`PhasedAspectSet` 与 `phased_aspects`；不修改
  `Chart`、`Chart::aspects`、既有相位表、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`docs/adr/0156-western-secondary-aspects.md`、
  `README.md`、`AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0156](0156-western-secondary-aspects.md) 的显式相位容许度、
  [ADR-0165](0165-western-midpoint-aspects.md) 的统一相位匹配，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 2.1 节“相位”的次级缺口
- 决定：新增独立的星体容许度/入相出相分析；只在五大主相位上按星体
  moiety（默认）或 sum 组合容许度；不把结果写回 `Chart`

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 2.1 节“相位”指出：
现有 `AspectOrbs` 是相位类型全局容许度，`Chart::aspects` 没有入相/出相
字段，也没有按星体配置容许度。部分古典领域（光线传递/收集、光线围攻）
已经在内部按双方当前速度判定入相/出相，但没有面向一般本命相位的公共
结果。

传统公开口径中：

- Lilly 的七政容许度为太阳 15°、月亮 12°、水星 7°、金星 7°、火星 8°、
  木星 9°、土星 9°；
- 两星成相时的传统容许度取双方星体容许度之和的一半，称为 moiety
  （半量）；直接取双方之和是另一种显式组合法；
- 入相/出相由较快的星体正在接近还是离开精确相位判断；精确相位或双方
  速度相同等情形不趋近也不远离。

## 决定

1. 将原本在 `src/western.cpp` 匿名命名空间中的 `AspectApplication`
   （Applying、Separating、Neither）提升到公共头文件，并新增
   `aspect_application_name`（“入相”“出相”“无”，未知为空）。既有内部
   技术继续使用同一枚举，行为不变。
2. 新增 `OrbCombination { Moiety, Sum }`、`PhasedAspectOptions`、
   `PhasedAspect`、`PhasedAspectSet` 与
   `phased_aspects(chart, options = {})`。
3. `PhasedAspectOptions::body_orb_deg` 按 `kBodyOrder` 排列，默认
   `{15, 12, 7, 7, 8, 9, 9, 0, 0, 0}`；前三王默认 0 表示不参与，
   调用方可显式设置正容许度。任一方不大于 0 时该星不参与匹配。
   `combination` 默认 `Moiety`，容许度 = (orb1 + orb2) / 2；`Sum` 时
   容许度 = orb1 + orb2。允许度须有限；求和溢出返回错误。
4. `phased_aspects` 只检查合、六合、刑、拱、冲五个主相位，不读取
   `Chart::aspects`。对每对 `first < second` 的 `kBodyOrder` 星体，
   以该对的容许度按统一最佳匹配规则取最近主相位，结果保存相位类型、
   精确角、黄道间隔、偏差、容许度上限与入相/出相状态；结果按
   `first < second` 排列。
5. 入相/出相使用双方当前视黄经速度与角距误差方向判定：较快的星体
   使误差向零收敛时为 `Applying`，远离时为 `Separating`；精确相位、
   速度相同或方向无法判定时为 `Neither`。不引入速度符号以外的强弱、
   停滞或相位阶段解释。
6. 需要十颗星体齐全、黄经与视黄经速度有限；不要求宫头、黄纬、上升/
   中天、地点或地球定向，不调用星历、不修改 `Chart`，不写入既有相位表、
   盘种、界面或 LAP。错误带 `phased aspects` 上下文。
7. 本轮不实现：按相位类型分别配置容许度、次相位的星体容许度、orb
   等级、现代外行星的默认容许度、入相/出相解释文本、`Chart::aspects`
   字段扩展、应用界面或 LAP；`ChartOptions::aspect_orbs` 与 `Aspect`
   保持原样。

## 依据

- Lilly 七政容许度与“新行星通常按 5° 处理、但传统表只列七政”的说明，
  见 Skyscript 的 [Traditional Orb Tables](https://web.archive.org/web/20051211101611/http://www.skyscript.co.uk/aspectorbs.html)；
- 星体容许度与 moiety（双方之和的一半）的公开说明，见
  [Considerations 关于 orbs 与 moiety 的讨论](http://www.archive.org/download/considerations-21-1/considerations-13-4_text.pdf)；
- 入相/出相按较快星体接近或离开精确相位定义的公开表述，见
  [Astrological aspect](https://en.wikipedia.org/wiki/Astrological_aspect)
  与公开传统占星文本；本仓库同时沿用既有内部判定函数，不另造相位
  方向规则；
- 现有内部入相/出相用法见
  [ADR-0185](0185-western-translation-collection-of-light.md) 与
  [ADR-0191](0191-western-ray-besiegement.md)；本 ADR 不改变这些领域 API；
- 本仓库只按公开规则自行编码，不复制第三方的代码、数据表、字符串表
  或资源。

## 验证

- `qizheng.western` 桩盘核对：
  - 默认 `body_orb_deg` 与 `Moiety` 组合；太阳 15°/月亮 12°时
    moiety 为 13.5°；
  - 太阳 0°、月亮 118°（拱相、误差 2°）在月亮较快/较慢/同速/
    逆行四种速度下得到 Applying/Separating/Neither/Separating；
  - 精确拱相与同速均返回 Neither；应用/出相名称与未知枚举；
  - 太阳 0°、土星 19°：默认 moiety 12°不含，`Sum` 24°含为合相并
    正确判出入相；
  - 太阳/天王星 pair 在零容许度时不参与，显式给天王星 5°后按 moiety
    10°匹配；默认表不包含外行星容许度；
  - 缺星曜、非有限黄经/速度/容许度、非法组合与求和溢出错误；确认不
    依赖宫头、上升/中天与黄纬。
- `qizheng.chart_jpl` 用真实 DE440s 本命盘核对默认表、moiety 容许度、
  仅七古典参与、相位配对顺序与入相/出相重算结果；
- 不调用星历、不改变 `Chart` 或既有点相位；三套构建零警告、CTest
  （18/18、19/19、19/19）与全部 29 条 LAP 通过，本地 Markdown 链接
  无缺失，应用界面与截图未改动。
