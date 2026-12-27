# ADR-0402：应用重置盘视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `std::vector<WesternRow> relocation_rows` 与
  `make_western_relocation_view_model(provider, natal, new_location)` 声明；
  `app/src/western_view_model.cpp` 以本命盘与迁移地点调用
  `build_relocation_chart`，再以重置盘自身 `request` 复用
  `make_western_view_model` 的盘面字段；`app/src/shell.hpp` 的
  `ShellViews` 追加 `western_relocation` 指针；`app/src/main.cpp` 新增
  启动参数 `--relocation-latitude`/`--relocation-longitude`（未给出时沿用
  第一盘地点），在初始与输入重建路径重建视图，并新增只读 LAP 状态
  `state.relocation`；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/shell.hpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0176](0176-western-relocation-chart.md) 的重置盘领域 API
  （`build_relocation_chart(provider, natal, new_location)`：保持本命请求的
  `jd_tdb`、`jd_ut1`、`jd_tt` 与 `ChartOptions`，仅替换地点并调用
  `build_chart`；星体位置/速度与相位由同一 provider 在同一时刻重建，
  上升/中天、十二宫头与落宫按新地点重算；不修改本命盘；非法地点、
  provider 失败或新地点下排盘失败返回错误；不新增盘种、界面或 LAP）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 13 域“重置盘”的现状

## 背景

重置盘领域 API 已由 ADR-0176 提供，缺口清单第 13 域仍未接入应用视图或
LAP。本轮沿用戴维森/马盘的只读语义接入做法，把重置盘视图与只读 LAP
信息 `state.relocation` 接入；迁移地点由独立启动参数提供（未给出时沿用
第一盘地点），不增加面板、页面或盘种，不改视觉。

## 决定

- `WesternViewModel` 追加 `relocation_rows`（进入其他盘种时为空）；新增
  `make_western_relocation_view_model(provider, natal, new_location)`。
- 视图以 `build_relocation_chart(provider, natal, new_location)` 得到重置
  盘，错误加 `relocation: ` 前缀；成功时以重置盘自身 `request` 调用
  `make_western_view_model`（错误加 `relocation view: ` 前缀）复用盘面
  字段。`title` 为 `重置盘`、`subtitle` 为 `重置盘 · <宫制>`；本命盘
  与 `Chart` 不被修改。
- `relocation_rows` 固定五行：`本命地点`、`重置地点`（`北纬/南纬 N.NNNN°
  · 东经/西经 N.NNNN°`）、`上升`、`中天`（`本命 <星座度数> · 重置
  <星座度数>`）与 `说明 同出生时刻与宫制 · 仅换地点`。
- `main.cpp` 新增 `Options::relocation_latitude_deg`/
  `relocation_longitude_deg` 与对应启动参数；`build_relocation_location`
  以第一盘地点为基准、按给出的参数覆盖经纬度；初始与每次输入重建时重建
  `western_relocation_view` 并更新 `shell_views.western_relocation`；LAP
  新增只读 `state.relocation`，文本由五行 `relocation_rows` 以 ` · `
  连接；不改变页面、盘种、布局、绘制或截图，不含重置盘页面、迁移地点的
  流年/推运/三限/返照、城市库或解释文本。

## 验证

- `app/tests/app_test.cpp`：以测试本命盘（北京 39.9042°/116.4074°）与新
  地点 10°/20° 独立调用 `build_relocation_chart` 并核对
  `make_western_relocation_view_model` 的标题/副标题、五行信息（本命地点
  39.9042/116.4074、重置地点 10/20、上升/中天对照与说明）、
  `chart.request` 的 TDB/UT1 与重置地点、上升/中天与重置盘一致、太阳
  黄经与本命一致、本命地点与视图未被改写；同地点调用退化为与本命
  上升/中天相同；非法纬度 95° 返回错误；`ctest -R 'qizheng.app$'` 通过
  约 8.20 秒。
- 真实 LAP：应用 `build-app/app/qizheng_app`，默认测试盘本命地点 0°/0°；
  以 `--relocation-latitude 10 --relocation-longitude 20` 启动后
  `state.relocation` 为 `本命地点 北纬 0.0000° · 东经 0.0000° · 重置地点
  北纬 10.0000° · 东经 20.0000° · 上升 本命 狮子 28°04′ · 重置 处女
  20°08′ · 中天 本命 双子 2°19′ · 重置 双子 21°02′ · 说明 同出生时刻与
  宫制 · 仅换地点`，启动到读取约 7.95 秒；不带该参数的启动为
  `本命地点 北纬 0.0000° · 东经 0.0000° · 重置地点 北纬 0.0000° · 东经
  0.0000° · 上升 本命 狮子 28°04′ · 重置 狮子 28°04′ · 中天 本命 双子
  2°19′ · 重置 双子 2°19′ · 说明 同出生时刻与宫制 · 仅换地点`，启动到
  读取约 7.91 秒。
- 页面、盘种、视觉与截图不变；本视图不含重置盘页面、迁移地点的
  流年/推运/三限/返照或城市库。

## 来源与边界

- 重置盘的同一时刻与选项、仅换地点的领域语义沿用
  [ADR-0176](0176-western-relocation-chart.md)；
- 应用只读语义视图与 LAP 状态做法沿用
  [ADR-0400](0400-app-davison-chart-view-lap-state.md) 与
  [ADR-0401](0401-app-marks-chart-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
