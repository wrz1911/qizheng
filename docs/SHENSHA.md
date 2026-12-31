# 神煞

本文记录神煞表的来源、取值类型、输入、已实现规则与落宫，以及尚未实现的
部分。

## 数据与范围

数据来自 GoodStar `qizheng-data` v1.0.0 的
[`shensha.json`](../third_party/goodstar/shensha.json)（CC BY 4.0）。

文件含 99 张表和 7 条规则：

- 表按索引分为：
  - 年干 14 张；
  - 年支 70 张；
  - 节气月支 11 张；
  - 年柱 3 张（六十甲子序号）；
  - 节气月支 × 时支 1 张（斗杓）。
- 表取值只有三类：十二地支、十天干、卦名；神煞表中实际出现的卦名为
  乾、坤、巽。另有 3 个空值，均为“月合”在卯、未、亥月。
- 七条规则为：十二长生、隔角、四煞宫度、干神起止宿度、卦气、空亡、
  孤虚。

本仓库已实现全部 99 张表的查表，以及七条规则。其中 `shensha()` 返回
十二长生、隔角、四煞宫度、干神起止宿度、空亡、孤虚六条；第七条卦气需要
昼夜与太阳/太阴宫，由独立的 `guaqi()` 计算。

## 表取值与类型

`ShenshaValue` 保留取值的类别和序号：

- `Kind::Branch`：地支；
- `Kind::Stem`：天干；
- `Kind::Trigram`：卦名；
- `Kind::None`：数据中的空值。

`branch()`、`stem()`、`trigram()` 分别返回对应类型（不匹配时为空），
`name()` 返回“子”“甲”“巽”等名称，空值返回空串。表值本身保持原类别；
天干、卦名的落宫由 `ShenshaPlacement` 与 `shensha_palaces` 另行给出，
不改写 `ShenshaValue`。

## 输入

`ShenshaInput` 要求：

- `year_stem`、`year_branch`：年柱的天干、地支，必须组成合法的六十甲子
  组合，否则报错；
- `month_branch`：节气月支；
- `hour_branch`：时支。

`qizheng::four_pillars` 现可由地方民用时推算四柱、节气月支与时支（见
[SIZHU.md](SIZHU.md)）；`ShenshaInput` 本身仍保持显式字段，但可直接用
领域桥接 API 从四柱历法层生成（[ADR-0559](adr/0559-four-pillars-shensha-huayao-bridge.md)）：

- `shensha_input(const FourPillars&)`：取 `year.stem`、`year.branch`、
  `month.branch`（节气月支）与 `hour.branch`，校验年柱六十甲子合法及月支/
  时支为合法地支，错误带 `shensha bridge` 上下文；
- `shensha_at(const CivilDateTime&, FourPillarsOptions = {})`：依次执行
  `four_pillars` → `shensha_input` → `shensha`，沿用立春换年、十二节换月、
  北京时间节气与年份 2..3000 口径；晚子时规则不影响结果（时支均为子）。

`shensha.json` 没有使用 `lifeBranch` 或 `yearStemLifeBranch` 索引；
本实现只覆盖数据实际使用的五种索引。

## 已实现规则与落宫

### 十二长生

按年柱纳音起长生：木在亥、火在寅、土与水在申、金在巳；顺行十二宫依次
排长生、沐浴、冠带、临官、帝旺、衰、病、死、墓、绝、胎、养。
`ShenshaResult::long_life` 按十二地支索引，返回每个地支的阶段。

### 隔角

数据给出的八支：未、申、戌、亥、丑、寅、辰、巳。
`ShenshaResult::ge_jiao` 按数据顺序返回这八支。

### 四煞宫度

按年柱纳音取绝、墓、死、沐浴四煞，每个煞各在一个宿度。数据中的度数是
古度（宿度）；本库将其换算为 `MansionPosition` 的 `ancient_degree` 与
360 度制 `degree`。四煞顺序固定为绝、墓、死、沐浴。

### 干神起止宿度

数据给出 12 个干神范围，顺序为壬、癸、艮、甲、乙、巽、丙、丁、坤、庚、
辛、乾。规则说神煞取值为干神时，落在这段宿度经过的宫。本库用授时历
黄道宿度上的十二宫界（与 `kShoushiPalaces` 同一宫界）求每个范围经过的
宫，不使用量天尺宫界；范围为从 `from` 到 `to` 的向前区间。经核对，
12 段都恰跨一座宫界，因此各落两宫。

`ShenshaTableEntry::placement` 与 `shensha_palaces` 返回落宫，顺序是
从起度到止度沿授时历宿度经过的先后，不是地支编号顺序。例如甲的范围
心 0 → 尾 9 经过卯、寅；乙的范围亢 3 → 氐 7 跨卯宫界，经过辰、卯。

