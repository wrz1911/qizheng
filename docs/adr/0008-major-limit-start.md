# ADR-0008：大限起岁与年数的口径

- 状态：已接受（2026-12-25）
- 范围：GoodStar `limits.json`、`LimitStart`、`limit_start`、`limit_years`

> 后续：命宫段起点与十二段虚岁区间由
> [ADR-0021](0021-major-limit-ranges-and-ring.md) 补齐并绘制起岁环；
> `first_age` 仍是“走完命宫、进入相貌宫的虚岁”，本 ADR 的起岁公式与
> 十一段年数不变。

## 背景

GoodStar `qizheng-data` v1.0.0 的 `limits.json` 给出四项大限规则：

- `years`：命宫以后十一段的年数；
- `lifeDegree`：命度在命宫里每三度管一岁；
- `wholeYears`：进入相貌宫的虚岁为
  `11 + floor(命度在命宫里的度数 / 3)`；
- `even`：段内匀速。

命度在命宫里的度数需要从十二宫宫界与量天尺求。GoodStar 的 `decided`
字段明确：从 `shoushi-mansions` 的过宫度数在量天尺上的位置量起。
这一定法不是古籍明文，是本库必须单独记录的数据口径。

GoodStar 的星案示例另有“印刷的整数度取该古度正中”的读数约定，且只对
39 张可读星案中的 31 张给出与印值相同的起岁，另外 8 张差一岁。
公开参考实现 `examples/forty_charts.py` 对命度落在宫界外的情况只做取模，
不夹取、不报错；生产排盘服务闭源。

## 决定

1. 导入 `limits.json`，只把 `years` 的十一个年数提取为 C++ 常量；
   数值与宫序不变。
2. 命宫宫界取 `shoushi-mansions` 的过宫宿度在量天尺上的位置；
   命度在命宫内的度数 = `(命度量天尺位置 - 宫界位置) mod 360`，
   单位是量天尺 360 度制。
3. 起岁按 `11 + floor(命宫段内度数 / 3)` 计算；不另设最高岁数或
   其他取整规则。
4. `limit_start` 接收连续的 `LifePoint`，生产 API 不自动套用印刷盘的
   整数度中点约定；该约定只用于核对《郑氏星案》的测试构造。
5. `limit_years` 按相貌、福德、官禄、迁移、疾厄、夫妻、奴仆、男女、
   田宅、兄弟、财帛返回十一个年数；本决定不把虚岁换算为具体历法日期。
6. `build_chart` 把起岁填入 `Chart::limit`，应用圆心显示“起限 X 岁”。
7. 对命度落在宫界外的罕见情况，本库复现 GoodStar 可见参考实现的取模
   行为，不增加未见于数据的夹取；在文档中明确这一边界现象。

## 依据

- `limits.json` 的 `years`、`lifeDegree`、`wholeYears`、`even` 四项；
- `limits.json` 的 `decided` 与 GoodStar README 自报的 31/39；
- GoodStar `examples/forty_charts.py` 的 `first_age` 与 `middle`；
- 本仓库 `life_degree`、`shoushi-mansions` 与 `life-degree-ruler` 的现有
  公共口径。

## 后果

- 大限起岁与十一段年数可复现；用星案印刷命度回归时，本库与 GoodStar
  一样得到 31 张相符、8 张差一岁；
- 起岁是虚岁，不是公历年份；时间轴、行限、顶度和流年仍需另外的输入
  与规则；
- 少数命度越界的排盘会得到异常岁数，调用方可用
  `LimitStart::degree_in_palace` 检查；后续若要改变这一边界策略，必须
  作为新的显式规则和 ADR，不能静默改义；
- 本决定不引入大限的流年、月度或对其他规则的加权。
