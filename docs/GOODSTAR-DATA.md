# GoodStar qizheng-data 导入记录

本文件记录从 [GoodStar qizheng-data](https://github.com/goodstar-app/qizheng-data)
导入到本仓库的数据、来源版本、许可与修改。

本次导入对应 **v1.0.0**（2026-12-22），提交
`cca4d5b4c23e5298b96c6f4dbe46bf5dfd566bf3`，DOI
<https://doi.org/10.5281/zenodo.25520779>，许可 CC BY 4.0（许可文本见
[`../licenses/CC-BY-4.0.txt`](../licenses/CC-BY-4.0.txt)）；署名
GoodStar（<https://goodstar.app>）。

## 已导入的数据

### ΔT 年表

- 来源版本：1.0.0（2026-12-22），提交
  `cca4d5b4c23e5298b96c6f4dbe46bf5dfd566bf3`
- DOI：<https://doi.org/10.5281/zenodo.25520779>
- 许可：CC BY 4.0，许可文本见
  [`../licenses/CC-BY-4.0.txt`](../licenses/CC-BY-4.0.txt)
- 署名：GoodStar（<https://goodstar.app>）
- 原始文件：[`../third_party/goodstar/delta-t.json`](../third_party/goodstar/delta-t.json)
  （源仓库 `data/delta-t.json` 的未修改副本；SHA-256
  `923b9578eb44e90131c2f2677bdcd1aeaff08d3cc153b6224b2dc2abcd4f1033`）
- 派生文件：[`../src/ephemeris/goodstar_delta_t.inc`](../src/ephemeris/goodstar_delta_t.inc)
  ，由 [`../tools/generate_goodstar_delta_t.py`](../tools/generate_goodstar_delta_t.py)
  生成。
- 修改说明：仅把 JSON 的 `values` 数组转换成 C++ 常量数组；数值未改动。

该年表在源文件中记录的数据来源为：1973 年及以前用 NASA
Espenak–Meeus 多项式，1974 年起用美国海军天文台的实测与预报。原始文件包含
完整的 `firstYear`、`lastYear`、
`method`、`sources` 与 `values`。

### 授时历二十八宿宿度

- 原始文件：[`../third_party/goodstar/shoushi-mansions.json`](../third_party/goodstar/shoushi-mansions.json)
  （源仓库 `data/shoushi-mansions.json` 的未修改副本；SHA-256
  `08ff24e3545dfa90a534bc69d90ec8f4a7e6fb919d4619b57f0d79ccdd42bae8`）
- 派生文件：[`../src/goodstar_mansions.inc`](../src/goodstar_mansions.inc)，
  由 [`../tools/generate_goodstar_mansions.py`](../tools/generate_goodstar_mansions.py)
  生成。
- 修改说明：提取 `circle`、`epochJdUt`、`solsticeInJi` 与 `mansions` 的
  黄道宿度（`ecliptic`）及 `palaces`（十二宫过宫界），按角宿起的传统顺序
  生成 C++ 常量；数值未改动。JSON 中的赤道宿度（`equatorial`）尚未生成 C++
  表。
- 源数据内部来源为《元史》卷五十四等，完整引文见源文件 `sources`。

### 二十八宿距星

- 原始文件：[`../third_party/goodstar/mansion-stars.json`](../third_party/goodstar/mansion-stars.json)
  （源仓库 `data/mansion-stars.json` 的未修改副本；SHA-256
  `b9594dd7c43e7776cd4f38bd6cb378e5daf132bbc1f0fa524ac14732b5343495`）
- 派生文件：[`../src/goodstar_mansion_stars.inc`](../src/goodstar_mansion_stars.inc)，
  由同一脚本生成。标准今距星 28 项；授时历异说仅改觜、参两宿，其余仍取
  标准今距星；两项均生成 28 项 C++ 表。
- 修改说明：提取 ICRS J2000 赤经、赤纬与自行，按角宿起的传统顺序生成 C++
  常量；数值未改动。
- 距星数据必须同时署名原星表：Boliang He, *Chinese Ancient Astronomical
  Fundamental Reference Star Catalog*, National Astronomical Data Center,
  2024, DOI <https://doi.org/10.12149/100877>, CC BY 4.0。

### 量天尺

- 原始文件：[`../third_party/goodstar/life-degree-ruler.json`](../third_party/goodstar/life-degree-ruler.json)
  （源仓库 `data/life-degree-ruler.json` 的未修改副本；SHA-256
  `588870d6426420e5c967bb8775a6a2188382633f661ff62567e60b321873fbd4`）
- 派生文件：[`../src/goodstar_life_ruler.inc`](../src/goodstar_life_ruler.inc)，
  由 [`../tools/generate_goodstar_life_ruler.py`](../tools/generate_goodstar_life_ruler.py)
  生成。
- 修改说明：提取各宿的尺上起点（`start`），按角宿起的传统顺序生成 C++
  常量；数值未改动。
- 原书出处（《张果星宗》《星学大成》《元史》等）与 GoodStar 的取舍说明
  见源文件的 `sources`、`method` 与 `decided` 字段。

### 起法（methods.json）

- 原始文件：[`../third_party/goodstar/methods.json`](../third_party/goodstar/methods.json)
  （源仓库 `data/methods.json` 的未修改副本；SHA-256
  `dde47e017be34336b70e0fecd7ade9700b3c4b3db0ec079eee7fea191411b699`）
- 派生文件：[`../src/goodstar_ziqi.inc`](../src/goodstar_ziqi.inc)，
  由 [`../tools/generate_goodstar_ziqi.py`](../tools/generate_goodstar_ziqi.py)
  生成，只提取紫气的起算常数与周期；数值未改动。
- 文件同时包含 `lifePalace`、`lifeDegree` 与 `ziqi` 三项起法。前两项已在
  `qizheng::life_palace`、`qizheng::life_degree` 中按文本口径实现；
  `ziqi` 的周期与起算常数用于 `qizheng::ziqi_position`。
- 源书中出处（《张果星宗》《星学大成》《明史》等）见该文件的 `sources`、
  `method` 与 `decided` 字段。

### 庙旺表（dignity.json）

- 原始文件：[`../third_party/goodstar/dignity.json`](../third_party/goodstar/dignity.json)
  （源仓库 `data/dignity.json` 的未修改副本；SHA-256
  `8e638cf71125c224c0c82926f1fb2eae615d4c6981cff3cfa2d33a3512bd59fc`）
- 派生文件：[`../src/goodstar_dignity.inc`](../src/goodstar_dignity.inc)，
  由 [`../tools/generate_goodstar_dignity.py`](../tools/generate_goodstar_dignity.py)
  生成。
- 修改说明：把六种状态（垣、庙、旺、乐、喜、怒）的“星名 → 宫支”映射
  转成 6 个状态 × 11 个星曜的十二宫支掩码；星名、宫支和状态关系不变。
- 原始文件的 `states[].sources` 记录所据《张果星宗》《星学大成》等原文、
  卷次与链接；映射中的同星同宫多状态原样保留。

### 恩难表（life-helpers.json）

- 原始文件：[`../third_party/goodstar/life-helpers.json`](../third_party/goodstar/life-helpers.json)
  （源仓库 `data/life-helpers.json` 的未修改副本；SHA-256
  `220f6fea944551a1b380dc9168865850f75fc74dfad678ae4c3a7ee9bf0ab0ea`）
- 派生文件：[`../src/goodstar_helpers.inc`](../src/goodstar_helpers.inc)，
  由 [`../tools/generate_goodstar_helpers.py`](../tools/generate_goodstar_helpers.py)
  生成。
- 源的标题为“用恩仇难”，实际 `rows` 只含恩、难两类、共 11 行，且只以
  七政为本星；`relations` 另有“余星随正曜”（水之余孛、木之余炁、
  火之余罗、土之余计）。原表未列的恩/难组合保持为空。
- 修改说明：把七政的恩、难目标星名单转换成星曜位掩码；目标星名与关系
  未改动。四余随正曜继承在 C++ 中显式实现，不在派生表中偷偷补行。
- 所据《张果星宗》《星学大成》的卷次、篇名与原文见源 JSON 的
  `relations[].sources` 和 `rows[].sources`。

### 大限年数与限度（limits.json）

- 原始文件：[`../third_party/goodstar/limits.json`](../third_party/goodstar/limits.json)
  （源仓库 `data/limits.json` 的未修改副本；SHA-256
  `a820218e4589ed57dd7ab4e0b52d4c2ed5d09e5320d85aab6a2dbd6fe30a832c`）
- 派生文件：[`../src/goodstar_limits.inc`](../src/goodstar_limits.inc)，
  由 [`../tools/generate_goodstar_limits.py`](../tools/generate_goodstar_limits.py)
  生成；只提取 `years` 的十一个年数，数值与宫序未改动。
- 文件含 `years`（相貌到财帛十一段年数）、`lifeDegree`（每三度一岁）、
  `wholeYears`（`11 + floor(命度在命宫里的度数 / 3)`）与 `even`
  （段内匀速）四项。`decided` 明确：命度在命宫里的度数从
  `shoushi-mansions` 的过宫度数在量天尺上的位置量起。
- 用《郑氏星案》印刷命度（整数古度取该度正中）复算，39 张首段有读数的
  星案中 31 张相符、8 张差一岁；与 GoodStar 自报一致。公开参考实现
  `examples/forty_charts.py` 对宫界外只取模；本库复现该可见口径。
- 星案的 `printed.limits` 从“相貌”起列年龄，`first_age` 是离开命宫、
  进入相貌的虚岁。该文件没有单列命宫段的起点或年数；本库按虚岁自 1 起，
  把命宫段推导为 `[1, first_age)`，再累加此处十一段年数生成十二段虚岁
  区间。此推导不修改源 JSON，见 [ADR-0021](adr/0021-major-limit-ranges-and-ring.md)。
- 所据《张果星宗》《星学大成》的卷次、篇名与原文见源 JSON 的
  `items[].sources`；实现口径与边界见 [LIMITS.md](LIMITS.md)。

### 化曜表（huayao.json）

- 原始文件：[`../third_party/goodstar/huayao.json`](../third_party/goodstar/huayao.json)
  （源仓库 `data/huayao.json` 的未修改副本；SHA-256
  `70d251e26dadbd842940406d88ba372b467ace8096b5bedf5287ed77c246b474`）
- 派生文件：[`../src/goodstar_huayao.inc`](../src/goodstar_huayao.inc)，
  由 [`../tools/generate_goodstar_huayao.py`](../tools/generate_goodstar_huayao.py)
  生成。
- 文件含 18 个年干化曜行、24 张按年干/年支/节气月支/命宫支/年干与命宫
  支索引的表、四条规则与四凶标记。生成器把星名转成 `ChartBody` 位掩码，
  把地支配曜、禄勋/驿马转成地支索引；“禄神”甲年的“木孛”保留为木、孛两星。
- 科甲、寿元、禄元、马元四条规则分别使用命宫对宫、年柱纳音、
  神煞禄勋、神煞驿马。规则原文与所据卷次见 `rules[].sources`；
  实现口径见 [HUAYAO.md](HUAYAO.md)。
- 对于 `huayao.json`，生成器采用 `rows`、`tables`、`rules`、`xiong`；
  `otherReadings` 尚未实现。

### 神煞表（shensha.json）

- 原始文件：[`../third_party/goodstar/shensha.json`](../third_party/goodstar/shensha.json)
  （源仓库 `data/shensha.json` 的未修改副本；SHA-256
  `278852fd5e059529dec2fab573fa3d401235a6cac3bcab533c5a677fb13c49bc`）
- 派生文件：[`../src/goodstar_shensha.inc`](../src/goodstar_shensha.inc)，
  由 [`../tools/generate_goodstar_shensha.py`](../tools/generate_goodstar_shensha.py)
  生成；同时，化曜生成器从本文件取 `luxun`（禄勋）与 `yima`（驿马）。
- 文件含 99 张表与七条规则。99 张表索引为年干、年支、节气月支、
  年柱、节气月支 × 时支；取值为地支、天干、卦名或空值（月合在卯、未、
  亥月为空）。实现为类型化 `ShenshaValue`。
- 已实现 99 张表查表与七条规则：六条（十二长生、隔角、四煞宫度、干神
  起止宿度、空亡、孤虚）由 `shensha` 返回，卦气由独立 `guaqi` 计算；
  四煞宫度的数据度数为古度，转换成 `MansionPosition` 时保留古度并另给
  360 度制。干神起止宿度按授时历宫界落到经过的两宫，详见
  [SHENSHA.md](SHENSHA.md)。
- 生成器还提取 `stemRanges` 的十二干神起止宿度、卦气年干→卦宫映射与
  禄勋支；卦气计数口径按《张果星宗》卷 568 算例，见 ADR-0014。

### 星格（styles.json）

- 原始文件：[`../third_party/goodstar/styles.json`](../third_party/goodstar/styles.json)
  （源仓库 `data/styles.json` 在固定提交中的未修改副本；SHA-256
  `b67ed8b1e7b6bab310fd35fa5e7dcd5625f76cbe837a473de25b0ebd09271fca`）。
- 内容：144 个命名星格、7 组按宫/星/神煞名组合的参数化条目，以及各条
  `sources`（书名、版本、卷次、篇名、维基文库/扫描页链接与原文）；
  文件不再细分机读条件。
- 实现：当前 144 条可由 `Chart`、日月黄经月相、七政/四余黄道连续、
  年柱神煞、月支/时支斗杓神煞与显式出生月支/昼夜/时支上下文判定的
  命名规则，以及参数化 7 组共 244 个展开实例（日月拱夹十二人事宫 24 个，
  吉 14、忌 10；日月拱夹某星/某主 24 个，吉 14、忌 10；日月拱夹某神煞
  48 个，吉 18、忌 30；命入某宫 11 个、
  身居某宫 11 个，吉 12、忌 10；财田官福妻嗣宫主守/入宫 67 个，吉 41、
  忌 26；财田官福妻嗣失躔垣/星殿垣 24 个，吉 12、忌 12；命临/身临
  神煞 35 个，吉 13、忌 22）编码于
  [`../src/star_pattern.cpp`](../src/star_pattern.cpp)，API 为
  `qizheng::star_patterns(chart, StarPatternContext{month_branch, day_birth, year_stem, year_branch, hour_branch})`
  （单参数重载以空上下文调用）；规则原文对照、取义与未实现边界见
  [STAR_PATTERNS.md](STAR_PATTERNS.md)。144 个命名星格条目已全部实现；
  参数化 7 组及第一组星/主变体已按宫、宫主星、殿垣或神煞展开，
  强弱评价尚未实现；
  吉/忌/未分只按来源篇名中的“合格”“忌格/愚格”
  标注（ADR-0075），不作强弱推断；本轮不生成派生 C++ 字符串表，直接
  保留原文件。
- 年干/年支神煞类星格（刃临妻位、刃雄守命、地雌战室、天狗临儿、
  福宫坐刃、雄破禄宫）直接复用 `shensha.json` 的
  `yangren`/`tianxiong`/`dici`/`tiangou` 表；年柱由 `StarPatternContext`
  显式提供，不复制 Java 资源。
- 斗杓指禄复用 `shensha.json` 的 `doushao` 表（月支/时支索引）；
  `StarPatternContext` 新增可选出生时支，年柱仅用于满足神煞输入校验，
  不复制 Java 资源。
- 第十九批的水涵蟾魄、炁孛朝斗、玉猿守昆只使用星曜宫支、宿度与命度主，
  不增加神煞表读取；取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0103](adr/0103-qizheng-star-patterns-water-qi-ape.md)。
