# ADR-0167：西洋尊贵评分与宫神星

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `DignityScore`、`DignityScoreSet`、
  `dignity_scores`、`SyzygyKind`、`PrenatalSyzygy`、`prenatal_syzygy`、
  `AlmutenPlaceKind`、`AlmutenPlace`、`AlmutenFigurisSet` 与
  `almuten_figuris`；实现 Lilly 尊贵评分、出生前朔望搜索，以及太阳、
  月亮、上升、福点、出生前朔望五处的宫神星；不修改 `Chart`、既有
  相位表、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入新星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0163](0163-western-essential-dignities.md)（尊贵基础）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“古典尊贵/宫神星/古典
  参数”条目
- 决定：先交付可独立单测的 Lilly 评分与宫神星核心；出生前朔望使用
  月亮黄经；不加入偶然尊贵、宫位/日时主星与中天宫神星

## 背景

William Lilly 在《Christian Astrology》（1659）中给出古典尊贵的计分：
庙 5、旺 4、三分 3、界 2、十度 1，失势为负分，其中陷 -5、弱 -4；
若一颗行星既无尊贵也无失势则为游走（peregrine），再计 -5。多项尊贵
或失势同时成立时相加。该评分把既有的五项尊贵标志转换成可比较的数值，
是宫神星的基础。

宫神星（Almuten Figuris）是整张本命盘中总分最高的行星。公开传统方法
通常把太阳、月亮、上升、福点与出生前朔望五个位置作为敏感点，分别对
七古典行星评分后再合计。升交点、宫头、宫位、日主/时主、偶然尊贵与
其他加重规则在不同流派与实现中差异较大，本 ADR 不把这些次要权重混入
核心结果。

出生前朔望是出生前最近一次太阳—月亮合（新月）或冲（满月）。它的
度数在不同说明中有取太阳度或月亮度的差异；本项目采用月亮在朔望时的
黄经，因为这是本轮所依据的公开手工计算口径。目标时刻恰为朔望时按
包含目标时刻处理；搜索窗口为向前 16 天，大于半个会合月。

## 决定

1. 新增 `DignityScore`、`DignityScoreSet` 与 `dignity_scores`。
   `DignityScore` 保存行星、总分与 `peregrine`；`DignityScoreSet` 保存
   昼夜、实际使用的 `DignityOptions` 与七行星结果。权重固定为庙 +5、
   旺 +4、三分 +3、界 +2、十度 +1、陷 -5、弱 -4、游走 -5；多项同时
   成立时相加；只有既无正向尊贵也无陷/弱时才记游走。
2. 三分沿用 `DignityOptions` 的体系、昼夜主星与
   `count_participating_triplicity`。本项目把多罗修斯参与主星作为一次
   三分尊贵计 +3，不另设 1 分权重；`DignityOptions` 的托勒密体系与
   埃及/托勒密界选择继续原样生效。
3. 新增 `SyzygyKind`、`PrenatalSyzygy` 与 `prenatal_syzygy`。函数从目标
   时刻向前以 0.25 天步长最多搜索 16 天，以月亮与太阳视地心黄经差的
   `sin` 零点定位合/冲；返回类型、合成/冲的 TDB 时刻，以及该时刻的
   太阳与月亮黄经。需要 provider 成功且日月黄经有限；目标时刻非有限、
   provider 失败或 16 天内无朔望时返回错误。本函数不写入 `Chart`，不
   引入新的星历数据。
4. 新增 `AlmutenPlaceKind`、`AlmutenPlace`、`AlmutenFigurisSet` 与
   `almuten_figuris`。五处按太阳、月亮、上升、福点、出生前朔望排序；
   其中福点按既有 `part_of_fortune` 的昼夜公式求得，朔望评分度数取
   `PrenatalSyzygy::moon_longitude_deg`。每处按与 `DignityScore` 相同的
   评分得到七行星分数，`almutens` 为该处并列最高者；`totals` 为五处
   合计，`almutens` 为总分并列最高者。并列时全部按
   `ClassicalRuler` 枚举顺序返回。
