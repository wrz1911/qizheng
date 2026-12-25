# 庙旺

本文记录庙旺表的来源、六状态划分、多状态语义、公共 API 与验证边界。

## 数据与六种状态

数据来自 GoodStar `qizheng-data` v1.0.0 的
[`dignity.json`](../third_party/goodstar/dignity.json)（CC BY 4.0）。
表中每个状态是一组“星名 → 宫支”的映射，共六种状态：

```text
垣、庙、旺、乐、喜、怒
```

原始文件在 `states[].sources` 中保留了所据古籍的原文、卷次和链接；例如
垣、庙、旺的条目引《张果星宗》《星学大成》的“入垣”“入庙”“乘旺”歌诀。
`.inc` 派生表只把这些映射转成宫支位掩码，映射关系本身不变。

## 查表口径

- 以某星曜所在的**宫支**查表；输入是 `ChartBody` 与 `EarthlyBranch`；
- 不以宿度、命宫、身宫、人事宫名或宫位强弱判断；
- 同一星在同一宫可以同时有多个状态。原表确有重叠，例如：
  - 土在子：垣、庙、乐；
  - 火在卯：垣、庙、乐；
  - 木在亥：垣、庙、旺、乐；
  - 日在戌：庙、旺；
  - 金在卯：怒。
- **本库不设状态优先级**，`DignitySet` 保留全部匹配状态；不把“庙”压过
  “旺”，也不根据数量、五行或宫位自行加权。调用方若需要排序或其他取舍，
  应在其规则层显式定义，而不是由查表函数隐式决定。

## 公共 API

```cpp
enum class DignityState {
    Yuan, Miao, Wang, Le, Xi, Nu,
};

struct DignitySet {
    std::uint8_t states = 0;

    [[nodiscard]] constexpr bool contains(DignityState state) const noexcept;
    [[nodiscard]] constexpr bool empty() const noexcept;
    [[nodiscard]] constexpr std::uint8_t mask() const noexcept;
};

[[nodiscard]] std::expected<DignitySet, std::string>
dignity_set(ChartBody body, EarthlyBranch palace);

[[nodiscard]] std::string_view dignity_name(DignityState state) noexcept;
```

`DignitySet` 的 bit 顺序与枚举一致：垣、庙、旺、乐、喜、怒。
`dignity_set` 遇到无效 `ChartBody` 或无效 `EarthlyBranch` 时返回错误；
`dignity_name` 遇到无效状态返回空串。

## 排盘与应用集成

- `ChartBodyPosition::dignities` 保存该星曜在本宫的全部庙旺状态；
  `build_chart` 在确定每曜宫支后填入，仅由星曜与宫支决定。
- 应用首版在右侧十一曜表新增“庙旺”列，状态按
  垣、庙、旺、乐、喜、怒的顺序用“·”连接；没有匹配时显示“—”。
- 示例盘（时支戌、默认真交点、太阴为身）：
  - 火在卯：垣·庙·乐；
  - 木在未：旺·喜；
  - 月在卯：喜；
  - 金在卯：怒；
  - 计在亥：庙；
  - 日、水、土、罗、孛、炁在示例宫位无匹配。

## 验证

- `qizheng.dignity` 直接核对六种状态、多状态重叠、空集与非法枚举输入；
- `qizheng.chart`、`qizheng.chart_jpl` 核对示例盘的宫位与庙旺集合；
- `qizheng.app` 核对十一曜表中的庙旺字符串和场景节点；
- 真实 Wayland 快照已检查“庙旺”列的显示。

## 尚未实现

- 庙旺强弱、加权及其与大限、恩难、化曜、神煞、星格的进一步组合；
- 按宿度或宫位强弱进一步派生的庙旺判定；
- 其他古籍或流派的庙旺异说（原数据中的资料边界见 JSON 的
  `states[].sources` 及其 `note` 子字段）。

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
