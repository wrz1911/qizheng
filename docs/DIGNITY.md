# 庙旺与升殿

本文记录庙旺表、独立升殿状态、多状态语义、公共 API 与验证边界。

## 数据与状态

数据来自 GoodStar `qizheng-data` v1.0.0 的
[`dignity.json`](../third_party/goodstar/dignity.json)（CC BY 4.0）。
表中每个状态是一组“星名 → 宫支”的映射，共六种状态：

```text
垣、庙、旺、乐、喜、怒
```

原始文件在 `states[].sources` 中保留了所据古籍的原文、卷次和链接；例如
垣、庙、旺的条目引《张果星宗》《星学大成》的“入垣”“入庙”“乘旺”歌诀。
`.inc` 派生表只把这些映射转成宫支位掩码，映射关系本身不变。

在这六种宫支表状态之外，领域层另设第七种 `DignityState::Dian`（殿），
按宿度判定升殿，不由 `dignity.json` 提供。公开规则区分入垣与升殿：
入垣只要求到本宫；升殿须落在本星的度下，即星所在宿的宿度主等于
本星。例如“子宫太阴在危度为升殿，在虚、女度即非升殿”。由此：

- 日升殿：房、虚、昴、星；
- 月升殿：心、危、毕、张；
- 水升殿：箕、壁、参、轸；
- 金升殿：亢、牛、娄、鬼；
- 火升殿：尾、室、觜、翼；
- 木升殿：角、斗、奎、井；
- 土升殿：氐、女、胃、柳；
- 四余没有宿度主，不升殿。

`DignityState` 的顺序为垣、庙、旺、乐、喜、怒、殿，
`kDignityStateCount = 7`；前六种仍是 GoodStar 宫支表状态，殿是独立的
宿度状态。

## 查表口径

- 两参数 `dignity_set(body, palace)` 以某星曜所在的**宫支**查表，
  只返回六种宫支表状态，不含殿；
- 三参数 `dignity_set(body, palace, mansion)` 先取上述六种状态，再以
  星所在**宿**的宿度主是否等于本星判断是否加殿；输入是 `ChartBody`、
  `EarthlyBranch` 与 `Mansion`；
- 两参数不以宿度、命宫、身宫、人事宫名或宫位强弱判断；
- 同一星在同一宫可以同时有多个状态。原表确有重叠，例如：
  - 土在子：垣、庙、乐；
  - 火在卯：垣、庙、乐；
  - 木在亥：垣、庙、旺、乐；
  - 日在戌：庙、旺；
  - 金在卯：怒。
- 殿可与宫支表状态并存，例如日在午宫星宿为垣、乐、殿；月在子宫
  危宿只升殿；月在子宫虚、女宿不升殿。
- **本库不设状态优先级**，`DignitySet` 保留全部匹配状态；不把“庙”压过
  “旺”，也不根据数量、五行或宫位自行加权。调用方若需要排序或其他取舍，
  应在其规则层显式定义，而不是由查表函数隐式决定。

## 公共 API

```cpp
enum class DignityState {
    Yuan, Miao, Wang, Le, Xi, Nu, Dian,
};

struct DignitySet {
    std::uint8_t states = 0;

    [[nodiscard]] constexpr bool contains(DignityState state) const noexcept;
    [[nodiscard]] constexpr bool empty() const noexcept;
    [[nodiscard]] constexpr std::uint8_t mask() const noexcept;
};

[[nodiscard]] std::expected<DignitySet, std::string>
dignity_set(ChartBody body, EarthlyBranch palace);

[[nodiscard]] std::expected<DignitySet, std::string>
dignity_set(ChartBody body, EarthlyBranch palace, Mansion mansion);

[[nodiscard]] std::string_view dignity_name(DignityState state) noexcept;
```

`DignitySet` 的 bit 顺序与枚举一致：垣、庙、旺、乐、喜、怒、殿。
两参数重载遇到无效 `ChartBody` 或 `EarthlyBranch`、三参数重载还遇到
无效 `Mansion` 时返回错误；`dignity_name` 遇到无效状态返回空串。

## 排盘与应用集成

- `ChartBodyPosition::dignities` 保存该星曜在本宫的全部庙旺状态；
  `build_chart` 在确定每曜宫支后调用两参数 `dignity_set` 填入，因此仍是
  六种宫支表状态；殿尚未进入 `Chart`。
- 应用首版在右侧十一曜表新增“庙旺”列，状态按
  垣、庙、旺、乐、喜、怒、殿的顺序用“·”连接；由于 `Chart` 不含殿，
  现有页面仍只显示前六种，没有匹配时显示“—”。
- 示例盘（时支戌、默认真交点、太阴为身）：
  - 火在卯：垣·庙·乐；
  - 木在未：旺·喜；
  - 月在卯：喜；
  - 金在卯：怒；
  - 计在亥：庙；
  - 日、水、土、罗、孛、炁在示例宫位无匹配。

## 验证

- `qizheng.dignity` 直接核对六种宫支表状态、多状态重叠、空集与非法枚举
  输入；另核对殿的名称与全量“11 曜 × 12 宫 × 28 宿”组合：三参数结果
  必须等于两参数结果再按宿度主是否等于本星加殿；
- 公开算例：太阴在子宫危宿升殿，在子宫虚、女宿不升殿；日在午宫星宿
  为垣、乐、殿，日在午宫角宿不升殿；罗睺在午宫星宿不升殿；
- `qizheng.chart`、`qizheng.chart_jpl` 核对示例盘的宫位与庙旺集合；
- `qizheng.app` 核对十一曜表中的庙旺字符串和场景节点；
- 真实 Wayland 快照已检查“庙旺”列的显示。

## 尚未实现

- 庙旺强弱、加权及其与大限、恩难、化曜、神煞、星格的进一步组合；
- 把殿接入 `Chart`、应用庙旺列或 LAP；
- 除升殿外的其他宿度/宫位派生庙旺判定；
- 其他古籍或流派的庙旺异说（原数据中的资料边界见 JSON 的
  `states[].sources` 及其 `note` 子字段）。

## 升殿依据

- 入垣只到本宫、升殿须分度下的说明，以及“子宫太阴在危度为升殿”的
  算例，见《新刊理气详辩纂要三台便览通书正宗》：
  <https://www.shidianguji.com/mid-page/7555622386302943283>；
- 本仓库既有“星所在宿的度主等于该星自身”的升殿判定，见
  [ADR-0120](adr/0120-qizheng-star-patterns-house-lords-dignity.md)；
  宿度主映射沿用 [ADR-0067](adr/0067-qizheng-mansion-ruler-labels.md)；
- 本库只按公开规则自行编码，不复制第三方的代码、数据表、字符串表
  或资源。

## 数据与许可

GoodStar `qizheng-data` v1.0.0，文件
[`third_party/goodstar/dignity.json`](../third_party/goodstar/dignity.json)，
SHA-256
`8e638cf71125c224c0c82926f1fb2eae615d4c6981cff3cfa2d33a3512bd59fc`，
CC BY 4.0，署名 GoodStar（<https://goodstar.app>）并注明修改。
派生表 [`src/goodstar_dignity.inc`](../src/goodstar_dignity.inc) 由
[`tools/generate_goodstar_dignity.py`](../tools/generate_goodstar_dignity.py)
生成。版本、来源、修改说明与第三方许可见
[GOODSTAR-DATA.md](GOODSTAR-DATA.md) 与 [NOTICE.md](../NOTICE.md)。
