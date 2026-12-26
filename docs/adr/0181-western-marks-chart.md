# ADR-0181：西洋马盘（Marks Chart）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增
  `build_marks_chart(provider, natal, relationship, options)`；取一方
  本命盘与戴维森关系盘的请求 UT1/地点再做一次戴维森中点，按
  `options.chart_options` 重建真实星盘；两方各调用一次得到各自马盘；
  不修改 `Chart`、关系盘、组合盘、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/davison.hpp`、`src/ephemeris/davison.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`、
  [ADR-0177](0177-western-davison-chart.md)；不引入星历、依赖、数据
  文件、盘种结构或 UI 选择器
- 承接：[ADR-0177](0177-western-davison-chart.md)（戴维森时空盘）、
  [ADR-0036](0036-western-composite-domain.md)（组合中点盘）、
  [ADR-0016](0016-western-astrology-and-chart-menu.md) 与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 10 域“组合盘/时空盘/
  马盘”
- 决定：按公开定义把马盘实现为“一方本命盘 + 戴维森关系盘”的第二次
  戴维森中点盘；不把第二方出生输入、关系盘选项或解释层混入本函数

## 背景

公开资料对“马盘（Marks chart）”的定义一致：先以双方出生数据建立
戴维森关系盘（time-space midpoint chart），再分别取一方本命盘与该
戴维森关系盘，做第二张戴维森盘。这样一段关系得到两张马盘：A 的马盘
取 A 本命与关系盘的中点，B 的马盘取 B 本命与关系盘的中点。它表示
“该方在关系中的位置”，不是又一张抽象的星曜中点合成盘。

本仓库的戴维森盘已由 `build_davison_chart` 实现（ADR-0177）：时间取
两侧 UT1 平均后反算 TT/TDB，空间取纬度算术平均与经度较短弧平均，
再调用 `build_chart`。马盘只是在已建关系盘上重复同一中点运算，因此
不需要新的时间换算、宫制或相位算法；需要明确的是输入契约、加权结果
与边界。

设 A、B 的出生 UT1 为 `a`、`b`，关系盘为 `R = (A + B) / 2`，则 A 的
马盘时间为 `(a + R) / 2 = 0.75a + 0.25b`，B 的马盘时间为
`0.25a + 0.75b`。经度使用两次较短弧中点，不能简单写成跨 0°/360° 的
线性加权；本函数按实际的中点步骤计算。

## 决定

1. 在 `davison.hpp`/`davison.cpp` 新增
   `build_marks_chart(const EphemerisProvider& provider,
   const Chart& natal, const Chart& relationship,
   const DavisonOptions& options = {})`，实现加入 `qizheng_ephemeris`。
2. 输入契约：
   - `natal` 为一方的本命 `Chart`；`relationship` 为戴维森关系 `Chart`；
   - 只读取两者 `request.jd_ut1` 与 `request.location`，不读取其他
     时刻字段、`Chart` 的星曜/宫头、相位或各自 `ChartOptions`；
   - `relationship` 应为 `build_davison_chart` 的结果；本函数不做来源
     验证，传入其他真实星盘时仍按“其请求时刻/地点与 natal 的中点”
     计算，调用方须保证语义正确；
   - 两方各得到一张马盘，分别以各自本命与同一关系盘调用本函数。
3. 中点与建盘完全复用 `build_davison_chart`：
   - 时间：`0.5 × natal.jd_ut1 + 0.5 × relationship.jd_ut1`，再由离线
     ΔT 年表与 TDB−TT 级数求 TT/TDB；
   - 空间：纬度算术平均；经度较短弧平均（与戴维森/组合盘同一规则）；
   - 以 `options.chart_options` 调用 `build_chart`，星体、速度、宫位、
     角度与相位均按马盘时刻/地点重算。
4. 错误边界与戴维森一致：任一输入 UT1 非有限、经纬度非法、UT1 年份
   越界、时间反算失败、provider 失败或马盘地点下排盘失败（如极区
   Placidus）返回错误；基础戴维森结果与本节错误统一加
   `marks chart:` 前缀。不静默改用其他时刻、地点、宫制或跳过失败。
5. 本 ADR 不实现：直接由两方出生输入一次返回两张马盘的高级封装；
   时区/DST/UTC 输入、城市库、大圆空间中点；关系盘或马盘的次限/三限/
   推运/返照变体；解释文本、盘种、界面显示、搜索或 LAP。
6. 测试：
   - 桩盘以 A（UT1 2460889.0，北京）与 B（UT1 2460920.4，纽约）
     构建关系盘（UT1 2460904.7，纬度 40.3085，经度 201.2007）；核对
     A 马盘（UT1 2460896.85、纬度 40.10635、经度 158.80405）与 B 马盘
     （UT1 2460912.55、纬度 40.51065、经度 243.59735），并与直接
     `build_chart` 完整一致、选项保持（Equal 宫制、六合 3°）；
   - 把两输入的非 UT1 时刻字段置 NaN 后结果不变，核对“只读 UT1/地点”
     契约；
   - 错误路径覆盖 natal/relationship UT1 非有限、非法纬度/经度、
     provider 失败与马盘地点极区 Placidus；
   - 真实 DE440s 以 UT1 2460889.0（北京）与 2461889.0（纽约）构建
     关系盘，核对两马盘 UT1 2461139.0/2461639.0、地点中点与直接
     `build_chart` 完整一致。
7. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源与边界

- 马盘定义与“本命 + 戴维森关系盘再做戴维森中点”的两步过程，参考
  [Relationship Astrology: The Different Compatibility Charts & How To Read Them](https://www.hercampus.com/school/ucla/relationship-astrology-the-different-compatibility-charts-how-to-read-them/)、
  [Comparing Marks charts](https://astrogarden.proboards.com/thread/1054/comparing-marks-charts?page=1&scrollTo=18270)
  与 [合盘大全：对比盘、组合盘、时空盘和马克思盘之比较](https://www.douban.com/note/859831053/)；
  戴维森盘的 UT1 时间中点、纬度算术平均、较短弧经度中点沿用 ADR-0177
  及其中公开来源。
- 本仓库只按公开规则自行实现，不复制上述资料或任何第三方代码、数据
  表、字符串表或资源；结果仍是一张真实时刻/地点的星盘，不附加解释
  文本。