- 第二十批的孤阳无辅、水火相射、祥云捧月使用星曜宫位、同宫、日月黄经
  月相与昼夜；孤阳无辅只取太阳独居一宫的核心条件，取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0104](adr/0104-qizheng-star-patterns-sun-water-cloud.md)。
- 第二十一批的日月失垣、日月失殿、日月联辉复用现有宫位、宿度与七曜
  同宫条件；失垣、失殿分别复用日居月位/月到日宫与日躔月度/月躔日宿的
  取法，联辉的相生未计。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0106](adr/0106-qizheng-star-patterns-sun-moon-batch.md)。
- 第二十二批的众曜拱南、日月并明、群星朝北只使用七曜宫位与显式昼夜；
  众曜拱南的“更坐命于此”与群星朝北的“安命于此”加验未计；日月并明
  在缺少昼夜或夜生时不命中。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0107](adr/0107-qizheng-star-patterns-all-regents-direction.md)。
- 第二十三批的木炁连枝、木计逢鱼、金水从阳使用七曜宫位、命宫/官禄宫
  宫位与同宫条件；木炁连枝取命宫或官禄宫在寅亥且木、炁、孛皆在寅亥，
  不要求三曜同宫；金水从阳只取日金会与日水会，“居垣殿、昼生者奇”
  未计。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0108](adr/0108-qizheng-star-patterns-wood-venus-batch.md)。
