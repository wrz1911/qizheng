# 紫气

本文记录紫气（紫炁）的推算口径、API、数据来源与验证边界。

## 公共 API

`qizheng::ziqi_position(jd_ut1)` 输入 UT1 儒略日，返回：

```cpp
struct ZiqiPosition {
    double scale_position_deg; // 授时历黄道宿度尺上，从箕宿初度量起
    MansionPosition position;  // 该尺上的宿与入宿度（360 度制与古度）
    EarthlyBranch palace;      // 所在十二宫宫支
};
```

`position` 的 `degree` 和 `ancient_degree` 分别是 360 度制和古度
（一周 365.2575 古度）。`scale_position_deg` 不是日期的地心视黄经，
而是授时历黄道宿度尺上的位置；紫气是传统推算点，不对应实测天体。
最小排盘对象由 [CHART.md](CHART.md) 接入，紫气在其中没有实测黄经字段。

## 推算公式

采用 GoodStar `qizheng-data` v1.0.0
[`methods.json`](../third_party/goodstar/methods.json) 中 `ziqi` 的口径：

```text
cycle = (1256.5224 + jd_ut1 - 2188925.23667) mod 10227.1792
x     = cycle / 10227.1792 × 360
```

其后在授时历黄道宿度尺上从箕宿初度起，按 28 宿黄道宿度定位；十二宫
宫支也按同一尺上的十二宫界定位。

源方法的历元 `epochJdUt` 来自 `shoushi-mansions.json`，周期 10227.1792
日、起算 1256.5224 日来自 `methods.json`。GoodStar 的 `decided` 说明：
紫气相对各宿的位置不随岁差改变，且该点没有实测验证；本实现保持这一
口径，不额外加岁差到紫气的宿度尺位置。

## 时间尺度

公式以 **UT1 儒略日** 为输入。当前 `ziqi_position` 只接受显式 UT1 JD：

- 可用 `time.hpp` 的 `ut1_jd_from_civil` 从 UTC 按 GoodStar ΔT 年表模型
  求 UT1；该模型不是 IERS DUT1/EOP 的实时值；
- 约 10227 日的周期以 `jd_ut1` 直接推进，不依赖 TT/TDB；
- 处理现代盘时，应由调用方提供带 UT1 的时间；处理元代星案时可使用
  其推定的 `jdUt`。

`time.hpp` 现提供 `ut1_jd_from_civil`；`ziqi_position` 仍只接受显式 UT1
JD，IERS EOP/DUT1 仍未接入。

## 验证

测试取 GoodStar `zheng-charts.json` 中十张可读星案，按推定 `jdUt` 与
其示例的紫气公式计算，核对 `scale_position_deg`、宿、入宿度和宫支；
同时核对图上所印的紫气宿与宫支一致，入宿度在图上整数度的中值两侧
2 度内。

GoodStar README 报告其自身在四十盘上可读的 21 张紫气中：

- 21/21 的宿相同；
- 18/21 的入宿度相差不到 2 度；
- 这些结果只验证元代，不能证明现代位置。

本仓库当前只把这十张抽样作为单元测试；完整四十盘数据尚未导入回归。
其中第 28、40 盘的印刷度数与推算差异较大，当前测试未选用。

## 尚未实现

- IERS EOP/DUT1 的实时 UT1−UTC（当前只有 ΔT 年表模型）；
- 紫气的现代实测验证（没有对应天体，无法直接验证）。

## 数据与许可

`methods.json` 来自 GoodStar `qizheng-data` v1.0.0，许可 CC BY 4.0；
原书出处（《张果星宗》《星学大成》《明史》等）见该文件的 `sources`。
`src/goodstar_ziqi.inc` 由 `tools/generate_goodstar_ziqi.py` 生成，
只提取周期和起算常数，数值未改动。完整来源、哈希与署名见
[GOODSTAR-DATA.md](GOODSTAR-DATA.md)。
