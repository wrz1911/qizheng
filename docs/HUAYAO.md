# 化曜

本文记录化曜表的来源、输入、年柱纳音、公共 API 与尚未实现的部分。

## 数据

数据来自 GoodStar `qizheng-data` v1.0.0：

- [`huayao.json`](../third_party/goodstar/huayao.json)：化曜本表（CC BY 4.0）；
- [`shensha.json`](../third_party/goodstar/shensha.json)：神煞表（CC BY 4.0），
  化曜只用其中的“禄勋”（`luxun`）和“驿马”（`yima`）两表；神煞本表的
  其余表与规则见 [SHENSHA.md](SHENSHA.md)。

`huayao.json` 含：

- 18 个年干化曜行：天禄、天暗、天福、天耗、天荫、天贵、天刑、天印、
  天囚、天权、食神、伤官、偏才、正财、七杀、天官、枭神、印绶；
- 24 张其余化曜表：
  - 年干 10 张：文星、魁星、官星、生官、印星、催官、禄神、喜神、
    科名、天嗣；
  - 年支 6 张：爵星、天马、地驿、血支、血忌、产星；
  - 节气月支 1 张：值难；
  - 命宫地支 1 张：地纬；
  - 年干 × 命宫地支 6 张：职元、局主、天经、天元、地元、人元；
- 四条规则：科甲、寿元、禄元、马元；
- `xiong` 把天刑、天囚、天暗、天耗四行标为年干化曜中的凶曜。

“禄神”表甲年为“木孛”，即木星与月孛两颗；其余表值均为单一星名。
本库将该值保存为星曜集合，不丢弃第二颗星。

## 输入

`HuayaoInput` 要求：

- `year_stem`、`year_branch`：年柱的天干、地支；两者必须组成合法的
  六十甲子组合（阴阳相同），否则返回错误；
- `month_branch`：**节气月**的月支，不是农历月支；
- `life_branch`：命宫地支。

`qizheng::four_pillars` 现可由地方民用时推算四柱与节气月（见
[SIZHU.md](SIZHU.md)）；`HuayaoInput` 本身仍保持显式的年柱、月支与命宫支
字段，但可直接用领域桥接 API 从四柱历法层生成
（[ADR-0559](adr/0559-four-pillars-shensha-huayao-bridge.md)）：

- `huayao_input(const FourPillars&, EarthlyBranch life_branch)`：取年柱干、
  年柱支、节气月支，`life_branch` 取显式传入的命宫地支并原样保留（命宫支
  不属于四柱，不以月支代替；也不推命宫天干）；
- `huayao_at(const CivilDateTime&, EarthlyBranch life_branch,
  FourPillarsOptions = {})`：依次执行 `four_pillars` → `huayao_input` →
  `huayao`，沿用立春换年、十二节换月、北京时间节气与年份 2..3000 口径；
  日柱、时柱与晚子时规则均不影响结果。

`huayao.json` 没有使用 `sixtyCycle` 或
`monthBranchHourBranch` 两种索引；本实现只覆盖数据实际使用的五种索引。

表索引规则：

- 年干：甲至癸，序号 0..9；
- 年支、节气月支、命宫地支：子至亥，序号 0..11；
- 年干 × 命宫地支：`年干序号 × 12 + 命宫地支序号`，共 120 项。

## 年柱纳音

`nayin_element(stem, branch)` 返回年柱的纳音五行，用于寿元。

- 干支阴阳不同、枚举报错、非六十甲子组合时返回错误；
- 六十甲子纳音表在实现内部通过 tyme4cpp 1.2.1 的 `SixtyCycle` 纳音名取得，
  公共头不暴露 tyme 类型；`qizheng_core` 以 PRIVATE 方式链接 tyme4cpp；
- 测试用独立的三十组纳音五行表核对全部 60 个合法干支组合。

寿元规则把纳音五行直接换成星：木→木星、火→火星、土→土星、
金→金星、水→水星。GoodStar 所引《星学大成》的例子为“甲子生人纳音是金
即金星”。

## 四条规则

1. **科甲**：取命宫对宫地支所配之曜；
2. **寿元**：取年柱纳音五行之星；
3. **禄元**：年干查神煞“禄勋”表得地支，再配地支配曜；
4. **马元**：年支查神煞“驿马”表得地支，再配地支配曜。

科甲、禄元、马元共用的地支配曜，按 `huayao.json` 规则原文：

```text
子丑土，寅亥木，卯戌火，辰酉金，巳申水，午日，未月
```

生成器还核对《张果星宗》“禄元：木火水日水日水金木土”的十干结果与
“禄勋”表加地支配曜一致。

## 公共 API

