# 十二人事宫

本文记录十二人事宫的宫名、宫序、由命宫起宫位的规则与公共 API。
宫位所依据的十二宫过宫和宫支见 [LIFE.md](LIFE.md)。

## 口径与出处

《果老星宗》卷一《十二宫例》以命宫在寅为例：

> 如命宫在寅，财帛在丑，兄弟在子，田宅在亥，男女在戌，奴仆在酉，
> 妻妾在申，疾厄在未，余同此。

该引文见问灵枢《[十二宫逆布与宫主派生](https://www.asklingshu.com/baike/qizheng/panmian/shier-gongzhu)》；
原书为《果老星宗》。其规则是：

- 宫序为命宫、财帛、兄弟、田宅、男女、奴仆、妻妾、疾厄、迁移、官禄、
  福德、相貌；
- 自命宫起，沿宫支序号**递减**的方向逐宫安立；
- 余十一宫随命宫转动，不固定在地支上。

GoodStar `qizheng-data` v1.0.0 的 `limits.json` 说命宫以后各段依次是
相貌、福德、官禄、迁移、疾厄、夫妻、奴仆、男女、田宅、兄弟、财帛。
这是上表宫序的逆序，与“命宫起逆布”一致。GoodStar 盘面使用
“夫妻”“男女”“奴仆”等名称；本库名称从之。古籍引文中的“妻妾”与
“夫妻”在本库指同一宫。`limits.json` 尚未导入本仓库，这里只作口径核对。

| 宫序 | `House` | 名称 | 命宫在寅时的宫支 |
|---|---|---|---|
| 0 | `Life` | 命宫 | 寅 |
| 1 | `Wealth` | 财帛 | 丑 |
| 2 | `Siblings` | 兄弟 | 子 |
| 3 | `Property` | 田宅 | 亥 |
| 4 | `Children` | 男女 | 戌 |
| 5 | `Servants` | 奴仆 | 酉 |
| 6 | `Spouse` | 夫妻 | 申 |
| 7 | `Health` | 疾厄 | 未 |
| 8 | `Travel` | 迁移 | 午 |
| 9 | `Career` | 官禄 | 巳 |
| 10 | `Fortune` | 福德 | 辰 |
| 11 | `Appearance` | 相貌 | 卯 |

## 公式

设宫支序号为子 = 0、丑 = 1、……、亥 = 11，宫序为命宫 = 0、
财帛 = 1、……、相貌 = 11：

```text
house_index  = (life_palace_index - branch_index + 12) mod 12
branch_index = (life_palace_index - house_index + 12) mod 12
```

例如命宫在申（序号 8）、太阳在卯（序号 3）：
`house_index = (8 - 3 + 12) mod 12 = 5`，即奴仆宫。

## 公共 API

```cpp
enum class House {
    Life, Wealth, Siblings, Property, Children, Servants,
    Spouse, Health, Travel, Career, Fortune, Appearance,
};

[[nodiscard]] std::string_view house_name(House house) noexcept;

[[nodiscard]] std::expected<House, std::string>
house_of(EarthlyBranch branch, EarthlyBranch life_palace);

[[nodiscard]] std::expected<EarthlyBranch, std::string>
branch_of_house(House house, EarthlyBranch life_palace);
```

`house_of` 与 `branch_of_house` 互为反函数；传入无效枚举时返回错误，
`house_name` 返回空串。`ChartBodyPosition::house` 由 `build_chart`
按该星曜的 `palace` 与排盘命宫填写，见 [CHART.md](CHART.md)。

## 验证

- `qizheng.life` 核对命宫在寅时上表十二宫的宫名、正反映射，并遍历
  十二命宫与十二人事宫的全部组合，检查 `branch_of_house` 与
  `house_of` 可以往返；
- 同一测试核对无效 `House`/`EarthlyBranch` 的错误返回；
- `qizheng.chart` 与 `qizheng.chart_jpl` 在命宫为申、太阳在卯时断言
  太阳的宫名为奴仆，并检查排盘中全部十一曜的 `house` 与 `house_of`
  一致。

GoodStar `limits.json` 的大限宫序已导入，与 `kLimitHouseOrder`
（相貌、福德、官禄、迁移、疾厄、夫妻、奴仆、男女、田宅、兄弟、财帛）
一致，见 [LIMITS.md](LIMITS.md)。

## 尚未实现

- 宫位强弱与宫主生克评分等规则未做；宫主派生与宫主飞入宫已由
  `house_lord_branch` 与 `house_lords` 提供（[ADR-0557](adr/0557-qizheng-house-lords.md)，
  基于宫支主星 `branch_ruler` 与 `branch_of_house`/`house_of`，见
  [CHART.md](CHART.md) 与 [ADR-0058](adr/0058-branch-rulers-and-ring-labels.md)）；
- 其他流派的宫序或宫名选项；
- 宫名环的点选/悬停等盘面交互；七政页已有只读宫名环。

## 数据与许可

十二宫宫序依据《果老星宗》卷一《十二宫例》，宫名采用 GoodStar
`qizheng-data`（CC BY 4.0）所用的名称；大限宫序见 `limits.json`。
GoodStar 的来源、版本、哈希与许可记录见
[GOODSTAR-DATA.md](GOODSTAR-DATA.md)，第三方声明见
[NOTICE.md](../NOTICE.md)。
