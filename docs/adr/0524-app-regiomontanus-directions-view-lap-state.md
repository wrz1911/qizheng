# ADR-0524：应用 Regiomontanus 主限视图与只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternRegiomontanusDirectionsViewModel`、
  `WesternRegiomontanusCuspDirectionsViewModel` 与两个构造函数声明；
  `WesternViewModel` 新增
  `regiomontanus_directions`/`regiomontanus_cusp_directions` 可选字段；
  `app/src/western_view_model.cpp` 新增内部 `body_display_name` 与两个
  构造函数；`app/src/main.cpp` 在本命视图初始构建与每次重建后构建并
  写入视图，新增四个只读 LAP 状态；`app/tests/app_test.cpp` 新增桩盘
  文本/摘要/错误测试；同步 `docs/APP.md`、`docs/LAP.md`、`README.md`、
  `AGENTS.md`；不改页面、盘种、布局或既有视觉
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、星历、
  页面或视觉
- 关联：领域 API 见
  [ADR-0522](0522-western-regiomontanus-primary-directions.md) 与
  [ADR-0523](0523-western-regiomontanus-house-cusps.md)；应用视图与
  只读 LAP 语义状态沿用既有主限汇总（ADR-0319 等）与固定恒星主限
  视图（ADR-0459 等）的模式

## 背景

ADR-0522/0523 已提供 Regiomontanus 极球法的星体间（90 条）与十曜至
十二宫头（120 条）领域 API，但应用层没有对应视图模型，只读 LAP 也没有
可观测状态。既有主限汇总视图只覆盖原 24 族（Placidus 等），固定恒星
主限则各自使用 `summary`/`entries`/`entries_text` 语义视图；本轮沿用
后者的轻量模式，不改页面视觉。

## 决定

1. 新增 `WesternRegiomontanusDirectionsViewModel` 与
   `WesternRegiomontanusCuspDirectionsViewModel`，字段均为
   `summary`/`entries`/`entries_text`。
2. `make_western_regiomontanus_directions_view_model(chart, options)` 调用
   `primary_directions_between_bodies_regiomontanus`，按领域顺序生成
   90 条 `太阳→月亮 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
   （完整中文星体名、正逆弧与按时间键换算的年数三位小数；逆向年数取
   非负），摘要为 `十曜 · 90 条 Regiomontanus 极球法主限弧`；
   `entries_text` 以 ` · ` 连接。
3. `make_western_regiomontanus_cusp_directions_view_model(chart, options)`
   调用 `primary_directions_to_house_cusps_regiomontanus`，按领域顺序
   生成 120 条 `太阳→第1宫 直接 123.456° 123.456 年 逆向 45.678°
   45.678 年`，摘要为 `十曜 · 12 宫头 · 120 条 Regiomontanus 极球法
   主限方向`；`entries_text` 以 ` · ` 连接。
4. 两个构造函数不调用星历、不修改 `Chart`；失败分别返回带
   `Regiomontanus direction view` 与
   `Regiomontanus cusp direction view` 上下文的错误。
5. `WesternViewModel` 新增可选字段 `regiomontanus_directions` 与
   `regiomontanus_cusp_directions`；主程序在本命视图初始构建与每次
   重建后以启动参数 `--primary-direction-time-key` 选定的
   `PrimaryDirectionOptions` 构建；失败分别打印
   `Regiomontanus 星体主限视图失败` 与
   `Regiomontanus 宫头主限视图失败` 并留空；不改变页面、盘种、布局或
   既有字段。
6. 只读 LAP 新增四个状态：
   - `state.regiomontanus_directions`（`Regiomontanus 星体主限`）：
     星体间 `summary`；
   - `state.regiomontanus_directions_list`（`Regiomontanus 星体主限列表`）：
     星体间 `entries_text`；
   - `state.regiomontanus_cusp_directions`（`Regiomontanus 宫头主限`）：
     宫头 `summary`；
   - `state.regiomontanus_cusp_directions_list`
     （`Regiomontanus 宫头主限列表`）：宫头 `entries_text`。
   视图缺失或失败时为空；只读，不改变既有状态。
7. 应用测试：桩盘独立调用两个领域 API，按完整中文星体名与三位小数
   核对每条文本、`entries_text` 拼接与 `summary`；零速率选项返回错误。
   真实 LAP 读取四个状态：摘要分别为
   `十曜 · 90 条 Regiomontanus 极球法主限弧` 与
   `十曜 · 12 宫头 · 120 条 Regiomontanus 极球法主限方向`；星体列表
   90 条 4623 字符（首条 `太阳→月亮 直接 7.226° 7.226 年 逆向
   352.774° 352.774 年`，末条 `冥王星→海王星 直接 55.199° 55.199 年
   逆向 304.801° 304.801 年`）；宫头列表 120 条 6271 字符（首条
   `太阳→第1宫 直接 86.448° 86.448 年 逆向 273.552° 273.552 年`，
   末条 `冥王星→第12宫 直接 175.386° 175.386 年 逆向 184.614°
   184.614 年`）；LAP 启动与关闭正常、无 `qizheng_app` 残留。
8. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.16 秒、
   `qizheng.chart_jpl` 4.29 秒、`qizheng.app` 8.50 秒）；文档相对链接
   6563 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
9. 兼容性：只新增可选视图字段、视图模型符号与只读 LAP 状态；既有
   主限汇总 24 族、固定恒星视图、页面、盘种与视觉不变。

## 参考

- ADR-0522/ADR-0523 的 Regiomontanus 领域 API 与测试。
- 既有应用固定恒星主限视图（ADR-0459、ADR-0461、ADR-0463 等）的
  `summary`/`entries`/`entries_text` 模式。
- 既有主限汇总视图与只读 LAP 状态（ADR-0319 等）。
