# ADR-0156：西洋次相位与可选容许度

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：`AspectKind` 追加六种次相位；`AspectOrbs`
  追加六个默认空的 `std::optional<double>`；本命、流年/返照、关系、组合、
  太阳弧与三类精确相位搜索支持通过容许度显式启用次相位；默认行为、
  应用界面、LAP 与截图不变；三套构建、CTest 与既有 29 条 LAP 通过
- 后续扩展：[ADR-0200](0200-western-phased-aspects-body-orbs.md) 增加
  独立的星体容许度与入相/出相分析；本 ADR 的 `AspectOrbs` 与
  `Chart::aspects` 仍保持原样
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`app/src/western_page.cpp`（仅补 switch 的
  `default` 分支）、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不改 `ChartOptions`/`TransitOptions` 等的
  默认主相位值，不改应用输入面板、盘面筛选、CLI、LAP 命令或截图
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md) 的西洋相位
  范围、既有显式 `AspectOrbs` 接口，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 中“相位/容许度”条目
- 决定：相位角只取公开定义的几何角；不复制任何软件的相位表、容许度表、
  代码或名称表；容许度始终由调用方显式提供，不增加隐藏默认偏好

## 背景

现有领域只识别五种主相位（0°、60°、90°、120°、180°），容许度由
`AspectOrbs` 的五个 `double` 字段提供。第三方功能对照把“扩到 11 种
相位”列为 P0 缺口；本轮在保持既有调用方与默认显示不变的前提下，
把六种常用次相位加入领域，并把“是否启用”做成显式选项。

公开资料给出六种次相位的精确角：半六合 30°、半刑 45°、五分相 72°、
补八分相 135°、补五分相 144°、梅花相 150°。公开资料对各自容许度没有
统一规定，且不同传统、不同星体与不同盘种的口径不同；因此本项目不为
次相位设置默认容许度，也不引入按星体或按盘种的预设表。

## 决定

1. `AspectKind` 保留原有五个枚举值及其顺序，在末尾追加
   `SemiSextile`、`SemiSquare`、`Quintile`、`Sesquiquadrate`、
   `Biquintile`、`Quincunx`；`aspect_name` 对应返回“半六合”“半刑”
   “五分相”“补八分相”“补五分相”“梅花相”，未知枚举值仍返回空。
2. `AspectOrbs` 保留原有五个 `double` 字段与默认值（合 8°、六合 6°、
   刑 7°、拱 7°、冲 8°），新增六个
   `std::optional<double>`：`semi_sextile_deg`、`semi_square_deg`、
   `quintile_deg`、`sesquiquadrate_deg`、`biquintile_deg`、
   `quincunx_deg`，默认均为空。主相位始终参与匹配；次相位仅当对应
   可选值存在时参与。规定：可选值必须有限且非负，`0°` 表示启用并只在
   精确命中时匹配；空值表示不启用；非法值在入口统一报错。
3. 匹配规则保持不变：对每对星曜检查所有已启用相位，取实际角距与精确角
   之差最小且不超过该相位容许度者；边界相等保留。相位表按主相位在前、
   次相位在后的固定顺序扫描，误差完全相同时保留先出现的主相位。
4. `build_chart`、流年/返照、太阳弧、关系、组合及返照后的相位都由同一
   `AspectOrbs` 驱动，因此只要调用方为次相位赋值，它们就会出现在各自的
   `aspects` 中；默认 `AspectOrbs` 下结果与旧版逐条一致。
5. 三类精确相位搜索（`find_transit_aspects`、`find_progression_aspects`、
   `find_solar_arc_aspects`）的选项各自追加 `AspectOrbs aspect_orbs`，
   默认空值仍只搜索主相位。搜索为每个已启用相位生成目标黄经：0°、180°
   各一个，其余角度各两个带符号目标；它仍是“精确命中时刻”搜索，容许度
   只决定相位是否加入搜索，不用作筛选窗口或截断阈值，`orb_deg` 仍是根
   求解残差。流年、推运与太阳弧搜索在入口校验该字段并原样传给下层；
   推运与太阳弧分别用各自的相位/时间选项构造内层搜索。