5. 输入要求：太阳、月亮、上升点、地球定向、真黄赤交角与地点有效；
   出生前朔望通过 provider 按 `chart.request.jd_tdb` 搜索。不要求宫头、
   上升/中天以外的角点、其他五颗古典行星的位置或宫位表；不读取
   `Chart::aspects`。非法 `DignityOptions`、缺日月、非有限输入、
   provider 失败或无朔望时返回错误。不修改 `Chart`、既有相位表、盘种、
   界面或 LAP。
6. 本 ADR 不实现：偶然尊贵、宫位得分、日主/时主、行星时、中天宫神星、
   宫神星的中世纪加重规则、宫神星之外的 hyleg 取法、接纳/评分联动、
   特殊度、夹宫、光线围攻/传递、定位星链、界面显示、搜索或 LAP。
7. 测试：
   - 桩 provider 核对出生前新月、满月、生日恰为满月、16 天内无朔望、
     慢速无朔望、provider 失败与非有限目标；真实 DE440s 核对返回的
     太阳/月亮黄经与 provider 复算一致，且合/冲类型与夹角一致；
   - 桩盘在日生/夜生、参与主星开关下核对七曜评分、游走与失势；
   - 桩盘核对宫神星五处位置、七行星分数、每处并列最高者、五处合计
     与总分并列最高者，并确认清空宫头不影响结果；
   - 错误路径覆盖非法尊贵选项、缺日月、非有限日/月/上升/太阳黄纬、
     provider 失败与无朔望；
   - 真实 DE440s 用 `classical_dignities` 标志独立重算 `dignity_scores`，
     核对宫神星五处、每处赢家、合计与总分赢家。
8. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 后果

- 领域层现在可以在不要求宫头的条件下得到七古典行星的 Lilly 评分，并在
  provider 可用时得到完整宫神星；朔望搜索是可单独复用的领域 API。
- 缺口表中的“古典尊贵/宫神星/古典参数”仍为“部分”：尊贵、接纳、
  评分与宫神星已交付，但特殊度、夹宫、光线围攻/传递、定位星链与更细
  的宫神星变体仍未实现；本轮不改变 25 域总体计数。

## 来源与边界

- William Lilly, *Christian Astrology* (1659)，公开转录见
  <https://en.wikisource.org/wiki/Christian_Astrology>；本仓库只按公开
  传统规则自行编码，不复制该书的表格、字符串或任何软件的代码、数据表、
  资源。
- 宫神星五处及出生前朔望取月亮黄经的手工说明参考
  [How to Calculate the Almuten Figuris by Hand](https://traditional-astrology.com/blog/calculate-almuten-figuris.html)；
  不同传统使用太阳度、宫位、日主/时主或偶然加权的差异，参考
  [Almuten figuris: five places and dignity points](https://www.sidusvita.com/almuten)
  中对不同手法的说明。本项目只采用本 ADR 列出的五处与固定基础权重，
  不把这些变体写成唯一做法。
- 尊贵分类、三分与界的选择沿用
  [ADR-0163](0163-western-essential-dignities.md)；福点沿用既有
  `part_of_fortune`；不新增星历、依赖、数据文件或第三方数据。

## 后续

- `dignity_scores` 仍只给出必然尊贵分；必然分、同类型庙/旺互容分与
  偶然分的合计由 [ADR-0225](0225-western-dignity-totals.md) 的
  `dignity_totals` 提供。`almuten_figuris` 仍只按必然分计算，
  不联动互容或偶然尊贵。
- 任意黄经、中天与十二宫宫头的宫神星由
  [ADR-0226](0226-western-degree-and-house-almutens.md) 的
  `almuten_of_degree`、`midheaven_almuten` 与 `house_almutens` 扩展；
  复用同一必然尊贵权重，不改变本 ADR 的五处 `almuten_figuris` 结果。
