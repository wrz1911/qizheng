# ADR-0359：应用行星宗派半球（halb）与 hayz 视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternHayzViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternHayzViewModel> hayz`；新增
  `make_western_hayz_view_model(chart)`；`app/src/western_view_model.cpp`
  调用 `planetary_hayz(chart)`，经 `sect_membership_name`、
  `zodiac_sign_name`、`classical_ruler_name` 与本地性别映射生成七古典
  行星的 halb/hayz 文本；`app/src/main.cpp` 在本命视图初始构建与每次
  重建后填充该字段，并新增只读 LAP 状态 `state.hayz` 与
  `state.hayz_list`；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0221](0221-western-halb-hayz.md) 的 halb/hayz 领域 API
  （`planetary_hayz(chart)`：al-Biruni 常见口径，昼生/夜生行星按本命
  昼夜与地平线上下定 halb，在 halb 基础上星座性别与行星自身性别一致
  定 hayz；水星为共、中性不判；几何高度按视黄经/黄纬、真黄赤交角、
  GAST 与地理纬度求，不修正折射；不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典尊贵”节宗派半球与
  hayz 已有独立领域 API 而未接入应用的现状

## 背景

行星 halb/hayz 领域 API 已由 ADR-0221 提供：`planetary_hayz(chart)`
返回本命昼夜与七古典行星（日、月、水、金、火、木、土）的宗派归属、
自身性别、所在星座、几何高度、地平线上下与 halb/hayz 判定；水星为共，
采用中性口径不判。应用侧已有喜乐宫与必然尊贵评分等古典参数语义视图，
但 halb/hayz 仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做该
视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternHayzViewModel`（`day_chart`、`summary`、
   `bodies`、`bodies_text`），并在 `WesternViewModel` 中追加可选
   `hayz`；新增 `make_western_hayz_view_model(chart)`。
2. 计算口径：
   - 调用 `planetary_hayz(chart)`；
   - `bodies` 按日、月、水、金、火、木、土顺序保存每条
     `星体中文名 宗派归属 性别 星座 高度 数值° 地平线上/地平线下
     halb/非halb hayz/非hayz`；水星（共、中性）以 `不判` 代替 halb/hayz
     两段；
   - `summary` 为 `昼盘/夜盘 · halb N · hayz M`（N、M 为将判定为 halb/
     hayz 的星体数）；`bodies_text` 以 ` · ` 连接；
   - 候选/地点/地球定向等输入不满足领域要求（如地点纬度 90°）时返回
     带 `hayz view` 上下文的错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::hayz`；LAP 新增只读 `state.hayz`（摘要）与
   `state.hayz_list`（七古典行星文本）；不改页面、盘种、布局、绘制或
   截图。
4. 真实 LAP 读取（默认测试盘）：`state.hayz` 为
   `夜盘 · halb 1 · hayz 0`；`state.hayz_list` 为 7 条（首条 `太阳
   昼生 阳 天蝎 高度 -69.781° 地平线下 halb 非hayz`，水星为 `水星 共
   中性 天蝎 高度 -70.534° 地平线下 不判`，木星/土星地平线上但非halb）；
   启动到读取约 7.97 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `planetary_hayz(chart)` 核对 `summary`、`day_chart`、7 条星体文本与
   `bodies_text`；地点纬度 90° 返回错误；三套构建零告警，CTest 19/19、
   20/20、20/20，文档相对链接扫描 0 缺失，`git diff --check` 与 LAP
   冒烟通过。

## 后果

- 应用可经 LAP 读取本命七古典行星的 halb/hayz 状态、宗派归属、性别、
  所在星座、几何高度与地平线上下；每次本命视图重建计算一次（只用视
  黄经/黄纬、地球定向、真黄赤交角与地点，不调用星历），不进入每帧绘制；
  真实星历下启动到读取完成约 7.97 秒。
- 页面、盘种、视觉与截图不变；本视图不含其他流派差异规则、水星
  morning/evening 阶段补判、解释文本或页面。

## 来源与边界

- halb/hayz 的口径、性别表、高度算法与水星中性规则沿用
  [ADR-0221](0221-western-halb-hayz.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0358](0358-app-light-transfer-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