6. 应用层不改输入面板、显式选项、LAP、相位筛选分组、盘面绘制或文案。
   为避免新增枚举触发严格构建的 `-Wswitch`，仅在
   `aspect_color` 的 switch 末尾加 `default: break;`。界面仍只使用默认
   主相位；如果未来调用方把次相位传入现有视图，Hard/Soft 分类暂只识别
   主相位，其余会落在“全部”组，届时再随界面一起设计。
7. 不引入新星历、依赖、数据表或资源；不改七政四余部分；不改变
   `ChartOptions` 等默认宫制、默认主相位容许度或既有错误策略。

## 兼容性

- 枚举值只追加在末尾，旧二进制/调用方使用的前五个值不变；新增相位默认
  不启用，因此旧测试与旧默认输出不变。
- `AspectOrbs` 的六个新字段追加在末尾，原有五个字段的默认值和读取方式
  不变；位置初始化时未给出的新字段得到空值。
- 三个搜索选项的新字段追加在末尾，未显式提供的调用方得到默认主相位搜索
  行为；位置初始化仍可只给出原有字段。
- 现有应用视图、LAP 状态和截图不因本轮发生变化；本轮不新增 LAP 场景。

## 验证

- 默认桩盘仍恰好得到原有 6 条主相位；将六个可选容许度全设为 2° 后得到
  14 条，新增 8 条次相位，逐条核对双方、类型、精确角、实际角距与残差。
- 对六种次相位逐一用隔离桩测试：其余星体同在 0°、主相位容许度为 0°，
  目标星体放在各精确角，核对每种得到 9 条对应相位且太阳→太阴记录正确；
  同时核对 11 个中文名与六个可选字段的负值错误。
- 流年精确搜索默认返回 4 条；半六合启用后 30 天内增加到 8 条，逐条核对
  4 条半六合的时间、本命星体与残差。推运与太阳弧搜索默认各 1 条，启用
  半六合后各 2 条（半六合与六合同刻）；三类搜索的负可选容许度都报错。
- 三套构建（含 `-Wall -Wextra -Wpedantic` 严格警告构建）零警告；CTest
  （18/18、19/19、19/19）通过；既有 29 条真实 LAP 全部通过；界面与截图
  不变。Markdown 链接与 `git diff --check` 通过。

## 参考

- [Astrological aspect](https://en.wikipedia.org/wiki/Astrological_aspect)
  与 [Western astrology](https://en.wikipedia.org/wiki/Western_astrology)
  （次相位名称与角度、容许度的传统差异；仅作公开定义参考）；
- George Wharton, *The Works of that Late Most Excellent Philosopher and
  Astronomer, Sir George Wharton, Bar.*（1683），
  [EEBO 全文](https://quod.lib.umich.edu/e/eebo/A65576.0001.001/1:5.17?print=1;rgn=div2;vid=49861;view=fulltext)
  的“行星相位”章（历史上的五分相、补五分相、补八分相角度）；
- [ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [docs/WESTERN.md](../WESTERN.md)、
  [docs/THIRD-PARTY-GAP.md](../THIRD-PARTY-GAP.md)；
- [western.hpp](../../include/qizheng/western.hpp)、
  [western.cpp](../../src/western.cpp)、
  [western_test.cpp](../../tests/western_test.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)。

## 后续

- 本轮不含入相/出相、按星体或相位组合的容许度、按盘种覆写的预设表、
  次相位的界面选项/分组/截图；
- 应用与 LAP 接入次相位时需同步设计启用方式、显示分组与回归截图；
- 其余宫制、交点/虚点等仍在长期目标中，本轮不改变其范围。
