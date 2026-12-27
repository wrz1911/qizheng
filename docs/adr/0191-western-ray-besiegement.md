# ADR-0191：西洋光线围攻（Ray Besiegement）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增 `RayBesiegementOptions`、
  `RayBesiegement` 与 `ray_besiegements`；只使用七古典行星黄经与视黄经
  速度；火星、土星为凶星，目标为其余五颗；按 Sahl 口径要求目标从一颗
  凶星以合/刑/冲分离并向另一颗凶星以合/刑/冲入相；不修改 `Chart`、
  既有相位表、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0187](0187-western-besiegement.md)、
  [ADR-0185](0185-western-translation-collection-of-light.md)、
  [ADR-0156](0156-western-secondary-aspects.md)；不引入星历、依赖、
  数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0187](0187-western-besiegement.md)（身体夹宫）、
  [ADR-0185](0185-western-translation-collection-of-light.md)（入相/
  出相与当前容许度口径）、[ADR-0163](0163-western-essential-dignities.md)
  （七古典行星）与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 18 域
  “古典尊贵/宫神星/古典参数”
- 决定：实现 Sahl 口径的“光线围攻”——目标从一颗凶星以合/刑/冲分离、
  并向另一颗凶星以合/刑/冲入相，两者均须当前在容许度内；不混入其他
  围攻口径，也不修改身体夹宫 API

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 18 域仍列“光线围攻”。
身体夹宫已由 [ADR-0187](0187-western-besiegement.md) 实现；其边界明确
不包含相位/光线围攻。

传统占星对 besieged 与“光线围攻”有几种不同表述：

- Lilly 只以“位于两颗凶星身体之间”定义夹宫；
- Bonatus 描述为行星从一颗凶星分离、并向另一颗凶星入相；Skyscript 的
  “Besieged”词条指出通常也接受以相位（by aspect）构成围攻；
- Sahl ibn Bishr 的表述为：行星从一颗凶星分离，并以合、刑或冲向另一颗
  凶星入相，即为 besieged。公开整理指出，传统上多只把硬相位（合、刑、
  冲）计入光线围攻；
- Porphyry 口径为两颗凶星分别向目标前/后的度数投射相位并受距离限制；
  al-Biruni 的一种表述使用前/后六合或刑；还有以星座相邻、吉星围合、
  吉星/太阳解围、第三方介入光线以及接收减害等分支。

这些版本的相位集合、距离限制与是否检查分离/入相并不统一。本库已有
七古典行星黄经与视黄经速度、严格相位匹配与 `aspect_application`
（见 [ADR-0185](0185-western-translation-collection-of-light.md)），
因此选择 Sahl 的“分离—入相 + 硬相位”作为光线围攻的独立入口，并把
其余分支写成显式边界，避免混合成不可解释的默认行为。

## 决定

1. 新增 `RayBesiegementOptions`：`conjunction_deg`（默认 8°）、
   `square_deg`（默认 7°）与 `opposition_deg`（默认 8°）；三者须有限且
   非负，默认值与 `AspectOrbs` 同名默认值一致。六合、拱与其他次相位
   不参与本函数。
2. 新增 `RayBesiegement`：`target`、`separating_from`（目标已与其分离
   的凶星）、`applying_to`（目标正向其入相的凶星）、
   `separating_aspect`、`applying_aspect`、`separating_orb_deg` 与
   `applying_orb_deg`；两个 orb 为对应实际角距与精确角的绝对差。
3. 新增 `ray_besiegements(chart, options)`：
   - 只以火星、土星为凶星，目标为其余五颗（日、月、水、金、木）；
   - 对每个目标与每颗凶星，在合、刑、冲中取角距误差最小且不超过对应
     选项容许度的一项作为当前相位；
   - 入相/出相由目标与凶星当前视黄经速度及角距误差方向判定，口径同
     `translations_of_light`：误差为 0 或相对速度为 0 时两者都不算；
   - 目标与火星正在分离且与土星正在入相，或与土星正在分离且与火星
     正在入相时，报告一条结果；两对关系都必须匹配到硬相位且在容许度内；
   - 不要求目标位于两颗凶星黄经之间，不要求同星座，不按分离/入相
     时间点做历史或未来搜索。
4. 结果按 `target` 的 `Body` 枚举序排列，每个目标最多一条（同一对
   目标—凶星只取一个最佳硬相位与一个方向）。不判断提问象征星、宫主、
   宫位、救应/介入、接收、偶然尊贵或其他条件。
