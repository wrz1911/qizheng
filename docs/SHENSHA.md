# 神煞

本文记录神煞表的来源、取值类型、输入、已实现规则与尚未实现的部分。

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

本仓库已实现全部 99 张表的查表，以及十二长生、隔角、四煞宫度、空亡、
孤虚五条规则。“干神起止宿度”和“卦气”尚未实现，见下文。

## 表取值与类型

`ShenshaValue` 保留取值的类别和序号：

- `Kind::Branch`：地支；
- `Kind::Stem`：天干；
- `Kind::Trigram`：卦名；
- `Kind::None`：数据中的空值。

`branch()`、`stem()`、`trigram()` 分别返回对应类型（不匹配时为空），
`name()` 返回“子”“甲”“巽”等名称，空值返回空串。表中出现的天干、卦名
不会在查表时被擅自换算成宫位。

## 输入

`ShenshaInput` 要求：

- `year_stem`、`year_branch`：年柱的天干、地支，必须组成合法的六十甲子
  组合，否则报错；
- `month_branch`：节气月支；
- `hour_branch`：时支。

本库当前不由公历/农历时刻推算四柱、节气月或时支。`shensha.json` 没有使用
`lifeBranch` 或 `yearStemLifeBranch` 索引；本实现只覆盖数据实际使用的五种
索引。

## 五条已实现规则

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

struct ShenshaTableEntry {
    std::string_view id;
    std::string_view name;
    ShenshaIndex index = ShenshaIndex::YearStem;
    ShenshaValue value;
};

enum class LongLifeStage { ChangSheng, MuYu, /* ... */ Yang };
enum class FourKillStage { Jue, Mu, Si, MuYu };

struct FourKillPosition {
    FourKillStage stage = FourKillStage::Jue;
    MansionPosition position;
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

[[nodiscard]] std::expected<ShenshaResult, std::string>
shensha(const ShenshaInput& input);
```

`tables` 的 99 项顺序与 GoodStar JSON 一致；每项同时返回稳定英文 `id`、
中文名、索引类别和查找结果。`long_life` 按子至亥索引；`ge_jiao` 按数据
顺序；`four_kill` 按绝、墓、死、沐浴；`kong_wang`、`gu_xu` 各两项。

## 尚未实现

- **干神起止宿度**（`stemRanges`）：需要把天干/卦名取值映射到具体宫位；
  当前只返回表值，不把干神值落到经过的宫；
- **卦气**（`guaqi`）：需要昼生/夜生的太阳或太阴所在宫以及年干推干后的
  禄宫；`逆数`的计数口径仍需确认，暂不实现；
- `otherReadings` 中的其他说法；
- 四柱、节气月与时支的历法推算；
- 神煞进入 `Chart` 或应用界面；当前应用没有年柱、月支输入与神煞面板。

## 验证

- `qizheng.ganzhi` 核对全部 60 个六十甲子序号与纳音；
- `qizheng.shensha` 核对 99 张表的顺序、五种索引与取值类型，使用
  甲子年寅月子时与癸亥年午月未时两组输入核对代表表值；
- 核对空值、十二长生、隔角、四煞宫度的古度/现代度换算、空亡与孤虚；
- 核对非法年柱、非法枚举与名称辅助函数。

## 数据与许可

GoodStar `qizheng-data` v1.0.0，文件
[`third_party/goodstar/shensha.json`](../third_party/goodstar/shensha.json)，
SHA-256
`278852fd5e059529dec2fab573fa3d401235a6cac3bcab533c5a677fb13c49bc`，
CC BY 4.0，署名 GoodStar（<https://goodstar.app>）并注明修改。
派生表 [`src/goodstar_shensha.inc`](../src/goodstar_shensha.inc) 由
[`tools/generate_goodstar_shensha.py`](../tools/generate_goodstar_shensha.py)
生成；表值转成类型化编码，表元数据与三条规则的结构化数据未改义。
版本、修改与第三方许可见 [GOODSTAR-DATA.md](GOODSTAR-DATA.md)、
[NOTICE.md](../NOTICE.md)；决定见 [ADR-0010](adr/0010-shensha-tables-and-rules.md)。
