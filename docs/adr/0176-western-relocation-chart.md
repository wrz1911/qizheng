# ADR-0176：西洋重置盘（Relocation Chart）

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `build_relocation_chart(provider, natal,
  new_location)`；以本命请求的同一时刻与选项、仅替换地点重建盘；不修改
  `Chart` 已有字段、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不引入星历数据、
  依赖、数据文件或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)（西洋盘种
  边界）、[ADR-0033](0033-western-secondary-progression.md)（推运时间键的
  领域层边界）与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“重置盘”
  条目
- 决定：重置盘只做“同出生时刻、换地点重建”的领域映射，复用既有
  `build_chart`；不把时区/城市库、迁移后的推运/返照或解释层混入本函数

## 背景

第三方功能缺口表把“重置盘”列为缺失（第 13 域）。公开占星资料对重置盘
（relocation chart，换地点盘）的定义一致：出生时刻保持不变，星体在本命
盘中的星座与度数、彼此相位不变；只按新地点的经纬度重算上升、中天与
十二宫头，因而星体的落宫可能改变。公开说明也强调，必须由时区/输入层
先固定“同一出生瞬间”，重置盘本身不再重复民用时到 UT 的换算。

本仓库的 `ChartRequest` 已经显式保存 TDB、UT1、TT、地理坐标、宫制与
相位容许度；`build_chart` 由这些字段生成角度、宫头、十曜与相位。
`Chart` 又完整保存了构建它的 `ChartRequest`。因此重置盘不需要新的星历
算法或新的时间换算：它只是“复制请求、替换地点、重算盘”的领域层封装，
同时保证调用方不会在界面层手工复制时间字段时漏掉 UT1/TT 或改变宫制。

## 决定

1. 在 `western.hpp` 新增并实现
   `build_relocation_chart(const EphemerisProvider& provider,
   const Chart& natal, const GeoLocation& new_location)`，放在
   `src/western.cpp`，属于 `qizheng_core`。
2. 语义固定为：
   - 以 `natal.request` 为模板，保留 `jd_tdb`、`jd_ut1`、`jd_tt` 与
     `ChartOptions`（包括宫制和全部相位容许度）；
   - 仅将 `location` 替换为 `new_location`，以该请求调用既有
     `build_chart`；
   - 结果的 `Chart::request.location` 为新地点；上升、中天、十二宫头与
     每颗星的落宫按新地点重算；星体黄经/黄纬、速度/逆行与相位由同一
     provider 在同一时刻重建；
   - 不修改输入 `natal`。
3. 新地点的经度须有限，纬度须有限且位于 `(-90, 90)`；否则返回
   `relocation chart requires a valid geographic location`。复用
   `build_chart` 对时间、provider、宫制、相位容许度与极区宫制的全部校验；
   其错误前加 `relocation chart: ` 前缀返回。
4. 复用既有宫制行为，不静默降级：例如新地点位于极区而本命宫制为
   Placidus 时，仍按 `build_chart` 的错误路径失败；调用方若想改用整宫制
   或其他宫制，须先在 `ChartRequest` 中显式选择并重建本命，再调用本函数。
5. 本轮不新增盘种、菜单、输入面板字段、LAP 节点或页面，也不处理城市库、
   时区/DST/真太阳时、迁移地点的流年/推运/三限/返照、重置盘的解释文本
   或与时空盘（戴维森）/马盘的换算。调用方需要显示迁移后的其他盘种时，
   应在应用层显式复用本函数或 `build_chart`，而不是把时间/地点隐式写入。
6. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源

- 重置盘公开定义：出生时刻不变、行星星座度数不变、上升/中天与十二宫头
  按新地点重算，参考
  [generateRelocationChart](https://pub.dev/documentation/roxyapi/latest/roxyapi/AstrologyApi/generateRelocationChart.html)
  与 [Relocated Chart Factory](https://github.com/g-battaglia/kerykeion/blob/b81527d689991f806f8ea991364b7c3fed4c4c41/site/docs/relocated_chart_factory.md)；
- “相位不变、角度随地点改变”的公开说明另见
  [US Patent 4,304,554](http://patentimages.storage.googleapis.com/cc/ba/2f/22ae2d35e3d2f6/US4304554.pdf)；
- 时区应固定同一出生瞬间、领域只接受显式瞬时，沿用
  [ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md) 与
  [ADR-0018](0018-in-app-time-location-input.md)。

实现是本仓库按公开定义自行编写的请求复制与 `build_chart` 重组，不复制
上述资料或任何第三方代码、数据表、字符串表或资源。

## 后果

- 第三方缺口表中“重置盘”由“缺”变为“部分（领域 API）”：可有明确入口
  地由本命盘重算新地点盘，但尚无重置盘页面/输入面板与迁移后的其他盘种；
  总计数相应变为“完整 8、部分 13、缺 4”“8/25 完整，21/25 有入口”。
- 领域层只依赖既有 `Chart` 与 `build_chart`，不新增星历数据或目标依赖；
  桩测试可覆盖选项保持与新地点重算，真实 DE440s 测试核对同一时刻的
  星体/相位与角度/宫位差异。
- 重置盘的“同地点”调用等价于用同一请求重新构建本命盘；不做额外的
  解释文本、方位线、迁居城市库或流年/推运整合。
- 未来应用若新增重置盘页或输入面板，可由本函数复用同一语义，避免在
  界面层另行复制时间尺度或宫制选项。
