# ADR-0532：应用 Regiomontanus 月球虚点主限视图与只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternRegiomontanusLunarPointDirectionsViewModel` 与构造函数声明，
  `WesternViewModel` 新增 `regiomontanus_lunar_point_directions` 可选
  字段；`app/src/western_view_model.cpp` 新增构造函数；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后以星历 provider
  构建并写入视图，新增两个只读 LAP 状态；`app/tests/app_test.cpp` 新增
  文本/摘要/零速率测试；同步 `docs/APP.md`、`docs/LAP.md`、`README.md`、
  `AGENTS.md`；不改页面、盘种、布局或既有视觉
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`README.md`、`AGENTS.md`；不新增领域 API 或视觉
- 关联：领域 API 见
  [ADR-0529](0529-western-regiomontanus-lunar-points.md)；应用视图与
  只读 LAP 语义状态沿用既有 Regiomontanus 主限视图（ADR-0524）与固定
  恒星月球虚点主限视图（ADR-0479）的模式

## 背景

ADR-0529 已提供 Regiomontanus 极球法的十曜至六月球虚点（60 条）领域
API，但应用层没有对应视图模型，只读 LAP 也没有可观测状态。既有主限
汇总视图只覆盖原 24 族（Placidus 等），ADR-0524 只接入了 Regiomontanus
星体间与十二宫头两族；本轮沿用其轻量 `summary`/`entries`/`entries_text`
模式，补充月球虚点族，不改页面视觉。

## 决定

1. 新增 `WesternRegiomontanusLunarPointDirectionsViewModel`，字段为
   `summary`/`entries`/`entries_text`。
2. `make_western_regiomontanus_lunar_point_directions_view_model(provider,
   chart, options)` 调用
   `primary_directions_to_lunar_points_regiomontanus(provider, chart,
   NodeModel::TrueNode, options)`（应用显式选择真交点），按领域顺序生成
   60 条 `太阳→北交点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
   （完整中文星体名与虚点名、正逆弧与按时间键换算的年数三位小数；逆向
   年数取非负），摘要为
   `十曜 · 6 月球虚点 · 60 条 Regiomontanus 极球法主限弧`；
   `entries_text` 以 ` · ` 连接。
3. 构造函数不修改 `Chart`；失败返回带
   `Regiomontanus lunar point direction view` 上下文的错误。
4. `WesternViewModel` 新增可选字段
   `regiomontanus_lunar_point_directions`；主程序在本命视图初始构建与
   每次重建后以启动参数 `--primary-direction-time-key` 选定的
   `PrimaryDirectionOptions` 与星历 provider 构建；失败打印
   `Regiomontanus 月球虚点主限视图失败` 并留空；不改变页面、盘种、
   布局或既有字段。
5. 只读 LAP 新增两个状态：
   - `state.regiomontanus_lunar_point_directions`（`Regiomontanus 月球
     虚点主限`）：`summary`；
   - `state.regiomontanus_lunar_point_directions_list`（`Regiomontanus
     月球虚点主限列表`）：`entries_text`。
   视图缺失或失败时为空；只读，不改变既有状态。
6. 应用测试：桩 provider 独立调用领域 API，按完整中文星体名与虚点名、
   三位小数核对每条文本、`entries_text` 拼接与 `summary`；零速率选项
   返回错误。真实 LAP 读取两个状态：摘要为
   `十曜 · 6 月球虚点 · 60 条 Regiomontanus 极球法主限弧`；列表 60 条
   3135 字符（首条 `太阳→北交点 直接 109.741° 109.741 年 逆向
   250.259° 250.259 年`，末条 `冥王星→真近地点 直接 112.064° 112.064
   年 逆向 247.936° 247.936 年`）；LAP 启动与关闭正常、无 `qizheng_app`
   残留。
7. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.10 秒、
   `qizheng.chart_jpl` 3.93 秒、`qizheng.app` 8.49 秒）；文档相对链接
   6615 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
8. 兼容性：只新增可选视图字段、视图模型符号与只读 LAP 状态；既有主限
   汇总 24 族、其他 Regiomontanus 视图、页面、盘种与视觉不变。

## 参考

- ADR-0529 的 Regiomontanus 月球虚点领域 API 与测试。
- ADR-0524 的应用 Regiomontanus 主限视图与只读 LAP 状态模式。
- 既有固定恒星月球虚点主限视图（ADR-0479）的
  `summary`/`entries`/`entries_text` 格式。