| 干神 | 起 → 止 | 经过宫位（起至止） |
|---|---|---|
| 壬 | 危 6 → 室 4 | 子、亥 |
| 癸 | 牛 2 → 女 8 | 丑、子 |
| 艮 | 箕 6 → 斗 10 | 寅、丑 |
| 甲 | 心 0 → 尾 9 | 卯、寅 |
| 乙 | 亢 3 → 氐 7 | 辰、卯 |
| 巽 | 轸 1 → 轸 16 | 巳、辰 |
| 丙 | 张 1 → 翼 4 | 午、巳 |
| 丁 | 鬼 1 → 柳 11 | 未、午 |
| 坤 | 井 2 → 井 15 | 申、未 |
| 庚 | 毕 0 → 毕 13 | 酉、申 |
| 辛 | 娄 7 → 胃 11 | 戌、酉 |
| 乾 | 壁 2 → 奎 9 | 亥、戌 |

地支表值直接落一宫；空值不落宫。`ShenshaPlacement` 的 `branches` 容量
为 2，`count` 表示有效项数；当前地支值为 1、干神值为 2、空值为 0。

### 卦气

年干先取卦宫：甲、壬乾在亥；乙、癸坤在申；丙艮在寅；丁兑在酉；戊坎在子；
己离在午；庚震在卯；辛巽在巳。在卦宫先赋年干，然后沿地支逆序
（亥→戌→酉……）数到昼生太阳或夜生太阴所在宫，每退一宫天干进一位；
到达宫位所得天干用于取该干的禄宫，禄宫即最终卦气宫。

`GuaqiInput` 显式给年干、昼/夜生标记与太阳/太阴宫；`GuaqiResult` 保留
起点卦、卦宫、选定光体宫、逆数步数、推到天干与最终禄宫。`day_birth`
不由地点或升落自动推算；`shensha()` 的六条规则不包含卦气，需调用
`guaqi()`。

