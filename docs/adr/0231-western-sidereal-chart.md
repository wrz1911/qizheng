# ADR-0231：西洋恒星黄道接入 `Chart`（Sidereal Chart）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `western::SiderealChart` 与
  `western::sidereal_chart`；位于 `qizheng_core`；不修改 `Chart` 布局、
  `build_chart`、既有热带 API、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/ayanamsa.hpp`、`src/ayanamsa.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的
  `ayanamsa_deg`、`sidereal_longitude_deg` 与
  `tropical_longitude_deg`
- 决定：以独立转换函数将已有的热带 `Chart` 转换为恒星黄道盘，结果
  包装器记录 ayanamsa；不把恒星选项并入 `ChartOptions` 或
  `build_chart`

## 背景

ADR-0216 已提供 Fagan/Bradley 与 Lahiri 的平/真 ayanamsa 及双向黄经
换算，但明确尚未接入 `Chart`、宫头/角度、相位、盘种、应用界面或 LAP。
第三方缺口清单中的“恒星黄道 ayanamsa”因而不完整：既有盘仍只使用热带
黄经，所有依赖 `Chart` 黄经的领域 API 也无法直接用于恒星盘。

直接把恒星选项加入 `ChartOptions`/`build_chart` 会改变所有盘种、应用
输入面板、LAP 与现有测试的默认行为，并需要决定应用界面如何显示恒星
标记；这些都涉及界面阶段。因此在领域层先提供一个纯转换 API：
把已有 `Chart` 的各个黄经字段换算为恒星黄经，同时保留与黄经平移无关
的几何字段。

## 决定

1. 新增 `western::SiderealChart`：
   - `chart`：转换后的 `Chart`；
   - `system`、`kind`：实际使用的 ayanamsa 体系与平/真春分点；
   - `ayanamsa_deg`：在 `chart.request.jd_tt` 处扣除的 ayanamsa；
   - `ayanamsa_speed_deg_per_day`：该 ayanamsa 在 TT ±0.5 天的中心
     差分速率。
2. 新增
   `western::sidereal_chart(chart, system, kind)`：
   - 使用 `chart.request.jd_tt` 调用既有 `ayanamsa_deg` 求 ayanamsa；
     调用方须显式选择体系与平/真；`True` 对应真黄道/真春分点的
     `build_chart` 输出，`Mean` 对应平黄道输入；
   - 对 `Chart::bodies` 的十颗星体：视黄经换算为
     `normalize(tropical - ayanamsa)`，星座/度数用 `zodiac_position`
     重算，视黄经速度减去 ayanamsa 的 ±0.5 天中心差分速率并据此重算
     `retrograde`；黄纬与落宫（整体平移后宫位不变）保留；
   - 对 `Chart::angles` 的上升/中天与 `Chart::houses` 的十二宫宫头做
     同样的 `normalize(tropical - ayanamsa)`；
   - `Chart::request` 除 `options.sidereal` 外的字段、`Chart::orientation`
     与 `Chart::aspects` 保持不变；相位角距/容许度不因所有黄经同时平移
     而改变；后续为防重复转换，成功结果会把
     `request.options.sidereal` 标为 `{true, system, kind}`，输入的已标记
     盘会被拒绝（见 ADR-0232）；
   - 结果包装器回显 `system`/`kind` 与 `ayanamsa_deg`；传入的
     `Chart` 不被修改。
3. 需要 `jd_tt` 有限、`system`/`kind` 已定义、十曜黄经与速度、上升/
   中天与十二宫宫头全部有限；错误带 `sidereal chart:` 上下文。只读取
   `Chart` 与 ayanamsa 计算，不调用星历、不重新对 provider 做中心差分、
   不写入 `Chart` 结构或既有热带 API。
4. 不包含：`ChartOptions`/`build_chart` 的恒星模式、界面/LAP 的恒星开关、
   `Chart` 内的恒星/热带标记字段、对相位表/落宫/宫位制/黄纬的独立重算、
   固定恒星在 `Chart` 中的接入、太阳/月亮返照等盘种的恒星化、其他
   ayanamsa 体系或动态星位定义；应用接入与界面显示留待后续界面阶段。

## 验证

- 桩测试构造 J2000 的热带盘，核对 Lahiri/Mean 转换：十曜黄经、星座/
  度数、速度、逆行重算、黄纬与落宫保留、上升/中天与十二宫头换算、
  相位与除恒星标记外的请求字段不变、源 `Chart` 不变；以已知章动时刻核对 Fagan/Bradley/
  True 的转换；覆盖非有限 TT、星体黄经/速度、上升/中天、宫头与非法
  体系/种类错误；
- 真实 DE440s 对真实本命盘以 Lahiri/True 转换，逐项核对十曜、星座、
  速度与逆行、上升/中天、十二宫头、相位，并以
  `sidereal_longitude_deg` 交叉核对星体黄经；源盘不被修改；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- ayanamsa 的参考锚点、IAU 2006/P03 进动与 IAU 2000B 章动来源沿用
  [ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 所列公开定义；
- 本仓库只用自身 `Chart` 与既有 ayanamsa API 实现坐标转换，不复制
  第三方代码、数据表、字符串表或资源；不包含上述未实现项目、
  `Chart`/界面/LAP 接入或其他 star/ayanamsa 变体。

## 后续

- [ADR-0232](0232-western-chart-options-sidereal-mode.md) 将恒星黄道作为
  `ChartOptions::sidereal` 显式选项接入 `build_chart`，并为本函数增加
  输出标记与重复转换保护；本函数的转换口径不变。
