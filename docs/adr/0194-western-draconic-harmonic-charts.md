# ADR-0194：西洋龙首盘与泛音盘领域构建

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增 `DraconicChart`、
  `build_draconic_chart`、`HarmonicChartOptions`、`HarmonicPoint`、
  `HarmonicAspect`、`HarmonicChart` 与 `build_harmonic_chart`；实现在
  `qizheng::western` 核心库；不修改 `Chart`、既有节点/相位表、盘种、
  应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历数据、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0158](0158-western-lunar-points.md)（月球交点/`NodeModel`）、
  [ADR-0164](0164-western-antiscia-declination.md)（`ChartPoint` 十二
  锚点）与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域
  “特殊盘型”
- 决定：先实现龙首盘（整盘减去所选北交点）与泛音盘（十二锚点黄经乘
  谐波数并重算相位）；不实现主限、矫正、分盘、应用盘种或页面

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域把“特殊盘型”列为
缺失，列有主限、矫正、龙首、泛音与 12/13 分盘。

公开资料对龙首盘（draconic chart）的定义较一致：从本命热带星盘的所有
黄经（行星、上升/中天与宫头）中减去北交点黄经，使北交点落在 0° 白羊；
整体平移不改变星体间角距，因此相位与星体落宫编号保持不变。不同的
软件与作者常默认真交点（True Node），也接受平交点（Mean Node）。

泛音盘（harmonic chart）的公开定义是把黄道绝对黄经乘以一个谐波整数后
对 360° 取模（如 Addey《Harmonics in Astrology》所说明），再在新位置
上判断相位。宫头通常不参与泛音变换（或干脆不使用），公开说明也指出
直接乘宫头会破坏宫序；本轮因此只变换十曜、上升、中天十二个锚点，并
不输出宫头或落宫。

本仓库已有月球交点/`NodeModel`、`ChartPoint` 十二锚点、统一相位匹配与
`Chart` 结构，可在不调用星历时间换算、不修改 `Chart` 的前提下实现这两个
领域盘。主限与分盘仍属后续工作。

## 决定

1. 新增 `DraconicChart { chart; node_longitude_deg; node_model; }` 与
   `build_draconic_chart(provider, natal, node_model = NodeModel::TrueNode)`。
   在 `natal.request.jd_tdb` 调用 `provider.lunar_points`，按
   `node_model` 取真/平北交点黄经；从十曜、上升、中天与十二宫头黄经中
   整体减去该节点黄经并归一到 `[0,360)`，重算每个星体的星座内度数。
   星体黄纬、视黄经速度、逆行标志、落宫编号、`Chart::aspects`、`request`
   与 `orientation` 直接保留（整体平移不改变相对关系；`request` 仅作
   本命来源标识）。
2. 龙首盘校验：`node_model` 须为真/平交点，本命时间、十曜、上升/中天
   与宫头有限且十曜齐全，节点黄经有限；provider 失败、节点非有限、
   缺星曜、非有限黄经/角度/宫头返回错误，错误带 `draconic chart`
   上下文。不修改 `natal`；不处理南交点起盘、显式节点黄经、重算相位或
   应用页面/LAP。
3. 新增 `HarmonicChartOptions { AspectOrbs aspect_orbs{}; }`、
   `HarmonicPoint`、`HarmonicAspect` 与
   `HarmonicChart { harmonic; aspect_orbs; points; aspects; }`，以及
   `build_harmonic_chart(chart, harmonic, options)`。`harmonic` 须为
   1..360 的整数；十曜、上升、中天按 `ChartPoint` 枚举序取归一化黄经，
   乘以 `harmonic` 后归一到 `[0,360)` 并重算星座内度数；不读取宫头、
   黄纬、地点、相位表或地球定向。
4. 泛音盘相位：在变换后的十二锚点之间逐一配对，使用
   `options.aspect_orbs` 与统一最佳匹配规则，每对最多一条；结果按
   `first < second` 的锚点对顺序排列。`aspect_orbs` 默认沿用
   `AspectOrbs` 的主要五项，次相位可在显式赋值后参与；非法容许度、
   缺失/非有限锚点、非法谐波数返回错误，错误带 `harmonic chart` 上下文。
5. 泛音盘不保存或重算宫头/落宫；`points` 只含十二锚点。它不调用星历、
   不修改 `Chart`；不解释谐波含义、不接入盘面、界面或 LAP。
6. 不实现：主限、矫正、12/13 分盘、龙首/泛音的搜索或时间序列、南交点
   起盘、泛音宫头、其他谐波变体、应用盘种/页面或解释文本。

## 边界

- 龙首盘的 `request` 与 `orientation` 仍是本命请求，不是新观测；结果
  只用于领域计算或后续盘面展示。`chart.angles`/`houses` 已整体平移，
  但 `request.options.house_system` 仍保留原值。
- 龙首盘默认真交点；平交点由 `NodeModel::MeanNode` 显式选择。节点黄经
  来自 `provider.lunar_points`（真春分点日期口径），不另作黄经修正。
- 泛音盘包含上升与中天，但不包含宫头；`harmonic` 限制 1..360 是本项目
  入口约定，未提供更高谐波，也不把泛音位置写回 `Chart`。
- 泛音盘相位使用普通 `AspectOrbs` 口径（默认五项主相位）；谐波越大，
  相位含义越依赖使用者解释，本函数只做几何计算。

## 验证

1. 桩盘龙首盘：用 `StubProvider` 的真/平北交点核对节点黄经、全部十曜/
   上升/中天/十二宫头的整体平移、星座内度数、黄纬/速度/逆行/落宫与
   相位复制；核对 `request`/`orientation` 保留；非法节点模型、provider
   失败、非有限节点、缺星曜、非有限黄经/角度/宫头返回错误。
2. 桩盘泛音盘：核对 `harmonic=5` 与 `1` 的十二锚点变换、星座、锚点顺序，
   并用独立五项主相位枚举逐条核对 `aspects`；核对显式
   `semi_sextile_deg` 参与的六相位结果；覆盖非法谐波、非法容许度、
   缺星曜、非有限黄经/角度与忽略宫头（宫头 NaN）的行为。
3. 真实 DE440s：以本命盘与真实月球交点核对龙首盘平移与宫头/相位保留，
   核对泛音盘 `harmonic=5` 的十二锚点变换。
4. 三套构建零警告、CTest（18/18、19/19、19/19）、全部 29 条 LAP、
   本地 Markdown 链接与 `git diff --check` 均通过。

## 来源

- 龙首盘“从所有热带黄经中减去北交点黄经、整体平移不改变相位与落宫
  编号”的公开说明参考
  [Draconic Chart Calculator](https://reguapp.com/tools/draconic-chart-calculator)
  与 [龙脉占星术简介](https://www.douban.com/note/216442939/)；
- 泛音盘“绝对黄经乘以谐波数后对 360° 取模”的定义参考
  John Addey, *Harmonics in Astrology*（1977）公开文本与
  [Harmonic Chart Calculator](https://sirauysal.com/en/tools/harmonic-chart/)；
  宫头是否参与泛音变换的差异可参考
  [horoscop LaTeX 文档](https://ctan.math.utah.edu/ctan/tex-archive/macros/latex2e/contrib/horoscop/horoscop.dtx)
  对宫头不随谐波变换的说明；
- 月球交点、`NodeModel` 与 `ChartPoint` 沿用本仓库现有公开领域实现
  （ADR-0158、ADR-0164）；本仓库只按公开定义自行编码，不复制其代码、
  数据表、字符串表或资源。