《张果星宗》卷五百六十八〈卦气〉的两则算例作为测试基准
（[维基文库](https://zh.wikisource.org/zh-hans/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC568%E5%8D%B7)）：

- 甲生人，太阳在酉：亥上起甲，戌上乙，酉上丙；丙禄在巳，故卦气在巳；
- 乙生人，太阴在卯：申上起乙，未上丙，午上丁，巳上戊，辰上己，卯上庚；
  庚禄在申，故卦气在申。

### 空亡与孤虚

空亡为年柱所在旬的旬空两支；孤虚为空亡两支各自的对宫（加六位）。
从六十甲子序号可以唯一求出所在旬与旬空。

## 公共 API

```cpp
enum class Trigram { Qian, Kun, Zhen, Xun, Kan, Li, Gen, Dui };

enum class ShenshaIndex {
    YearStem, YearBranch, MonthBranch, SixtyCycle, MonthBranchHourBranch,
};

struct ShenshaValue {
    enum class Kind { None, Branch, Stem, Trigram };
    Kind kind = Kind::None;
    std::uint8_t index = 0;

    [[nodiscard]] std::optional<EarthlyBranch> branch() const noexcept;
    [[nodiscard]] std::optional<HeavenlyStem> stem() const noexcept;
    [[nodiscard]] std::optional<Trigram> trigram() const noexcept;
    [[nodiscard]] std::string_view name() const noexcept;
    [[nodiscard]] constexpr bool empty() const noexcept;
};

struct ShenshaPlacement {
    std::array<EarthlyBranch, 2> branches{};
    std::size_t count = 0;
};

struct ShenshaTableEntry {
    std::string_view id;
    std::string_view name;
    ShenshaIndex index = ShenshaIndex::YearStem;
    ShenshaValue value;
    ShenshaPlacement placement;
};

enum class LongLifeStage { ChangSheng, MuYu, /* ... */ Yang };
enum class FourKillStage { Jue, Mu, Si, MuYu };

struct FourKillPosition {
    FourKillStage stage = FourKillStage::Jue;
    MansionPosition position;
};

struct ShenshaStemRange {
    ShenshaValue value;
    MansionPosition from;
    MansionPosition to;
    ShenshaPlacement placement;
};

struct ShenshaInput {
    HeavenlyStem year_stem = HeavenlyStem::Jia;
    EarthlyBranch year_branch = EarthlyBranch::Zi;
    EarthlyBranch month_branch = EarthlyBranch::Zi;
    EarthlyBranch hour_branch = EarthlyBranch::Zi;
};

struct ShenshaResult {
    std::array<ShenshaTableEntry, kShenshaTableCount> tables{};
    std::array<LongLifeStage, kEarthlyBranchCount> long_life{};
    std::array<EarthlyBranch, kShenshaGeJiaoCount> ge_jiao{};
    std::array<FourKillPosition, kFourKillCount> four_kill{};
    std::array<EarthlyBranch, 2> kong_wang{};
    std::array<EarthlyBranch, 2> gu_xu{};
};

struct GuaqiInput {
    HeavenlyStem year_stem = HeavenlyStem::Jia;
    bool day_birth = true;
    EarthlyBranch sun_palace = EarthlyBranch::Zi;
    EarthlyBranch moon_palace = EarthlyBranch::Zi;
};

struct GuaqiResult {
    Trigram trigram = Trigram::Qian;
    EarthlyBranch trigram_palace = EarthlyBranch::Hai;
    EarthlyBranch light_palace = EarthlyBranch::Hai;
    std::size_t steps = 0;
    HeavenlyStem result_stem = HeavenlyStem::Jia;
    EarthlyBranch lu_palace = EarthlyBranch::Yin;
};

[[nodiscard]] ShenshaPlacement
shensha_palaces(ShenshaValue value) noexcept;

[[nodiscard]] std::array<ShenshaStemRange, kShenshaStemRangeCount>
shensha_stem_ranges() noexcept;

[[nodiscard]] std::expected<ShenshaResult, std::string>
shensha(const ShenshaInput& input);

[[nodiscard]] std::expected<ShenshaInput, std::string>
shensha_input(const FourPillars& pillars);

[[nodiscard]] std::expected<ShenshaResult, std::string>
shensha_at(const CivilDateTime& local_civil_time,
           FourPillarsOptions options = {});

[[nodiscard]] std::expected<GuaqiResult, std::string>
guaqi(const GuaqiInput& input);
```

`tables` 的 99 项顺序与 GoodStar JSON 一致；每项同时返回稳定英文 `id`、
中文名、索引类别、查找结果和落宫。`long_life` 按子至亥索引；`ge_jiao`
按数据顺序；`four_kill` 按绝、墓、死、沐浴；`kong_wang`、`gu_xu` 各两项。
`guaqi` 是独立函数，不包含在 `ShenshaResult` 中。
`shensha_stem_ranges()` 返回十二段干神起止宿度的干/卦值、起止宿位
（`MansionPosition`，同时含古度与 360 度）和经过两宫，顺序与数据一致；
它只读派生数据，不依赖输入。

## 应用显示

七政四余整页左栏“神煞（规则）”显示空亡、孤虚、四煞、十二长生
（按子至亥分两行、每行 6 支，地支加完整阶段名）、隔角（八支一行）与
干神起止宿度（三行、每行 4 项，格式如“壬危6→室4”），下方注明“星格
绕排外环；神煞按落宫显示 99 表、十二长生与空亡/孤虚。”；选中流年时
该行改为说明另显流年神煞。全部 99 张神煞表
不再放在左栏，
而由盘圈神煞环按落宫显示：每宫先显示该支十二长生阶段，再显示 99 表中
落于该支的表名，最后显示该支的空亡/孤虚标记。视图
`shensha_ring_labels` 按
`ShenshaPlacement::branches` 将表名归入十二宫支，同一神煞落两宫时在两处
各出现一次，同一宫支内按表序保留；同宫多煞并排并用二维落位检查避免
重叠，每宫按标签数在 8.6–5.8 之间自适应字号。表值随年柱、节气月支与
时支变化；左栏不再绘制 99 表网格，
`shensha_tables` 仍保留格式化“值 → 落宫”文本供测试与后续面板使用。
左侧说明合并为两行。布局决定见
[ADR-0024](adr/0024-app-complete-shensha-tables.md)、
[ADR-0028](adr/0028-app-remaining-shensha-rules.md)、
[ADR-0053](adr/0053-app-star-pattern-summary.md) 与
[ADR-0055](adr/0055-qizheng-shensha-ring.md)、
[ADR-0056](adr/0056-shensha-ring-long-life-and-empty.md)、
[ADR-0057](adr/0057-qizheng-star-pattern-ring.md)；神煞环与轮盘
环层对齐由 ADR-0055 决定，99 表网格由它取代；ADR-0056 将本已存在于
领域结果的长生与空亡/孤虚加入环标签；ADR-0057 将神煞环收窄为
`0.63–0.775` 并在其外环带加入星格命中名，神煞标签内容与排版不变。
选中流年虚岁时，视图用推得的流年干支与本命月支、时支另算一次
`shensha()`，从 99 表中选出太岁、太阳、丧门、太阴、官符、死符、
岁破、龙德、白虎、天德、吊客、病符十二项（驾前），另按流年支取
红鸾、天喜、血刃、浮沉、解神、天哭、披头七项（驾后），在星格环与
大限环之间显示流年神煞环；驾前每项恰落一宫，驾后项可与驾前同宫，
同宫多标签沿宫弧单行排布。未选流年时不显示该环。驾前十二是应用显示
选择，不改变领域 99 表返回；第十位按 GoodStar 取天德（部分流派作
福德）。驾后七项取自《星学大成》卷三“总论驾后神煞歌”，不照搬
Java 的 36 项显示名单。决定见
[ADR-0073](adr/0073-qizheng-flow-year-shensha-ring.md) 与
[ADR-0078](adr/0078-qizheng-flow-after-shensha.md)。

七政四余整页在“神煞”与“说明”之间显示一行卦气：昼/夜生、起始卦宫、
所选光体宫、逆数步数、推干与禄宫。太阳/太阴宫支直接取自命盘中的
太阳/太阴落宫，不单独输入；昼夜由“时间/地点”面板的“昼夜（卦气）”
分段选择，默认昼生。应用后只更新卦气行，不改星盘、时支或四柱。
格式与示例见 [APP.md](APP.md)，布局决定见
[ADR-0023](adr/0023-app-guaqi-and-day-night.md)。

## 尚未实现

- `otherReadings` 中的其他说法；
- ~~神煞自动接入四柱历法层~~ 已由
  [ADR-0559](adr/0559-four-pillars-shensha-huayao-bridge.md) 提供领域桥接
  `shensha_input`/`shensha_at` 及四柱用时下的只读视图/LAP 状态（应用显式
  模式仍可用活动年/月/时柱，四柱历法层桥接要求显式启用四柱用时）；
- 神煞进入 `Chart`；应用整页左侧已有显式年柱/月支/时支下空亡、孤虚、
  四煞、十二长生、隔角与干神起止宿度，并可用 `[`/`]`、
  `,`/`.` 步进年柱/月支；尚无直接输入/选择器。全部 99 表及十二长生、
  空亡/孤虚已按落宫显示于盘圈神煞环；干神起止宿度在界面显示十二段起止
  宿度，每段经过的两宫由领域 `placement` 给出；
  应用已显示卦气，但日月宫取自命盘、昼夜为显式输入，不由地点/升落
  自动推算。
- Java 流年神煞的完整 66/36 显示名单、按实际当前日期/月日计算的第二
  条 99 表全量环与流年星体；当前在选中流年虚岁时显示十二驾前与七驾后
  共 19 项流年神煞（ADR-0073、ADR-0078）。

## 验证

- `qizheng.ganzhi` 核对全部 60 个六十甲子序号与纳音；
- `qizheng.shensha` 核对 99 张表的顺序、五种索引与取值类型，使用
  甲子年寅月子时与癸亥年午月未时两组输入核对代表表值；
- 核对十二干神各自的两宫与经过顺序、地支单宫、空值与非法取值的空落宫，
  并核对 99 张表的 `placement` 与 `shensha_palaces` 一致；
- 核对 `shensha_stem_ranges()` 的 12 项顺序、干/卦名、起止宿度与落宫
  顺序（含古度与 360 度换算）；
- 核对卦气两则《张果星宗》算例、十个年干的卦宫/禄勋映射、卦气结果字段
  与非法年干/宫位输入；
- 核对空值、十二长生、隔角、四煞宫度的古度/现代度换算、空亡与孤虚；
- 核对非法年柱、非法枚举与名称辅助函数。
- `qizheng.app` 核对卦气默认昼生、夜生切换及 `guaqi_text` 在日月宫不同
  时的取宫与格式化；并核对 99 张表的数量、关键索引/取值与盘圈神煞环的
  落宫分组、同宫多煞顺序、每宫十二长生阶段与空亡/孤虚标签，以及十二
  长生、隔角、干神起止宿度的格式化文本；另核对流年 1 岁与 15 岁的
  十二项流年神煞按宫支落位及未选流年时为空；LAP 真实点击见
  [APP.md](APP.md)。

## 数据与许可

GoodStar `qizheng-data` v1.0.0，文件
[`third_party/goodstar/shensha.json`](../third_party/goodstar/shensha.json)，
SHA-256
`278852fd5e059529dec2fab573fa3d401235a6cac3bcab533c5a677fb13c49bc`，
CC BY 4.0，署名 GoodStar（<https://goodstar.app>）并注明修改。
派生表 [`src/goodstar_shensha.inc`](../src/goodstar_shensha.inc) 由
[`tools/generate_goodstar_shensha.py`](../tools/generate_goodstar_shensha.py)
生成；表值转成类型化编码，表元数据与 longLife、geJiao、fourKill、
stemRanges，以及卦气年干→卦宫映射与禄勋支未改义。
版本、修改与第三方许可见 [GOODSTAR-DATA.md](GOODSTAR-DATA.md)、
[NOTICE.md](../NOTICE.md)；决定见
[ADR-0010](adr/0010-shensha-tables-and-rules.md) 与
[ADR-0011](adr/0011-stem-ranges-and-palace-placement.md) 与
[ADR-0014](adr/0014-guaqi-counting-and-independent-api.md)。
