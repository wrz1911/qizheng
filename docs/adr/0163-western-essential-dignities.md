# ADR-0163：西洋古典尊贵（Essential Dignities）领域

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `ClassicalRuler`、`TriplicitySystem`、
  `TermSystem`、`DignityOptions`、`TriplicityRulers`、`ClassicalDignity`、
  `ClassicalDignitySet`、`classical_dignities` 与 `classical_ruler_name`；
  实现七曜的庙、旺、三分、界、十度与陷、弱；不修改 `Chart`、相位、应用
  界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0064](0064-western-part-of-fortune.md)（昼/夜几何判定）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“古典尊贵/宫神星/古典
  参数”条目
- 决定：先交付可单测的五项尊贵与两项失势核心，显式选择三分体系与界体系；
  不把评分、宫神星、接纳、映点、赤纬、特殊度等后天判断混入本 ADR

> 后续扩展：[ADR-0190](0190-western-special-degrees.md) 增加 Lilly 古典
> 特殊度数（陷度/慢病/增福）；本 ADR 的五项尊贵与两项失势语义不变。

## 背景

缺口对照把“古典尊贵/宫神星/古典参数”列为缺失，其中尊贵只实现了七政
四余的庙旺表，西方古典占星尚无对应领域。公开传统把五项尊贵定义为庙
（domicile）、旺（exaltation）、三分（triplicity）、界（terms/bounds）与
十度（face），并另列陷（detriment）与弱（fall）两项失势。现代行星的
守护关系、评分权重、宫神星、接纳、映点、赤纬等属于额外规则或另一层
判断，不能在不说明口径的情况下混入基础尊贵。

公开资料存在需要显式选择的差异：

- 三分主星有至少两套常用体系。多罗修斯体系为每组三分列出昼、夜、
  参与三位主星；托勒密体系只列昼、夜两位主星，并按 Lilly 所述，水象
  三分在昼、夜均由火星主宰。
- 界有埃及界与托勒密界两套表。两套表都是每星座分五段，且只由水、金、
  火、木、土五星主宰。埃及界按《Tetrabiblos》传世度数合计（土星 57、
  木星 79、火星 66、金星 82、水星 76）核对；公开整理中偶见天蝎与射手
  的异文，本 ADR 采用上述合计一致的版本。托勒密界采用 Oxford 星盘
  术语页列出的托勒密表。
- 三分主星是否把参与主星计入尊严，传统与后世实践并不一致。Lilly 以
  昼夜决定实际三分主星，并在水象例外中说明火星昼夜皆主；参与主星
  是否加分需要显式策略。
- 十度采用迦勒底秩序，从白羊座第一十度的火星开始循环；另有按三分
  主星分配十度的变体，本 ADR 不采用。
- 旺、陷、弱在传统表中通常按星座判定，旺的精确度数并不改变“在旺”
  这一事实；本 ADR 采用整星座口径。

本项目已有 `part_of_fortune` 使用的太阳几何高度昼夜判定，可直接复用，
不需要新的星历或观测数据。

## 决定

1. 新增 `ClassicalRuler`（太阳、月亮、水星、金星、火星、木星、土星）、
   `TriplicitySystem`（`Dorothean` / `Ptolemaic`）、`TermSystem`
   （`Egyptian` / `Ptolemaic`）、`DignityOptions`、`TriplicityRulers`、
   `ClassicalDignity`、`ClassicalDignitySet`、`classical_dignities` 与
   `classical_ruler_name`。结果中的 `bodies` 固定按日、月、水、金、火、
   木、土排列；未知的古典统治者枚举返回空名称。
2. 只用七古典行星。庙、旺、陷、弱按星座判定：庙为该星座的守护星，
   旺为该星座的传统旺主星，陷为对宫守护星，弱为对宫旺主星；旺与弱
   不是每个星座都有主星，因此对应字段用 `std::optional` 表达。庙、旺、
   陷、弱通过比较当前行星与对应主星得出布尔值，不按旺度具体度数加权。
3. 三分主星按元素分组。`Dorothean` 提供昼、夜、参与三位主星；
   `Ptolemaic` 只提供昼、夜两位，且水象三分的昼、夜主星同为火星。
   `triplicity_rulers` 始终保留该体系的主星表；`triplicity` 布尔值是当前
   实际生效的三分尊严：昼生取昼主星、夜生取夜主星；只有
   `count_participating_triplicity` 为真且使用 `Dorothean` 时，参与主星
   才另行计入。`Ptolemaic` 下该选项无效。
4. 界按星座内度数定位，五段区间左闭右开；`TermSystem::Egyptian` 为
   默认，`TermSystem::Ptolemaic` 为可选项。每一段返回主星、星座内起止
   度数；边界上的度数属于后一段。