- 第二十四批的太乙抱蟾复用既有弦望（日月黄经差 90°–270°）、夜生与
  非冬月条件；斗杓指禄以 `doushao` 表按生月（节气月支）与生时支定位，
  与官禄宫宫支比较。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0109](adr/0109-qizheng-star-patterns-taiyi-doushao.md)。
- 第二十五批的五曜环阳、四余捧月、文武两班按七政与四余在黄道顺序中的
  连续区块判断；紫气没有实测黄经，排序用黄经按其授时历宿与入宿度还原；
  五曜五行顺序、四余单行方位与文东武西其余条件未计。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0110](adr/0110-qizheng-star-patterns-linked-regents.md)。
- 第二十六批的罗月交辉、阴阳俱晦使用新的“晦朔”项目近似窗口（日月
  黄经差 ≤60° 或 ≥300°，约对应合朔前后五日，作为 Java 农历日 26–5
  的近似），不引入农历换算或新星历调用；取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0111](adr/0111-qizheng-star-patterns-new-moon.md)。
- 第二十七批的命坐两歧、身坐两歧复用既有宫界与宿度数据：命度在量天尺、
  身度在授时历黄道宿度上分别求距十二宫界或二十八宿界不足 1° 的最近
  边界；官福等其他星未计。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0112](adr/0112-qizheng-star-patterns-two-fork-boundary.md)。
