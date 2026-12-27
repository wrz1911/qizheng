# ADR-0306：七政现代 360° 宿度接入视图模型与 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/view_model.hpp` 的 `ChartViewModel`
  追加 `modern_mansion_start_longitudes_deg`、`modern_mansions_available`
  与 `modern_mansion_degrees`；`make_chart_view_model` 调用星历层
  `modern_mansion_start_longitudes_deg` 与 `locate_modern_mansion` 填充；
  `app/src/main.cpp` 新增 LAP 状态 `state.modern_mansion_starts` 与
  `state.modern_mansions`；`app/tests/app_test.cpp` 增加独立核对；不改变
  盘面绘制、宿制选择器、界面、截图或既有 LAP 对象
- 范围：`app/src/view_model.hpp`、`app/src/view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0301](0301-qizheng-modern-360-mansion-scheme.md) 的现代
  360° 宿度星历层 API（标准今距星日期真黄道视黄经定界），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 3 域“现代 360° 宿度……
  待接入页面/宿制选择器”
- 决定：把现代 360° 宿度数据接入七政视图模型，并新增两条只读 LAP 语义
  状态；盘面仍按授时历宿度绘制，现代宿制选择器等待人工视觉配合，不在
  本轮改动

## 背景

第 50 轮在星历层实现了现代 360° 宿度（ADR-0301）：以标准今距星
（GoodStar/何柏良星表）的日期真黄道视黄经为各宿起点，提供
`modern_mansion_start_longitudes_deg(jd_tdb)` 与
`locate_modern_mansion(apparent_ecliptic_longitude_deg, jd_tdb)`。
缺口清单仍记“待接入页面/宿制选择器”。应用界面视觉细节需人工配合；
本轮先做不改视觉的数据接入：视图模型保存现代宿度数据，LAP 以只读
语义状态暴露，供自动化核对与后续界面选择器使用。

## 决定

1. `app/src/view_model.hpp` 的 `ChartViewModel` 追加（非视觉字段）：
   - `std::array<double, kMansionCount> modern_mansion_start_longitudes_deg`
     （28 宿起点，失败时装零且可用性为 false）；
   - `bool modern_mansions_available = false`；
   - `std::array<std::string, kChartBodyCount> modern_mansion_degrees`
     （十一曜逐曜“宿名 + 360 度制入宿度”，两位小数；紫气无实测黄经
     或计算失败时为空）。
2. `make_chart_view_model` 用 `request.jd_tdb` 调用
   `modern_mansion_start_longitudes_deg`；成功时保存起点，并对
   `Chart` 中每个带 `ecliptic_longitude_deg` 的星曜调用
   `locate_modern_mansion` 生成文本“宿名 度”（如“角 1.23”）；失败时
   只留空/全零，不使整个七政视图失败，保持既有视图可用。
3. `app/src/main.cpp` 新增两个 LAP 状态：
   - `state.modern_mansion_starts`：28 个现代宿起点，以 `, ` 分隔、
     三位小数；不可用时为空；
   - `state.modern_mansions`：十一曜逐曜“星名 宿名 度”或“星名 —”
     （紫气无实测黄经或该曜计算失败时为 `—`），每曜一行；视图不可用
     或现代宿度不可用时为空。
4. 不修改盘面宿带/宿名/刻度（仍按 `mansion_start_longitudes_deg`
   授时历宿度绘制）、圆周几何、LAP 既有对象、截图与 LAP 菜单；不把
   现代宿度写入 `Chart`、`MansionScheme` 或 `Chart` 的宿字段。
5. 现代宿度起点与逐曜文本只是数据/语义状态；界面若将来加入宿制选择器，
   应以本视图字段为数据源，并按人工视觉验收另行记录 ADR。

## 测试

- `app/tests/app_test.cpp`（`qizheng.app`）在首个 `make_chart_view_model`
  结果上核对：
  - `modern_mansions_available` 为真，28 个起点与直接调用
    `modern_mansion_start_longitudes_deg(request.jd_tdb)` 逐项一致
    （1e-12°）；
  - 对每个带 `ecliptic_longitude_deg` 的七政星体，`
    modern_mansion_degrees` 等于独立调用
    `locate_modern_mansion` 后的“宿名 + 两位小数度数”；
  - 无实测黄经的星体（紫气）对应文本为空；
  - 既有视图模型、盘面、LAP 与其余 app 测试全部继续通过。
- 领域侧 `tests/mansion_star_test.cpp`（`qizheng.mansion_star`）既有
  现代宿度测试继续通过。

## 后果

- 七政视图模型与 LAP 可读出标准今距星口径的现代 360° 宿度数据，供
  自动化核对与后续界面接入；盘面、宿制选择器、截图和视觉交互不变。
- 未实现：盘面按现代宿度重绘、宿制选择器、页面视觉验收、
  授时历觜/参异说的现代变体、其他星表/岁差口径或解释文本。

## 来源与边界

现代 360° 宿度口径、标准今距星集与错误边界沿用
[ADR-0301](0301-qizheng-modern-360-mansion-scheme.md) 与
[docs/MANSIONS.md](../MANSIONS.md)；本轮只做应用层视图与 LAP 语义
状态的数据接入，不新增或复制第三方数据表、代码或字符串。