5. 十度采用迦勒底秩序，每个星座分三段（每段 10°），从白羊座第一段的
   火星开始按火星、太阳、金星、水星、月亮、土星、木星循环；`face_index`
   为 1..3。不实现按三分主星分配十度的变体。
6. 昼夜沿用 `part_of_fortune` 的太阳几何高度判定（高度大于 0° 为昼生）。
   因此需要七古典行星齐全、黄经有限、太阳黄纬有限，并需要有限的恒星时、
   有效真黄赤交角与有效地点。上升点、宫头、宫位不参与本函数，也不要求
   提供；本函数不调用星历、不修改 `Chart`、不写入相位或宫位表。
7. 选项非法（未知的三分或界体系）、缺古典行星、任意所需黄经非有限、
   太阳黄纬非有限、地球定向或黄赤交角无效、地点无效时返回错误；不静默
   回退到其他体系或另一个时辰。
8. 本 ADR 不实现尊贵评分、宫神星、接纳、映点、赤纬、特殊度、夹宫、
   光线围攻/传递、定位星链或相位格局；也不把七政四余的庙旺数据与西方
   古典尊贵混算。应用界面与 LAP 仍不展示这些结果。
9. 测试：
   - 桩盘逐一核对 12 星座的庙、旺、陷、弱，七古典行星顺序与名称，以及
     未知枚举的空名称；
   - 桩盘以太阳几何高度区分昼夜，逐一核对两套三分体系、选项参与主星
     开关、四个元素的三分主星表与当前生效的三分尊严；
   - 桩盘逐个核对埃及界与托勒密界的 12×5 段、段中值、四个内部边界、
     起止度数与行星度数合计（埃及界合计与《Tetrabiblos》一致）；
   - 桩盘核对 36 个十度与各星座的 10°、20° 边界，以及混合星盘上的
     界、十度、庙旺陷弱标志；
   - 错误路径覆盖非法体系、缺古典行星、非有限黄经、非有限太阳黄纬、
     非有限恒星时与黄赤交角、非法黄赤交角与非法地点；
   - 真实 DE440s 核对七古典行星顺序、结果与盘上位置/星座/度数一致、
     界区间覆盖与十度索引、各标志与主星一致、默认选项、Ptolemaic/
     Egyptian 替代选项，以及昼夜与法达一致。
10. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
    与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 后果

- 领域层现在可以按显式口径求七古典行星的庙、旺、三分、界、十度与
  陷、弱，结果为逐行星的布尔标志和主星表，不包含未经说明的加权总分。
- 应用层、经典判断和后续宫神星/接纳等功能可以直接复用本结果；若需要
  评分、宫神星、接纳或额外尊贵项目，应另行设计并使用新的 ADR，避免
  改变本 ADR 的已有一项一义语义。
- 缺口表中该域从“缺”转为“部分”：五项尊贵与两项失势已实现，但评分、
  宫神星、接纳、映点、赤纬等仍需后续补齐。

## 来源与边界

- 界（terms）的埃及与托勒密两套表、五段不等长分配与度数上限，参考
  Ptolemy《Tetrabiblos》I.23–24 的公开英译
  [Chapter XXIII](https://sacred-texts.com/book/ptolemy-s-tetrabiblos/chapter-xxiii-the-disposition-of-the-terms)
  与
  [Chapter XXIV](https://sacred-texts.com/book/ptolemy-s-tetrabiblos/reader/chapter-xxiv-the-terms-according-to-ptolemy)；
  交接核对使用 Oxford Museum of the History of Science 的
  [Astrolabe Glossary: Terms](https://www.mhs.ox.ac.uk/astrolabe/catalogue/Glossary/mainGlossary/Glossary_ID=49.html)
  所列埃及界与托勒密界。埃及界采用与《Tetrabiblos》行星度数合计一致的
  版本；公开整理中的天蝎/射手异文不采用。本仓库只按历史表格自行编码，
  不复制任何软件的代码、数据文件、字符串表或资源。
- 三分主星的昼/夜/参与分工参考公开整理
  [Triplicity](https://en.wikipedia.org/wiki/Triplicity)；Lilly 关于
  按昼夜取三分主星与水象火星昼夜皆主的说明，参考
  [Christian Astrology (1659), p. 127](https://en.wikisource.org/wiki/Page:Christian_Astrology_(Lilly,_1659).djvu/127)。
  托勒密水象三分例外与多罗修斯体系的三主星分工均按公开传统表格实现。
- 十度的迦勒底主星顺序参考公开条目
  [Decan](https://en.wikipedia.org/wiki/Decan)；昼夜几何口径沿用
  [ADR-0064](0064-western-part-of-fortune.md)，不重新定义日出、日落或
  地平线。
- 本 ADR 不引入现代外行星守护、评分权重、宫神星、接纳、映点、赤纬、
  特殊度、夹宫、光线围攻/传递或相位格局；这些项目需要独立规则与验证，
  不能从本表的布尔结果推断。