- 第二十八批的八杀朝天取原典与注疏的命宫并集（戌、亥、未、辰），
  要求疾厄宫主星入命；金木同宫按条目名、整理本异文与 Java 取金木同宫，
  主来源原文作金水共躔；两者按主来源篇名保持未分。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0113](adr/0113-qizheng-star-patterns-bafang-jinmu.md)。
- 第二十九批的五星随月、五曜随阳要求五曜连续且紧接太阴/太阳之后，
  分别夜生/昼生；五曜次序与顺度相生未计。Java 特殊块中
  `__sp2`/`__sp3` 分支疑似不可达（未运行验证），本仓库按公开释义与
  其明确意图实现。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0114](adr/0114-qizheng-star-patterns-leading-sun-moon.md)。
- 参数化第一组的日月拱夹按十二人事宫展开为 24 个实例：拱取日月在目标
  宫支两侧各四位，夹取两侧各一位，顺序不限；命、财、田、官、福、妻、嗣
  为吉，奴仆、疾厄、迁移、兄弟、相貌为忌。取义
  与分类见 [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0115](adr/0115-qizheng-star-patterns-sun-moon-houses.md)。
- 第一组“某星/某主”变体按十二宫宫主星当前所在宫展开为 24 个实例
  （吉 14、忌 10）：正例取命主、财星、田主、官星、福星、妻主、嗣星，
  忌例沿用 Java 的奴星、疾星、迁星、兄星、相星；拱/夹为日月分居宫主星
  宫位两侧四位/一位。宫主星为日或月时目标即日/月自身宫，不命中。
  取义与分类见 [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0121](adr/0121-qizheng-star-patterns-sun-moon-stars.md)。