5. 只读取 `Chart::bodies` 中七古典行星的黄经与视黄经速度；不读取
   `Chart::aspects`、外行星、交点、虚点、宫头、角度、地点或地球定向，
   不调用星历，不修改 `Chart`。
6. 选项容许度非有限或为负、七古典黄经或速度非有限、缺少七古典之一时
   返回错误；错误带 `ray besiegements` 上下文。
7. 不实现：身体夹宫（由 `besiegements` 提供）、吉星围合、Porphyry 或
   al-Biruni 的光线口径、同星座/星座相邻口径、六合/拱相或可选次相位
   参与、救应/介入/接收/偶然尊贵、历史/未来搜索、解释文本、盘面或
   LAP。

## 边界

- “硬相位”仅指合、刑、冲，是本 ADR 采用的 Sahl 口径；不同作者对是否
  计入六合/拱相及如何处理星座/度数限制有差异。本函数不声称覆盖所有
  历史版本，也不通过 `Chart::aspects` 复用既有相位表。
- `separating_from`/`applying_to` 表示当前速度下的方向，不是黄经位置上的
  `behind`/`ahead`；两者可能与身体夹宫的 behind/ahead 不一致。
- 目标与某颗凶星恰成精确相位（误差 0）或相对速度为 0 时，该对关系
  不报告；因此即使双方位置在容许度内也不构成结果。
- 身体夹宫仍使用 `BesiegementOptions::orb_deg` 与黄经几何，不受本 ADR
  影响；本函数也不使用 12° 这一身体围攻默认容差。

## 验证

1. 桩盘方相：金星 10°（+1°/天）、火星 96°、土星 284° 时，金星从火星
   以刑相分离（orb 4°）并向土星以刑相入相（orb 4°）；交换火星/土星
   位置得到相反方向；合相（火星 6°、土星 14°）与冲相（火星 186°、
   土星 194°）同样验证。
2. 六合与拱相不参与（火星 66°、126° 时均不报告）；精确相位与零相对
   速度均不报告；自定义 `square_deg` 3° 时无结果、4° 时命中。
3. 多目标按 `target` 枚举序（月亮、金星）；把外行星黄经/黄纬/速度、
   宫头、角度与 `Chart::aspects` 设为 NaN 后结果不变；负/非有限容许度、
   非有限黄经/速度、缺古典行星返回错误。
4. 真实 DE440s（TDB 2461001.5）：独立枚举硬相位与入相/出相并逐项比较；
   该夹具至少包含一条事件。
5. 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
   本地 Markdown 链接与 `git diff --check` 通过。

## 来源

- 围攻定义、Bonatus 的“从一颗凶星分离并向另一颗入相”说明与以相位
  构成围攻的常见接受度参考
  [Skyscript Glossary: Besieged](https://www.skyscript.co.uk/glossary/besiegement-1/)；
- Sahl ibn Bishr 的“从一颗凶星分离并以合、刑或冲向另一颗入相即为
  besieged”及硬相位口径的公开整理参考
  [Şira Nur Uysal: Besiegement in Classical Sources](https://sirauysal.com/en/blog/besiegement-classical-sources)
  （其引 Sahl ibn Bishr, *Introduction* 与 *Fifty Judgments*,
  B. Dykes 译本）；其他历史分支（Porphyry、al-Biruni、星座相邻、救应/
  介入等）另参考
  [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)；
- 本仓库只按公开描述自行实现黄经/速度判断与硬相位匹配，不复制其代码、
  数据表、字符串表或资源；8°/7°/8° 是项目 `AspectOrbs` 默认值，不是
  传统统一常数。

## 后续
- 与身体夹宫同几何的吉星（金星、木星）围合由
  [ADR-0230](0230-western-benefic-besiegement.md) 的
  `benefic_besiegements` 提供；本 ADR 的 `ray_besiegements` 与 Sahl
  口径不变。
- 星座层面的 al-Biruni 围合由
  [ADR-0233](0233-western-al-biruni-besiegement.md) 的
  `al_biruni_besiegements` 提供；本 ADR 的 Sahl 光线围攻不变。
- al-Biruni 的光线围困（前后各一颗夹持星以同一六合或刑成相）由
  [ADR-0234](0234-western-al-biruni-ray-besiegement.md) 的
  `al_biruni_ray_besiegements` 提供；本 ADR 的 Sahl 光线围攻不变。
