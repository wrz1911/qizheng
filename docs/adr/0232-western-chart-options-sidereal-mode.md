# ADR-0232：恒星黄道选项接入 `ChartOptions` 与 `build_chart`

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `western::SiderealOptions` 与
  `ChartOptions::sidereal`；`build_chart` 在 `sidereal.enabled` 时输出
  恒星黄道盘；新增共享枚举头 `qizheng/ayanamsa_types.hpp`；
  `sidereal_chart` 标记输出并拒绝已经标记的输入；不修改应用界面、LAP
  或既有热带默认行为
- 范围：`include/qizheng/ayanamsa_types.hpp`（新增）、
  `include/qizheng/ayanamsa.hpp`、`include/qizheng/western.hpp`、
  `src/ayanamsa.cpp`、`src/western.cpp`、`tests/western_test.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`、相关 ADR 的
  后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0231](0231-western-sidereal-chart.md) 的
  `sidereal_chart`、[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的
  ayanamsa 基础
- 决定：把恒星黄道作为 `ChartOptions` 的显式输出选项，由 `build_chart`
  在热带盘构建后调用 `sidereal_chart`；默认关闭，所有既有调用保持热带
  输出；应用界面/LAP 仍不提供开关

## 背景

ADR-0231 已提供 `western::sidereal_chart(chart, system, kind)`，可把
一张热带 `Chart` 转为恒星黄道盘，并保留相位、落宫、黄纬与请求等字段。
但它仍是独立转换函数：`ChartOptions`/`build_chart` 没有恒星模式，应用与
各盘种无法通过既有请求结构显式选择恒星黄道。直接把恒星加入 `ChartOptions`
会引入 ayanamsa 类型到 `western.hpp`，而 `ayanamsa.hpp` 已包含
`western.hpp` 以提供 `sidereal_chart`；因此先把
`AyanamsaSystem`/`AyanamsaKind` 放进独立的类型头，避免循环包含。

## 决定

1. 新增 `qizheng/ayanamsa_types.hpp`：保存既有
   `AyanamsaSystem`（`FaganBradley`/`Lahiri`）与
   `AyanamsaKind`（`Mean`/`True`）枚举及其注释；
   `ayanamsa.hpp` 与 `western.hpp` 都包含此头；枚举含义和值不变。
2. `western.hpp` 新增 `SiderealOptions`：
   `enabled`（默认 false）、`system`（默认 `FaganBradley`）与 `kind`
   （默认 `True`）；`ChartOptions` 末尾追加
   `SiderealOptions sidereal{}`。默认关闭使既有 `ChartRequest`/
   `ChartOptions` 调用和所有盘种保持热带输出。
3. `build_chart`：
   - 先按既有热带流程（provider 视黄经、速度、宫头、相位等）构建
     `Chart`；
   - 若 `request.options.sidereal.enabled`，复制该热带盘并把副本的
     `request.options.sidereal` 清空，再调用
     `sidereal_chart(copy, system, kind)`；返回其 `chart`。因此输出的
     星体、星座、速度、上升/中天与宫头为恒星黄经，`request.options.
     sidereal` 记录实际启用的体系/平真；其他请求字段不变；
   - 转换失败带 `build chart sidereal:` 上下文并返回错误；
   - `sidereal.enabled=false` 时仍直接返回原热带盘，结果与旧版本一致。
4. `sidereal_chart`：
   - 若输入 `Chart::request.options.sidereal.enabled` 已为真，返回
     `sidereal chart: input Chart is already marked sidereal`，避免对
     恒星盘再次扣除 ayanamsa；
   - 成功结果的 `request.options.sidereal` 设为 `{true, system, kind}`，
     其余 `request` 字段不变（更新 ADR-0231 中“请求保持不变”的表述）。
5. 通过 `ChartOptions` 透传的派生盘（重置、戴维森、马盘、次限/三限
   等调用 `build_chart` 的路径）会在启用恒星选项时得到恒星输出；默认
   不启用，故既有盘种/应用/LAP 行为不变。本轮不逐个修改盘种 API、应用
   界面或 LAP，也不为返回的 `Chart` 增加额外字段。
6. 不包含：应用输入面板/LAP 的恒星开关、盘种选择器、恒星黄道在
   `build_davison_chart`/`build_marks_chart` 等中的默认策略调整、
   其他 ayanamsa 体系/动态星位、对相位/落宫/宫位制/黄纬的独立重算、
   固定恒星接入 `Chart`、其他恒星盘种或页面。

## 验证

- 桩测试延伸 ADR-0231 的 `sidereal_chart` 测试：输出盘
  `request.options.sidereal` 标记启用及体系/平真，源盘保持未标记，
  `ChartOptions` 默认关闭，已标记盘再次转换返回错误；
- 真实 DE440s：以启用恒星选项的 `ChartRequest` 调用 `build_chart`，
  与对同一热带本命盘直接调用 `sidereal_chart` 的结果逐项比较星体、
  星座、速度/逆行、落宫、上升/中天、十二宫头与相位；核对输出请求
  标记、源盘未变、重复转换被拒绝、非法体系产生错误；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- 恒星黄道的 ayanamsa 定义、平/真含义与来源沿用
  [ADR-0216](0216-ayanamsa-sidereal-zodiac.md)；
- `sidereal_chart` 的转换口径承接
  [ADR-0231](0231-western-sidereal-chart.md)；
- 本仓库只按自身 `Chart`、`ChartOptions` 与 ayanamsa API 实现选项和
  组合，不复制第三方代码、数据表、字符串表或软件资源；不包含上述未
  实现项目或界面/LAP 接入。