- 日月拱夹神煞按 24 个目标神煞 × 拱/夹展开为 48 个实例（吉 18、忌 30）。
  目标落宫取 `shensha.json`；紫微按 Java 口径取天厄表别名，贵人昼取
  天乙、夜取玉堂，刃取阳刃，名称沿用 Java 的“日月拱刃/日月夹刃”。
  神煞表需年干、年支，天耗/地耗另需月支，斗杓另需月支、时支，贵人需
  昼夜；缺上下文不命中。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0119](adr/0119-qizheng-star-patterns-sun-moon-shensha.md)。
- 命入某宫与身居某宫按命宫、身宫宫支主星进入十一人事宫展开为 22 个
  实例；命主星取 `branch_ruler(life_palace)`，身主星取
  `branch_ruler(self_palace)`；财、田、官、福、妻、子为吉，奴、疾、迁、
  兄、相为忌。身宫主星入兄弟宫采用 GoodStar 忌格名称“身居兄弟”，
  避免与命名条目“身居闲极”重名。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0116](adr/0116-qizheng-star-patterns-ruler-houses.md)。
- 财田官福妻嗣守/入某宫按六宫宫支主星进入正格、忌格目标宫展开为 67 个
  实例（正格 41、忌格 26）；财、田、官、福、妻、嗣宫主星各自取本宫
  宫支的宫主，名称按 Java 别名与《十二宫定格》。只展开宫主星入宫，
  不含升殿、入垣、乘旺、秉令、失次、失垣等其余条件。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0117](adr/0117-qizheng-star-patterns-house-lords.md)。
