# ADR-0013：UTC→UT1 的 ΔT 模型与应用民用时输入

- 状态：已接受（2026-12-25）
- 范围：`include/qizheng/time.hpp`、`src/ephemeris/time.cpp`、
  `app/src/time_input.*`、`app/src/main.cpp`、应用命令行
- 承接：[ADR-0001](0001-license-ephemeris-data.md)、
  [ADR-0004](0004-optional-app-libliui.md)、
  [ADR-0012](0012-app-rule-summary-and-explicit-pillars.md)

> 后续：[ADR-0018](0018-in-app-time-location-input.md) 与
> [ADR-0019](0019-four-pillars-and-solar-month.md) 已分别实现应用内
> 时间/地点输入与四柱/节气月领域历法层；应用内四柱用时接入由
> [ADR-0020](0020-app-four-pillars-integration.md) 完成。本 ADR 的
> `--utc`/`--ut1` 星盘时间路径仍不推算四柱，四柱用时不改变 TDB/UT1。
> 后续扩展：[ADR-0177](0177-western-davison-chart.md) 增加 UT1→TT 与
> UT1→TDB 反算；原有 UTC/UT1 正向换算语义不变。

## 背景

`time.hpp` 已能由 UTC 或 UT1 民用时计算 TT/TDB，但没有给出 UT1 JD。
紫气公式需要 UT1；应用此前只接受显式 `--jd-tdb` 与 `--jd-ut1`。
本仓库已导入 GoodStar `qizheng-data` 的 ΔT 年表，却没有 IERS
EOP/DUT1 实时数据。

如果为了一个民用时间输入就引入 IERS EOP 网络或隐藏时区规则，会越出
当前显式输入与离线数据边界；如果继续只接受显式 JD，则应用无法从单一
UTC/UT1 民用时刻排盘。

## 决定

1. 新增 `ut1_jd_from_civil(civil, basis)`：
   - `CivilTimeBasis::Ut1`：直接返回输入的民用 UT1 儒略日；
   - `CivilTimeBasis::Utc`：先用已知闰秒表把 UTC 转为 TT，再用 GoodStar
     ΔT 年表按 UT1 年份迭代求 `UT1 = TT − ΔT`。
   - 该函数是离线 ΔT 模型，不是 IERS 发布的 DUT1/EOP；不支持 1972 年
     以前的 UTC 输入。
2. 应用新增 `--utc TIME`、`--ut1 TIME`：解析
   `YYYY-MM-DDTHH:MM:SS`（也接受空格分隔、秒可带小数），同时得到
   TDB 与 UT1 JD；footer 标注“UTC …”或“UT1 …”来源。
3. 民用时选项与 `--jd-tdb`/`--jd-ut1` 互斥；`--utc` 与 `--ut1` 也只能
   给一个。互相混用或语法错误时命令行以退出码 2 拒绝；语义错误（非法
   日期、闰秒不合法）打印“时间输入失败”并退出 2。
4. 应用仍不接受本地时区、夏令时或真太阳时；时支、年柱与节气月支仍是
   独立显式输入。`--utc`/`--ut1` 只解决天文位置所需的 TDB/UT1，不推算
   四柱或节气月。
5. `ChartRequest` 继续显式保存 TDB/UT1；`Chart` 不自动做民用时换算。
   `ziqi_position` 继续只接受显式 UT1 JD。

## 依据

- GoodStar `qizheng-data` v1.0.0 的 ΔT 年表（CC BY 4.0），口径见
  [ASTRONOMY.md](../ASTRONOMY.md)、[GOODSTAR-DATA.md](../GOODSTAR-DATA.md)；
- IERS 已知闰秒表与 1972 年起的 UTC 输入约束；
- [ZIQI.md](../ZIQI.md) 对 UT1 输入的要求；
- 应用显式输入与不隐藏时区的决策，见 ADR-0004、ADR-0012。

## 后果

- 应用可以用单个 UTC/UT1 民用时刻得到七政、月球点、宫界与紫气所需的
  TDB/UT1，不再必须手算两个儒略日；
- UTC→UT1 的精度受 GoodStar 年度 ΔT 表限制；精确工作仍应直接给 UT1
  JD，或后续接入 IERS EOP/DUT1；
- 应用可以先输入 UTC 民用时，但还没有本地时区/DST、真太阳时、四柱/
  节气月推算与应用内时间编辑；
- `qizheng.time` 与 `qizheng.app` 覆盖 UTC/UT1 转换、闰秒、非法日期、
  民用时格式和命令行互斥关系；
- 不新增数据文件，继续使用已导入的 ΔT 年表与内置闰秒表。

## 后续

- 时间尺度实现、IERS 闰秒表与 GoodStar ΔT 年表数据已迁移到外部依赖
  tyme4cpp 1.3.0 的 `tyme::time`（其 `docs/TIME-SCALES.md`）；本仓库
  `qizheng/time.hpp` 保持原公共 API，`src/ephemeris/time.cpp` 仅做类型
  转换；模型与数值行为不变。
