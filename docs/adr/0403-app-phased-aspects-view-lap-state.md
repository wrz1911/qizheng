# ADR-0403：应用星体容许度与入相/出相视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternPhasedAspectViewModel`（`summary`、`aspects`、`aspects_text`）、
  `WesternViewModel::phased_aspects` 与
  `make_western_phased_aspect_view_model(chart, options = {})`；
  `app/src/western_view_model.cpp` 以默认 `PhasedAspectOptions`（Lilly
  七政容许度 `{15,12,7,7,8,9,9,0,0,0}`、`Moiety`；三王默认 0 不参与）调用
  `phased_aspects(chart, options)`，生成摘要与逐条文本；`app/src/main.cpp`
  在本命视图初始构建与每次重建后写入 `WesternViewModel::phased_aspects`，
  并新增只读 LAP 状态 `state.phased_aspects`、`state.phased_aspects_list`；
  不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0200](0200-western-phased-aspects-body-orbs.md) 的
  `phased_aspects(chart, options)` 领域 API（只检查合、六合、刑、拱、冲
  五个主相位；按 `first < second` 的 `kBodyOrder` 每对至多一条；默认
  Lilly 七政容许度与 moiety 组合，三王默认 0 不参与；依双方当前视黄经
  速度判定 Applying/Separating/Neither；不读取 `Chart::aspects`、不要求
  宫头/黄纬/角度/地点，不调用星历）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 2.1 节“相位”的现状
  （`Chart::aspects` 仍未含入相/出相字段，应用界面、盘面相位筛选仍只
  显示主相位）

## 背景

星体容许度与入相/出相分析领域 API 已由 ADR-0200 提供，但缺少应用
语义视图与 LAP 状态；缺口清单第 2.1 节与第 18 域均把它列为待接入或
未接入项。本轮沿用前几轮只读语义接入做法，把 `phased_aspects` 接入
`WesternViewModel` 语义字段与只读 LAP 状态，不改变界面视觉、样本盘或
既有主相位表。

## 决定

- 新增 `WesternPhasedAspectViewModel { std::string summary;
  std::vector<std::string> aspects; std::string aspects_text; }`；
  `WesternViewModel` 追加
  `std::optional<WesternPhasedAspectViewModel> phased_aspects`（仅本命
  视图由主程序填充，其他盘种或失败时为空）。
- 新增 `make_western_phased_aspect_view_model(chart, options = {})`，
  以 `phased_aspects(chart, options)` 的结果生成：`summary` 为
  `十曜 · 星体容许度 · N 条入相出相相位`；`aspects` 按领域顺序为每条
  `第一星体中文名 相位中文名 第二星体中文名 入相/出相/无 分离 N.NNN°
  偏差 N.NNN° 容许 N.NNN°`（分离为实际角距、偏差为 `orb_deg`、容许为
  `allowed_orb_deg`，均为三位小数）；`aspects_text` 以 ` · ` 连接。
  错误加 `phased aspect view: ` 前缀；不调用星历、不修改 `Chart`、
  既有相位表、盘种或页面。
- `app/src/main.cpp` 在本命视图初始构建与每次输入重建后调用该视图函数，
  写入 `WesternViewModel::phased_aspects`；LAP 新增只读
  `state.phased_aspects`（摘要）与 `state.phased_aspects_list`
  （逐条文本）。不改变页面、盘种、布局、绘制或截图；不含次相位星体
  容许度、按相位分层容许度、orb 等级、外行星默认容许度或页面。

## 验证

- `app/tests/app_test.cpp` 以测试本命盘独立调用 `phased_aspects(chart)`
  （默认 Lilly 七政容许度、`Moiety`），按第一/第二星体中文名、相位
  中文名、入相/出相/无与三位小数独立拼装逐条文本，核对 `aspects`、
  `aspects_text` 与 `summary`（`十曜 · 星体容许度 · N 条入相出相相位`），
  且默认文本不含天王星/海王星/冥王星；`Sum` 组合选项下条数与摘要同
  直接领域结果；非有限黄经返回错误；`ctest -R 'qizheng.app$'` 通过约
  8.30 秒。
- 真实 LAP（应用 `build-app/app/qizheng_app`，默认测试盘）：初始
  `state.phased_aspects` 为 `十曜 · 星体容许度 · 11 条入相出相相位`，
  `state.phased_aspects_list` 首条 `太阳 合相 月亮 出相 分离 7.779°
  偏差 7.779° 容许 13.500°`；通过“时间/地点”面板把星盘时刻改为 UTC
  2025-12-01 12:00:00 后，列表更新（首条 `太阳 拱相 月亮 出相 分离
  131.137° 偏差 11.137° 容许 13.500°`），摘要仍为 `十曜 · 星体容许度 ·
  11 条入相出相相位`；启动到读取约 8.16 秒。
- 页面、盘种、视觉与截图不变；`Chart::aspects`、既有相位表与应用主相位
  显示不受本视图影响。

## 来源与边界

- 容许度表、moiety/sum 组合、主相位匹配与入相/出相判定沿用
  [ADR-0200](0200-western-phased-aspects-body-orbs.md)；
- 应用只读语义视图与 LAP 状态做法沿用
  [ADR-0400](0400-app-davison-chart-view-lap-state.md)、
  [ADR-0401](0401-app-marks-chart-view-lap-state.md) 与
  [ADR-0402](0402-app-relocation-chart-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
