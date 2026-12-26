# 恩难

本文记录 GoodStar 恩难关系表的数据范围、四余继承规则、公共 API 与边界。

## 数据与范围

数据来自 GoodStar `qizheng-data` v1.0.0 的
[`life-helpers.json`](../third_party/goodstar/life-helpers.json)（CC BY 4.0）。
文件标题为“用恩仇难”，但 `rows` 只包含恩、难两类、共 11 行，且只以七政为
本星。关系定义中另有“余星随正曜”一条，其原书记载水之余为孛、
木之余为炁、火之余为罗、土之余为计。原表所据《张果星宗》也把
“生我者”定为恩星、“克我者”定为难星。

原表实际列出的关系为：

| 本星 | 恩 | 难 |
|---|---|---|
| 日 | 金、水 | 木、炁 |
| 月 | — | 土、计 |
| 水 | 金 | — |
| 金 | 土、计 | 火、罗 |
| 火 | 木、炁 | 水、孛 |
| 木 | 水、孛 | — |
| 土 | 火、罗 | 木、炁 |

原表没有“用”“仇”行，也没有给未列出的恩、难组合提供替代值。

## 查表口径

- 输入为一颗本星，返回它的恩星集合和难星集合；
- 七政直接查表；四余按正曜继承：
  - `YueBei` 孛 → 水，`ZiQi` 炁 → 木，`LuoHou` 罗 → 火，
    `JiDu` 计 → 土；
- 原表没有的条目/组合保持为空集，不从五行、其他星或反向关系推演；
- 目标星曜可以使用七政或四余；位集合按枚举 `ChartBody` 的位序保存，
  不保留 JSON 数组的书写顺序；
- 本版只实现数据中的“恩”“难”，不实现“用”“仇”。
- 命宫恩用仇难的五行生克推导另见 [WUXING.md](WUXING.md)；它不回填
  本表，也不改变 `helper_set` 的返回值。

## 公共 API

```cpp
enum class HelperKind {
    En,   // 恩
    Nan,  // 难
};

struct HelperSet {
    std::uint16_t en = 0;
    std::uint16_t nan = 0;

    [[nodiscard]] constexpr std::uint16_t mask(HelperKind kind) const noexcept;
    [[nodiscard]] constexpr bool contains(HelperKind kind,
                                          ChartBody star) const noexcept;
    [[nodiscard]] constexpr bool empty(HelperKind kind) const noexcept;
};

[[nodiscard]] std::string_view helper_name(HelperKind kind) noexcept;

[[nodiscard]] std::expected<HelperSet, std::string>
helper_set(ChartBody star);
```

`helper_set` 对无效星曜返回错误；`helper_name` 对无效关系返回空串。
`HelperSet` 不按优先级或数量排序，调用方按需要查询成员。

## 示例

- 日：恩为金、水，难为木、炁；
- 月：恩为空，难为土、计；
- 火：恩为木、炁，难为水、孛；
- 罗（火之余）：恩、难同火；
- 计（土之余）：恩、难同土。

## 验证

- `qizheng.helper` 核对七政全部恩、难集合，月/水/木的缺项为空；
- 核对四余分别继承水/木/火/土的关系；
- 核对关系名称、无效星曜、非法枚举输入与空集合行为。

## 尚未实现

- “用”“仇”类别：数据文件没有对应行；命宫恩用仇难的独立五行推导见
  [WUXING.md](WUXING.md)，本表仍不自动补齐；
- 恩难的强弱、主次、加权及其与其他规则的组合；
- 应用界面的恩难详情面板 — 当前数据只在领域库中提供；
- 其他古籍异说的恩难关系。

## 数据与许可

GoodStar `qizheng-data` v1.0.0，文件
[`third_party/goodstar/life-helpers.json`](../third_party/goodstar/life-helpers.json)，
SHA-256
`220f6fea944551a1b380dc9168865850f75fc74dfad678ae4c3a7ee9bf0ab0ea`，
CC BY 4.0，署名 GoodStar（<https://goodstar.app>）并注明修改。
派生表 [`src/goodstar_helpers.inc`](../src/goodstar_helpers.inc) 由
[`tools/generate_goodstar_helpers.py`](../tools/generate_goodstar_helpers.py)
生成。原书出处见该 JSON 的 `relations[].sources` 与 `rows[].sources`，
主要引《张果星宗》《星学大成》。版本、修改与第三方许可见
[GOODSTAR-DATA.md](GOODSTAR-DATA.md) 与 [NOTICE.md](../NOTICE.md)。
