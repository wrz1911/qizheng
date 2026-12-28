# ADR-0548：应用 Regiomontanus 十曜至固定恒星主限视图与只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternRegiomontanusFixedStarDirectionsViewModel` 与构造函数声明，
  `WesternViewModel` 新增 `regiomontanus_fixed_star_directions` 可选字段；
  `app/src/western_view_model.cpp` 新增构造函数；`app/src/main.cpp` 在
  本命视图初始构建与每次重建后以星历 provider 构建并写入视图，新增两个
  只读 LAP 状态；`app/tests/app_test.cpp` 新增文本/摘要/零速率测试；
  同步 `docs/APP.md`、`docs/LAP.md`、`README.md`、`AGENTS.md`；不改页面、
  盘种、布局或既有视觉
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`README.md`、`AGENTS.md`；不新增领域 API 或视觉
- 关联：领域 API 见
  [ADR-0539](0539-western-regiomontanus-fixed-stars.md)；应用视图与只读
  LAP 语义状态沿用既有 Regiomontanus 主限视图（ADR-0524、ADR-0532～
  ADR-0538）的模式

## 背景

ADR-0539 已提供 Regiomontanus 极球法的十曜至固定恒星（最多 600 条）
领域 API，但应用层没有对应视图模型，只读 LAP 也没有可观测状态。
既有主限汇总视图只覆盖原 24 族（其“恒星”行为固定恒星聚合），本轮沿用
既有 Regiomontanus 语义视图的轻量 `summary`/`entries`/`entries_text`
模式补充十曜至固定恒星族，不改页面视觉。

## 决定

1. 新增 `WesternRegiomontanusFixedStarDirectionsViewModel`，字段为
   `summary`/`entries`/`entries_text`。
2. `make_western_regiomontanus_fixed_star_directions_view_model(provider,
   chart, options, star_options)` 调用
   `primary_directions_to_fixed_stars_regiomontanus(provider, chart,
   options, star_options)`，按领域顺序生成 N 条
   `太阳→Achernar 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
   （星体中文名、恒星英文名、正逆弧与按时间键换算的年数三位小数；逆向
   年数取非负），摘要为
   `十曜 · 60 固定恒星 · N 条 Regiomontanus 极球法主限弧`（N 为实际
   条数，位置圈极或斜升坐标无定义的恒星/星对跳过）；`entries_text` 以
   ` · ` 连接。
3. 构造函数不修改 `Chart`；失败返回带
   `Regiomontanus fixed star direction view` 上下文的错误。
4. `WesternViewModel` 新增可选字段
   `regiomontanus_fixed_star_directions`；主程序在本命视图初始构建与每次
   重建后以启动参数 `--primary-direction-time-key` 选定的
   `PrimaryDirectionOptions` 与默认 `FixedStarPositionOptions` 构建；失败
   打印 `Regiomontanus 固定恒星主限视图失败` 并留空；不改变页面、盘种、
   布局或既有字段。
5. 只读 LAP 新增两个状态：
   - `state.regiomontanus_fixed_star_directions`（`Regiomontanus 固定恒星
     主限`）：`summary`；
   - `state.regiomontanus_fixed_star_directions_list`（`Regiomontanus 固定
     恒星主限列表`）：`entries_text`。
   视图缺失或失败时为空；只读，不改变既有状态。
6. 应用测试：桩 provider 独立调用领域 API，按完整中文星体名、恒星英文名
   与三位小数核对每条文本、`entries_text` 拼接与 `summary`；零速率选项
   返回错误。真实 LAP 读取两个状态：摘要为
   `十曜 · 60 固定恒星 · 600 条 Regiomontanus 极球法主限弧`；列表 600 条
   33751 字符（首条 `太阳→Achernar 直接 147.983° 147.983 年 逆向
   212.017° 212.017 年`，末条 `冥王星→Zubeneschamali 直接 284.732°
   284.732 年 逆向 75.268° 75.268 年`）；LAP 启动与关闭正常、无
   `qizheng_app` 残留。
7. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.18 秒、
   `qizheng.chart_jpl` 4.27 秒、`qizheng.app` 8.52 秒）；文档相对链接
   6698 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
8. 兼容性：只新增可选视图字段、视图模型符号与只读 LAP 状态；既有主限
   汇总 24 族、其他 Regiomontanus 视图、页面、盘种与视觉不变。

## 参考

- ADR-0539 的 Regiomontanus 十曜至固定恒星领域 API 与测试。
- ADR-0524、ADR-0532～ADR-0538 的应用 Regiomontanus 主限视图与只读
  LAP 状态模式。