- 财田官福妻嗣失躔垣/星殿垣按六宫宫主星各升殿、居垣、失躔、失垣展开
  为 24 个实例（吉 12、忌 12）。名称取 Java 的“财星升殿”“财星居垣”
  “财星失躔”“财星失垣”等，来源原文的“入垣/失次”对应“居垣/失躔”；
  日月按既有失垣/失殿口径互换光体。取义与分类见
  [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0120](adr/0120-qizheng-star-patterns-house-lords-dignity.md)。
- 命临/身临神煞按命宫或身宫宫支与 GoodStar 神煞表落宫、`shensha().long_life`
  十二长生阶段及 `guaqi().lu_palace` 比较展开为 35 个实例（吉 13、忌 22）。
  神煞表与长生类规则要求年干、年支，天耗/地耗另需月支，斗杓另需月支、
  时支，卦气需年干与昼夜；缺相应上下文时不命中。崇勋取禄勋、马地取
  驿马、刃取阳刃、雄取天雄、劫取劫杀、的取的杀、锋取剑锋、廉取飞廉。
  取义与分类见 [STAR_PATTERNS.md](STAR_PATTERNS.md) 与
  [ADR-0118](adr/0118-qizheng-star-patterns-life-self-shensha.md)。
- 修改说明：`third_party/goodstar/styles.json` 保持逐字节不变；规则实现
  是独立 C++ 条件，不复制 Moira GPL 代码或资源。

## ΔT 使用约定

