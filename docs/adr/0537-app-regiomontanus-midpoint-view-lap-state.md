# ADR-0537：应用 Regiomontanus 本命中点主限视图与只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternRegiomontanusMidpointDirectionsViewModel` 与构造函数声明，
  `WesternViewModel` 新增 `regiomontanus_midpoint_directions` 可选字段；
  `app/src/western_view_model.cpp` 新增构造函数；`app/src/main.cpp` 在
  本命视图初始构建与每次重建后构建并写入视图，新增两个只读 LAP 状态；
  `app/tests/app_test.cpp` 新增文本/摘要/零速率测试；同步
  `docs/APP.md`、`docs/LAP.md`、`README.md`、`AGENTS.md`；不改页面、
  盘种、布局或既有视觉
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`README.md`、`AGENTS.md`；不新增领域 API 或视觉
- 关联：领域 API 见
  [ADR-0530](0530-western-regiomontanus-midpoints.md)；应用视图与只读
  LAP 语义状态沿用既有 Regiomontanus 主限视图（ADR-0524、ADR-0532、
  ADR-0533、ADR-0534、ADR-0535、ADR-0536）与固定恒星本命中点主限视图
  （ADR-0472）的模式

## 背景

ADR-0530 已提供 Regiomontanus 极球法的十曜至本命中点（66 对中点 ×
direct/opposite，1320 条）领域 API，但应用层没有对应视图模型，只读 LAP
也没有可观测状态。既有主限汇总视图只覆盖原 24 族（Placidus 等），
ADR-0524、ADR-0532、ADR-0533、ADR-0534、ADR-0535 与 ADR-0536 已接入
星体间、十二宫头、月球虚点、十曜映点、宫头映点、七赫尔墨斯点与四辅助点
七族；本轮沿用相同的轻量 `summary`/`entries`/`entries_text` 模式补充本命
中点族，不改页面视觉。

## 决定

1. 新增 `WesternRegiomontanusMidpointDirectionsViewModel`，字段为
   `summary`/`entries`/`entries_text`。
2. `make_western_regiomontanus_midpoint_directions_view_model(chart,
   options)` 调用
   `primary_directions_to_midpoints_regiomontanus(chart, options)`，按
   领域顺序生成 1320 条
   `太阳→太阳/月亮 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
   （对点条目在 ` 直接` 前加 ` 对点`；完整中文星体名与中点锚点名、正逆弧
   与按时间键换算的年数三位小数；逆向年数取非负），摘要为
   `十曜 · 66 对中点 · 1320 条 Regiomontanus 极球法主限弧`；
   `entries_text` 以 ` · ` 连接。
3. 构造函数不调用星历、不修改 `Chart`；失败返回带
   `Regiomontanus midpoint direction view` 上下文的错误。
4. `WesternViewModel` 新增可选字段
   `regiomontanus_midpoint_directions`；主程序在本命视图初始构建与每次
   重建后以启动参数 `--primary-direction-time-key` 选定的
   `PrimaryDirectionOptions` 构建；失败打印
   `Regiomontanus 本命中点主限视图失败` 并留空；不改变页面、盘种、布局
   或既有字段。
5. 只读 LAP 新增两个状态：
   - `state.regiomontanus_midpoint_directions`（`Regiomontanus 本命中点
     主限`）：`summary`；
   - `state.regiomontanus_midpoint_directions_list`（`Regiomontanus 本命中
     点主限列表`）：`entries_text`。
   视图缺失或失败时为空；只读，不改变既有状态。
6. 应用测试：桩盘独立调用领域 API，按完整中文星体名与中点锚点名、
   ` 对点` 标记与三位小数核对每条文本、`entries_text` 拼接与 `summary`；
   零速率选项返回错误。真实 LAP 读取两个状态：摘要为
   `十曜 · 66 对中点 · 1320 条 Regiomontanus 极球法主限弧`；列表 1320 条
   73963 字符（首条 `太阳→太阳/月亮 直接 4.058° 4.058 年 逆向 355.942°
   355.942 年`，末条 `冥王星→上升/中天 对点 直接 341.635° 341.635 年
   逆向 18.365° 18.365 年`）；LAP 启动与关闭正常、无 `qizheng_app` 残留。
7. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.18 秒、
   `qizheng.chart_jpl` 4.42 秒、`qizheng.app` 8.60 秒）；文档相对链接
   6635 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
8. 兼容性：只新增可选视图字段、视图模型符号与只读 LAP 状态；既有主限
   汇总 24 族、其他 Regiomontanus 视图、页面、盘种与视觉不变。

## 参考

- ADR-0530 的 Regiomontanus 本命中点领域 API 与测试。
- ADR-0524/ADR-0532/ADR-0533/ADR-0534/ADR-0535/ADR-0536 的应用
  Regiomontanus 主限视图与只读 LAP 状态模式。
- ADR-0472 的固定恒星本命中点主限视图
  `summary`/`entries`/`entries_text` 格式。
