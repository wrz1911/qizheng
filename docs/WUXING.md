# 五行生克与命宫恩用仇难

本文记录 `qizheng::Core` 中五行相生/相克、五曜四余五行与命宫恩用仇难的
领域 API。它是按公开七政命宫规则推导的一套接口，不是对 GoodStar
`life-helpers.json` 恩难表的回填或替换；两套口径的关系见下文。

## 公开规则

- 五行相生：木生火、火生土、土生金、金生水、水生木；
- 五行相克：木克土、土克水、水克火、火克金、金克木；
- 七政恩用仇难：生我者为恩，我生者为用，我克者为仇，克我者为难；
- 五曜五行：水星水、金星金、火星火、木星木、土星土；四余随正曜：
  罗睺火、计都土、月孛水、紫气木。日、月不在普通五行表内：午、未
  两宫分别以太阳、太阴的命宫专表处理；
- 普通命宫五行：子、丑属土，寅、亥属木，卯、戌属火，辰、酉属金，
  巳、申属水。午为太阳位、未为太阴位。

公开讲义列出的各命宫恩用仇难为：

| 命宫 | 本位 | 恩（生我） | 用（我生） | 仇（我克） | 难（克我） |
|---|---|---|---|---|---|
| 子、丑 | 土 | 火、罗 | 金 | 水、孛 | 木、炁 |
| 寅、亥 | 木 | 水、孛 | 火、罗 | 土、计 | 金 |
| 卯、戌 | 火 | 木、炁 | 土、计 | 金 | 水、孛 |
| 辰、酉 | 金 | 土、计 | 水、孛 | 木、炁 | 火、罗 |
| 巳、申 | 水 | 金 | 木、炁 | 火、罗 | 土、计 |
| 午 | 太阳 | 金、水 | 火、罗 | 土、计 | 木、炁 |
| 未 | 太阴 | 金 | 木、炁 | 火、罗 | 土、计 |

表中星曜单字沿用本仓库 `chart_body_name` 的简称：水为水星、金为金星、
火为火星、木为木星、土为土星、罗为罗睺、计为计都、孛为月孛、炁为
紫气。表内不含日、月，也不列同我（比和）类别。普通十宫的恩用仇难
由宫五行与五曜四余五行按相生/相克求出；午、未宫按上表的太阳/太阴
专表直接给出。

## 公共 API

头文件为 `qizheng/wuxing.hpp`，实现位于 `qizheng_core`。

```cpp
enum class WuXingRelation {
    En,    // 生我
    Yong,  // 我生
    Chou,  // 我克
    Nan,   // 克我
};

[[nodiscard]] std::string_view
wuxing_relation_name(WuXingRelation relation) noexcept;

[[nodiscard]] bool wuxing_generates(WuXing from, WuXing to) noexcept;
[[nodiscard]] bool wuxing_overcomes(WuXing from, WuXing to) noexcept;

struct WuXingRelationSet {
    std::uint16_t en = 0;
    std::uint16_t yong = 0;
    std::uint16_t chou = 0;
    std::uint16_t nan = 0;

    [[nodiscard]] constexpr std::uint16_t
    mask(WuXingRelation relation) const noexcept;
    [[nodiscard]] constexpr bool
    contains(WuXingRelation relation, ChartBody star) const noexcept;
    [[nodiscard]] constexpr bool
    empty(WuXingRelation relation) const noexcept;

    friend constexpr bool operator==(WuXingRelationSet,
                                     WuXingRelationSet) noexcept = default;
};

[[nodiscard]] std::optional<WuXing>
chart_body_wuxing(ChartBody body) noexcept;

[[nodiscard]] std::optional<WuXing>
life_palace_wuxing(EarthlyBranch life_palace) noexcept;

[[nodiscard]] std::expected<WuXingRelationSet, std::string>
life_palace_wuxing_relations(EarthlyBranch life_palace);
```

