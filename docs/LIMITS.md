# 大限

本文记录大限年数、起岁公式、宫界量法、公共 API 与边界。

## 数据与范围

数据来自 GoodStar `qizheng-data` v1.0.0 的
[`limits.json`](../third_party/goodstar/limits.json)（CC BY 4.0），共四项：

- `years`：命宫以后各段的年数，依次为相貌、福德、官禄、迁移、疾厄、
  夫妻、奴仆、男女、田宅、兄弟、财帛；
- `lifeDegree`：命宫一段，命度在命宫里每三度管一岁；
- `wholeYears`：起限取整，走完命宫、进入相貌宫的虚岁为
  `11 + floor(命度在命宫里的度数 / 3)`；不满三度是十一岁，每满三度
  加一岁，满二十七度是二十岁；
- `even`：出命宫后每宫按本段年数匀速走完。

命宫以后各段年数：

| 段 | 年数 |
|---|---:|
| 相貌 | 10 |
| 福德 | 11 |
| 官禄 | 15 |
| 迁移 | 8 |
| 疾厄 | 7 |
| 夫妻 | 11 |
| 奴仆 | 4.5 |
| 男女 | 4.5 |
| 田宅 | 4.5 |
| 兄弟 | 5 |
| 财帛 | 5 |

## 起岁口径

- 输入是命宫与量天尺上的命度，即 `LifePoint`；
- 命宫宫界取 `shoushi-mansions` 的过宫宿度在量天尺上的位置；
  不是把十二宫按每宫 30 度等分；
- 命宫界的量天尺位置 =
  `量天尺起度(宫界宿) + 宫界古度 × 360 / 365.2575`；
- 命度在命宫内的度数 = 命度量天尺位置减去命宫宫界位置，按 360 度取模；
  单位是量天尺的 360 度制；
- 起岁 = `11 + floor(命度在命宫内的度数 / 3)`；
- GoodStar 的 `decided` 字段明确说明“从 shoushi-mansions 的过宫度数在
  量天尺上的位置量起”是它自行定下的口径，古籍没有写明。

### 印刷盘的整数度

GoodStar 的星案校验把图上印的整数古度当作“该古度的正中”：量天尺位置为
`起度 + (整数度 + 0.5) × 360 / 365.2575`。这是读取星案印刷值的约定，
不是排盘 API 的默认行为；`limit_start` 接收已经量好的连续 `LifePoint`，
不会再加 0.5。

按这个约定复算《郑氏星案》四十盘，首段起岁有读数的 39 张中，与印值相同
31 张，其余 8 张差一岁（差一岁的是第 1、8、23、25、31、32、36、39 盘）。
这与 GoodStar README 和 `limits.json` 自报的 31/39、8 张差一岁一致。

测试向量直接取自 GoodStar 的 `zheng-charts.json`；本仓库尚未整表导入
四十盘，只保留了本测试用到的 39 张首段数据。

## 边界说明

命宫之间的宫界在量天尺上并非恰好相差 30 度（各宫宽度约为 29.2 至
30.8 度），而 `life_degree` 按每宫 30 度移位。因此少数由现代星历算出的
命度会落在所得命宫宫界的界外一点点。GoodStar 公开的
`examples/forty_charts.py` 对这种情况只做 `(命度 - 宫界) mod 360`，
不夹取、不报错；命度略在宫界之前时会得到约 359 度，按公式会算出很大的
岁数。生产排盘服务闭源，是否另行处理无法确认。

本库 `limit_start` 复现可见参考实现的取模口径，不另加夹取或错误：
`degree_in_palace` 会按 360 度取模，调用方可以检查它是否超出宫内常见
范围（各宫宽约 29.2–30.8 度）。数据本身只说明了命度在宫内的用法，
没有规定界外岁数。

## 公共 API

```cpp
inline constexpr std::size_t kLimitSegmentCount = kHouseCount - 1;

inline constexpr std::array<House, kLimitSegmentCount> kLimitHouseOrder = {
    House::Appearance, House::Fortune, House::Career, House::Travel,
    House::Health, House::Spouse, House::Servants, House::Children,
    House::Property, House::Siblings, House::Wealth,
};

struct LimitStart {
    double degree_in_palace = 0.0;
    int first_age = 11;

    friend constexpr bool operator==(LimitStart, LimitStart) noexcept = default;
};

[[nodiscard]] std::array<double, kLimitSegmentCount>
limit_years() noexcept;

[[nodiscard]] std::expected<LimitStart, std::string>
limit_start(const LifePoint& life);
```

`limit_years()` 的数组顺序与 `kLimitHouseOrder` 一致。`limit_start` 对无效
命宫、非有限或不在 `[0, 360)` 的命度量天尺位置返回错误。
`Chart::limit` 由 `build_chart` 在命宫/命度确定后填入。

## 应用显示

应用圆心在命宫、命度、身宫、身度下方显示“起限 X 岁”；示例盘为
“起限 15 岁”。应用尚无大限时间轴、行限或各段切换。

## 验证

- `qizheng.limit` 核对 11 段年数、宫序、3 度取整的边界和非法输入；
- 核对《郑氏星案》39 张首段起岁，与 GoodStar 可见参考实现一致，
  并复现 31 张与印值相同、8 张差一岁；
- `qizheng.chart`、`qizheng.chart_jpl` 核对示例盘起岁为 15 岁；
- `qizheng.app` 核对视图字符串“起限 15 岁”。

## 尚未实现

- 由出生年月日时和历法把虚岁换算成具体公历年份或日期的大限时间轴；
- 行限度、顶度、顶星、流年等；
- 命度落在宫界外时的生产口径；本版只复现 GoodStar 可见参考实现的取模；
- 其他古籍或流派的宫段年数与大限起法。

## 数据与许可

GoodStar `qizheng-data` v1.0.0，文件
[`third_party/goodstar/limits.json`](../third_party/goodstar/limits.json)，
SHA-256
`a820218e4589ed57dd7ab4e0b52d4c2ed5d09e5320d85aab6a2dbd6fe30a832c`，
CC BY 4.0，署名 GoodStar（<https://goodstar.app>）并注明修改。
派生表 [`src/goodstar_limits.inc`](../src/goodstar_limits.inc) 由
[`tools/generate_goodstar_limits.py`](../tools/generate_goodstar_limits.py)
生成；只提取年数数组，数值与顺序未改动。原书出处见该 JSON 的
`items[].sources`，主要引《张果星宗》《星学大成》。版本、修改与第三方
许可见 [GOODSTAR-DATA.md](GOODSTAR-DATA.md) 与
[NOTICE.md](../NOTICE.md)；决定见
[ADR-0008](adr/0008-major-limit-start.md)。