```cpp
enum class HeavenlyStem { Jia, Yi, Bing, Ding, Wu, Ji, Geng, Xin, Ren, Gui };
enum class WuXing { Wood, Fire, Earth, Metal, Water };

[[nodiscard]] std::expected<WuXing, std::string>
nayin_element(HeavenlyStem stem, EarthlyBranch branch);

struct ChartBodySet {
    std::uint16_t bits = 0;

    [[nodiscard]] constexpr bool contains(ChartBody body) const noexcept;
    [[nodiscard]] constexpr bool empty() const noexcept;
    [[nodiscard]] constexpr std::uint16_t mask() const noexcept;
};

struct HuayaoRowEntry {
    std::string_view name;
    ChartBodySet stars;
    bool inauspicious = false;
};

struct HuayaoEntry {
    std::string_view name;
    ChartBodySet stars;
};

struct HuayaoResult {
    std::array<HuayaoRowEntry, kHuayaoRowCount> rows{};
    std::array<HuayaoEntry, kHuayaoTableCount> tables{};
    std::array<HuayaoEntry, kHuayaoRuleCount> rules{};
};

struct HuayaoInput {
    HeavenlyStem year_stem = HeavenlyStem::Jia;
    EarthlyBranch year_branch = EarthlyBranch::Zi;
    EarthlyBranch month_branch = EarthlyBranch::Zi;
    EarthlyBranch life_branch = EarthlyBranch::Zi;
};

[[nodiscard]] std::expected<HuayaoResult, std::string>
huayao(const HuayaoInput& input);

[[nodiscard]] std::expected<HuayaoInput, std::string>
huayao_input(const FourPillars& pillars, EarthlyBranch life_branch);

[[nodiscard]] std::expected<HuayaoResult, std::string>
huayao_at(const CivilDateTime& local_civil_time, EarthlyBranch life_branch,
          FourPillarsOptions options = {});
```

`rows`、`tables`、`rules` 的顺序与 GoodStar JSON 一致。`inauspicious` 只表示
数据 `xiong` 列出的四行；false 不代表吉，也不代表其他表已判定为吉。

## 应用显示

七政四余整页右栏按当前年柱、节气月支与命宫支常显显示：

- 十八个年干化曜（三列）；
- 其余二十四张化曜表（六列四行，逐表列出表名与星曜）；
- 化曜四规则：科甲、寿元、禄元、马元。

多星值以“·”连接，例如甲年“禄神”显示为“木·孛”。二十四表不设
“摘要/完整”切换，也不使用弹层；布局决定见
[ADR-0022](adr/0022-app-complete-huayao-tables.md)。

## 验证

- `qizheng.ganzhi` 核对十天干、五行名称、全部 60 个合法干支的纳音，
  以及非法干支、非法枚举；
- `qizheng.huayao` 核对 18 行、24 表、4 条规则的名称与顺序；用甲子年、
  寅月、命宫寅与癸亥年、午月、命宫未两组输入覆盖五种索引；
- 核对“禄神”甲年的木、孛双星，四凶标记，四条规则及非法输入。
- `qizheng.app` 核对默认示例（甲子年、寅月、命宫申）全部 24 表的名称与
  取值（含“木·孛”），并核对第二组年柱/月支下部分表值。

## 尚未实现

- ~~化曜自动接入四柱历法层~~ 已由
  [ADR-0559](adr/0559-four-pillars-shensha-huayao-bridge.md) 提供领域桥接
  `huayao_input`/`huayao_at`（命宫支 `life_branch` 仍需显式传入，应用侧
  取命盘 `life.palace`）及四柱用时下的只读视图/LAP 状态；
- 化曜进入 `Chart`；应用整页右侧已显示十八年干化曜、24 张表与四规则，
  可用 `[`/`]`、`,`/`.` 步进年柱/月支或填写四柱用时；尚无应用内直接
  输入/选择器。
- `otherReadings` 中的其他说法；
- 化曜吉凶的进一步判断、加权或强弱。

## 数据与许可

GoodStar `qizheng-data` v1.0.0：

- `third_party/goodstar/huayao.json`，SHA-256
  `70d251e26dadbd842940406d88ba372b467ace8096b5bedf5287ed77c246b474`；
- `third_party/goodstar/shensha.json`，SHA-256
  `278852fd5e059529dec2fab573fa3d401235a6cac3bcab533c5a677fb13c49bc`。

均为 CC BY 4.0，署名 GoodStar（<https://goodstar.app>）并注明修改。
派生表 [`src/goodstar_huayao.inc`](../src/goodstar_huayao.inc) 由
[`tools/generate_goodstar_huayao.py`](../tools/generate_goodstar_huayao.py)
生成，只把星名转成星曜掩码、地支转成索引；关系和取值未改动。
原书出处见两文件的 `sources`，主要引《张果星宗》《星学大成》。
版本、修改与第三方许可见 [GOODSTAR-DATA.md](GOODSTAR-DATA.md)、
[NOTICE.md](../NOTICE.md)；决定见 [ADR-0009](adr/0009-huayao-and-nayin.md)。