- `wuxing_generates` / `wuxing_overcomes` 给出五行相生、相克判断；
  无效枚举报 false。`wuxing_relation_name` 返回“恩”“用”“仇”“难”，
  无效枚举报空串；
- `chart_body_wuxing` 只映射五曜四余的五行；日、月与无效星曜返回空值；
- `life_palace_wuxing` 给出普通十宫的五行；午、未与无效宫支返回空值；
- `life_palace_wuxing_relations` 给出十二宫的恩用仇难位集合。集合位序
  与 `ChartBody` 一致，`contains` 按星曜查询，`mask`/`empty` 按关系
  查询；无效宫支返回错误，错误带 `life palace wuxing` 上下文。

## 与恩难表的关系

`helper_set`（见 [HELPERS.md](HELPERS.md)）仍只返回 GoodStar
`life-helpers.json` 中已有的恩、难两行；本模块的回填或推导不改变它：

- `helper_set` 以本星为键，只含恩、难，原表缺失项保持空集；
- `life_palace_wuxing_relations` 以命宫宫支为键，给出恩、用、仇、难四类，
  并按公开命宫表补齐原表没有的行；午、未使用日、月专表，而不是把
  日、月当作普通五行星；
- 对每个宫支，`helper_set(branch_ruler(宫支))` 中已有的恩、难集合都是
  新接口对应集合的子集；两者冲突时以各自口径为准，不能相互覆盖。
  例如：未宫的 `helper_set(Moon)` 没有恩行，本模块给出恩为金；寅亥的
  `helper_set(Jupiter)` 没有难行，本模块给出难为金；巳申的
  `helper_set(Mercury)` 没有难行，本模块给出难为土、计。

`docs/HELPERS.md` 的“不把恩难表与五行生克自动互推”决定仍然有效：本模块
是独立的命宫推导 API，不是 `helper_set` 的内部补行逻辑，也不把
`helper_set` 的结果反写进五行表。

## 验证

- `qizheng.helper` 核对五行相生/相克的 25 组元素对、关系名称、五曜四余
  五行、普通十宫五行、十二宫全部恩用仇难位集合，以及日、月不进入
  位集合；
- 对每个宫支，核对既有恩难表的非空恩、难集合是新接口对应集合的子集；
- 覆盖无效元素、星曜、宫支、关系枚举，空集合的 `mask`/`contains`/
  `empty` 行为，以及午宫太阳专表与未宫太阴专表。

## 尚未实现

- 四时宜忌、节气当令用星、恩用仇难强弱与主次；
- “恩受制”“仇伤恩”“克难生恩”等组合判断；
- 变五行、十干化禄与天星择日中的坐山化气五行；
- 把命宫恩用仇难接入 `Chart`、星格、应用界面或 LAP。

## 依据

- “生我者为恩，克我者为难，我克者为仇，我生者为用”及十二命宫恩用仇难
  表，见《七政四余天星择日高级班授课讲义》的公开转载：
  <http://www.secmail360.cn/e/a-3748.html>；
  《果老星宗》相关说明亦见公开文本
  <https://ia601307.us.archive.org/16/items/20240117_20240117_1032/%E6%9E%9C%E8%80%81%E6%98%9F%E5%AE%97%E5%85%A5%E9%97%A8%E5%9B%BE%E7%A4%BA.pdf>。
- 各宫五行与“恩用仇难”的宫度定局，可参《儒门崇理折衷堪舆完孝录》：
  <https://zh.wikisource.org/wiki/%E5%84%92%E9%96%80%E5%B4%87%E7%90%86%E6%8A%98%E8%A1%B7%E5%A0%AA%E8%BC%BF%E5%AE%8C%E5%AD%9D%E9%8C%84>。
- “制难为用、党难为仇”的生克解释，见《神道大编象宗华天五星》：
  <https://www.shidianguji.com/mid-page/7555620483921297459>。
- 本仓库只按公开规则自行编码，不复制第三方的代码、数据表、字符串表
  或资源。