- 本仓库的 `qizheng::CivilTimeBasis::Ut1` 路径与
  `ut1_jd_from_civil` 的 UTC 分支使用该年表计算 ΔT = TT − UT1，并按
  GoodStar 规定做 Catmull-Rom 年内插值；实现见 `src/ephemeris/time.cpp`。
- 当前公共接口支持 1..3000 年；1582-10-15 以前按儒略历，之后按格里历。
- UTC→TT（1972-01-01 起）使用 IERS 闰秒表，不通过 ΔT 反推；UTC→UT1 的
  离线模型则依赖本年表，见 `ut1_jd_from_civil`。
- `delta-t.json` 中的年表本身覆盖 −1000..3000 年；本仓库目前不对外暴露
  1 年以前的日期。

更新数据时，在仓库根目录运行
`python3 tools/generate_goodstar_delta_t.py` 重新生成派生表。

## 宿度、距星、量天尺、起法、庙旺、恩难、大限、化曜、神煞与星格使用约定

- 宿度与距星的数据来源、算法、API 与边界记录见
  [MANSIONS.md](MANSIONS.md)。
- 十二宫过宫、命宫、命度与量天尺的使用口径见
  [LIFE.md](LIFE.md)。
- 十二人事宫的宫名与由命宫起宫位见 [HOUSES.md](HOUSES.md)。
- 紫气的公式、时间尺度与验证边界见 [ZIQI.md](ZIQI.md)。
- 庙旺六状态、多状态集合与 API 见 [DIGNITY.md](DIGNITY.md)。
- 恩难表、四余随正曜与 API 见 [HELPERS.md](HELPERS.md)。
- 大限起岁、十一段年数与宫界量法见 [LIMITS.md](LIMITS.md)。
- 化曜的十八行、二十四表、四规则、年柱纳音与显式输入见
  [HUAYAO.md](HUAYAO.md)。
- 神煞 99 张表、七条规则与干神/卦气见 [SHENSHA.md](SHENSHA.md)。
- 星格 `styles.json` 已导入（144 个命名星格、7 组参数化条目），当前
  144 条命名规则与 244 个参数化展开见 [STAR_PATTERNS.md](STAR_PATTERNS.md)；
  7 组参数化条目及第一组星/主变体均已实现。
  更新星格数据时保持 `third_party/goodstar/styles.json` 与固定提交
  原文件逐字节一致；规则表变更后同步更新 [STAR_PATTERNS.md](STAR_PATTERNS.md)。
- 当前宿制只实现了 `MansionScheme::Shoushi`（授时历黄道宿度）；
  距星位置是单独的真赤道坐标接口，尚未用它定义第二套宿制。
- `MansionStarSet::ShoushiHistorical` 只影响觜、参两宿；其他宿与
  `MansionStarSet::Standard` 相同。
- 更新宿度或距星数据时，在仓库根目录运行
  `python3 tools/generate_goodstar_mansions.py` 重新生成两张派生表；
  更新量天尺时运行 `python3 tools/generate_goodstar_life_ruler.py`。
  更新起法时运行 `python3 tools/generate_goodstar_ziqi.py`。
  更新庙旺表时运行 `python3 tools/generate_goodstar_dignity.py`。
  更新恩难表时运行 `python3 tools/generate_goodstar_helpers.py`。
  更新大限表时运行 `python3 tools/generate_goodstar_limits.py`。
  更新化曜时运行 `python3 tools/generate_goodstar_huayao.py`。
  更新神煞时运行 `python3 tools/generate_goodstar_shensha.py`；
  化曜生成器也读取 `shensha.json` 的禄勋/驿马，神煞更新后两者应一起重跑。

## 尚未导入或尚未实现

以下内容尚未实现，或数据尚未导入，不能视为已实现：

- 《郑氏星案》四十盘；星格强弱评价
  （144 条命名规则与 244 个参数化展开均已实现）。

何柏良《中国古代天文基本参考星表》目前只导入了 GoodStar 整理出的 28+2
距星条目；更广泛的星表内容尚未导入。传播距星数据时仍须同时署名原星表。
