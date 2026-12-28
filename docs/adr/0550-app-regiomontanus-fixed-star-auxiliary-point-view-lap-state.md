# ADR-0550：应用 Regiomontanus 固定恒星至四辅助点主限视图与只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternRegiomontanusFixedStarAuxiliaryPointDirectionsViewModel` 与构造
  函数声明，`WesternViewModel` 新增
  `regiomontanus_fixed_star_auxiliary_point_directions` 可选字段；
  `app/src/western_view_model.cpp` 新增构造函数；`app/src/main.cpp` 在本命
  视图初始构建与每次重建后以星历 provider 构建并写入视图，新增两个只读
  LAP 状态；`app/tests/app_test.cpp` 新增文本/摘要/零速率测试；同步
  `docs/APP.md`、`docs/LAP.md`、`README.md`、`AGENTS.md`；不改页面、盘种、
  布局或既有视觉
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`README.md`、`AGENTS.md`；不新增领域 API 或视觉
- 关联：领域 API 见
  [ADR-0541](0541-western-regiomontanus-fixed-stars-to-auxiliary-points.md)；
  应用视图与只读 LAP 语义状态沿用既有 Regiomontanus 主限视图
  （ADR-0524、ADR-0532～ADR-0538）与固定恒星至七赫尔墨斯点视图
  （ADR-0549）的模式

## 背景

ADR-0541 已提供 Regiomontanus 极球法的六十固定恒星至四辅助点（最多
60 × 4 = 240 条）领域 API，但应用层没有对应视图模型，只读 LAP 也没有
可观测状态。本轮沿用既有 Regiomontanus 语义视图的轻量
`summary`/`entries`/`entries_text` 模式补充固定恒星至四辅助点族，不改页面
视觉，也不改动既有的 Placidus 固定恒星至四辅助点视图。

## 决定

1. 新增 `WesternRegiomontanusFixedStarAuxiliaryPointDirectionsViewModel`，
   字段为 `summary`/`entries`/`entries_text`。
2. `make_western_regiomontanus_fixed_star_auxiliary_point_directions_view_model(
   provider, chart, options, star_options)` 调用
   `primary_directions_from_fixed_stars_to_auxiliary_points_regiomontanus(
   provider, chart, options, star_options)`，按领域顺序生成 N 条
   `Sirius→宿命点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
   （恒星英文名、点位中文名、正逆弧与按时间键换算的年数三位小数；逆向
   年数取非负），摘要为
   `60 固定恒星 · 4 辅助点 · N 条 Regiomontanus 极球法主限弧`（N 为实际
   条数，位置圈极或斜升坐标无定义的恒星/星对跳过）；`entries_text` 以
   ` · ` 连接。
3. 构造函数不修改 `Chart`；失败返回带
   `Regiomontanus fixed star auxiliary point direction view` 上下文的
   错误。
4. `WesternViewModel` 新增可选字段
   `regiomontanus_fixed_star_auxiliary_point_directions`；主程序在本命视图
   初始构建与每次重建后以启动参数 `--primary-direction-time-key` 选定的
   `PrimaryDirectionOptions` 与默认 `FixedStarPositionOptions` 构建；失败
   打印 `Regiomontanus 固定恒星至辅助点主限视图失败` 并留空；不改变页面、
   盘种、布局或既有字段。
5. 只读 LAP 新增两个状态：
   - `state.regiomontanus_fixed_star_auxiliary_point_directions`
     （`Regiomontanus 固定恒星至辅助点主限`）：`summary`；
   - `state.regiomontanus_fixed_star_auxiliary_point_directions_list`
     （`Regiomontanus 固定恒星至辅助点主限列表`）：`entries_text`。
   视图缺失或失败时为空；只读，不改变既有状态。
6. 应用测试：桩 provider 独立调用领域 API，按恒星英文名、点位中文名与
   三位小数核对每条文本、`entries_text` 拼接与 `summary`；零速率选项返回
   错误。真实 LAP 读取两个状态：摘要为
   `60 固定恒星 · 4 辅助点 · 240 条 Regiomontanus 极球法主限弧`；列表
   240 条 13697 字符（首条 `Achernar→宿命点 直接 335.319° 335.319 年 逆向
   24.681° 24.681 年`，末条 `Zubeneschamali→西降点 直接 100.654°
   100.654 年 逆向 259.346° 259.346 年`）；LAP 启动与关闭正常、无
   `qizheng_app` 残留。
7. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.08 秒、
   `qizheng.chart_jpl` 4.08 秒、`qizheng.app` 7.74 秒）；文档相对链接
   6706 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
8. 兼容性：只新增可选视图字段、视图模型符号与只读 LAP 状态；既有主限
   汇总 24 族、Placidus 固定恒星至四辅助点视图、其他 Regiomontanus 视图、
   页面、盘种与视觉不变。

## 参考

- ADR-0541 的 Regiomontanus 固定恒星至四辅助点领域 API 与测试。
- ADR-0549 的应用 Regiomontanus 固定恒星至七赫尔墨斯点视图与只读 LAP
  状态模式。
- ADR-0524、ADR-0532～ADR-0538 的应用 Regiomontanus 主限视图与只读
  LAP 状态模式。
