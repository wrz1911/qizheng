# ADR-0150：西洋与比较盘中心摘要点击提示

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：西洋单/双轮与比较盘两列的中心小圆
  （`0.10R`）支持点击提示，显示副标题、上升、中天与可用福点；
  应用测试、真实 LAP、三套构建、CTest 与全部 LAP 通过；既有截图不
  重拍，新增两张中心提示截图
- 范围：`app/src/western_page.cpp`、`app/src/western_page.hpp`、
  `app/src/shell.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/JAVA-RENDERING.md`、`README.md`、`AGENTS.md`；
  不改西洋盘绘制、盘种、视图模型、领域计算或输入面板
- 承接：[ADR-0125](0125-western-wheel-body-tip.md) 的星曜圆点、
  [ADR-0135](0135-western-ring-tip.md) 的星座带/宫位环、
  [ADR-0137](0137-western-body-label-tip.md) 的星名标签、
  [ADR-0140](0140-western-angle-tip.md) 的升/中天标记与
  [ADR-0142](0142-western-aspect-tip.md) 的相位线，补齐西洋轮盘中心
  区域的点击提示
- 决定：复用现有 `state.wheel_tip` 与浮层，不新增常驻面板、命令、
  agency 对象或 LAP 状态；不复制 Java Moira 的 GPL 代码、`.prop`
  表或截图资源

## 背景

西洋单轮与双轮盘的中央是相位圆（`0.40R`），相位线从圆内穿过；此前
只有星曜圆点、星名标签、星座带/宫位环、升/中天标记与相位线支持点击
提示，中心本身没有摘要。用户点击轮盘中心时，按现有优先级会先命中的
是经过圆心的相位线，而不是一个能说明当前盘面的中心提示。

Java `ChartData` 的 `center_tip` 主要服务于七政盘；西洋盘的中心区域
没有可直接照搬的提示口径。因此本轮新增一个只使用现有视图字段的
中心摘要，不改变盘面内容。

## 决定

1. 新增内部 `western_wheel_center_tip_at(view, cx, cy, radius, scale,
   x, y)`：当指针在轮盘中心 `0.10R` 小圆内时返回中心摘要；小圆外
   返回空。
2. 提示文本按可用字段拼接：
   - 以“中心”开头；
   - `subtitle` 非空时追加“ · 副标题”，如“本命盘 · Placidus”；
   - `ascendant` 非空时追加“ · 上升 …”；
   - `midheaven` 非空时追加“ · 中天 …”；
   - `fortune_available` 且福点文本非空时追加“ · 福点 …”。
   字段为空时不留下重复分隔符。
3. 单轮页通过 `western_center_tip_at` 按单轮轮盘几何
   （中心 `820,448`、半径 `372`）命中；比较盘左右两列通过
   `western_comparison_center_tip_at` 各按自己的中心 `420/1230`、
   半径 `235` 命中，并在文本前加“第一盘 · ”或“第二盘 · ”前缀。
4. 外壳 `handle_shell_pointer` 的西洋单轮派发顺序改为：星曜圆点、
   圆点命中区域、星座带/宫位环、升/中天标记、中心摘要、相位线；
   比较盘两列同样在升/中天标记之后、相位线之前加入中心摘要。圆点和
   环层仍先命中，中心小圆因此不再被经过圆心的相位线抢占。
5. 不改变既有绘制、标签避让、相位线、视图模型字段、LAP 状态与浮层
   样式；不实现鼠标悬停、提示内交互、比较盘跨盘相位提示或盘间表格
   格式文本。

## 依据

- 中心小圆内没有绘制需要点击的对象；相位线穿过圆心时会自然命中，
  而中心摘要能稳定说明当前盘种、宫制、上升、中天与福点；
- 文本全部来自现有 `WesternViewModel` 字段（副标题、上升、中天、
  福点），不新增格式化规则或领域概念；
- 比较盘两列的中心、半径与本盘视图已由现有页面几何确定，直接复用
  同一内部函数即可保持两列独立。

## 验证

- `qizheng.app` 核对：
  - 单轮中心摘要含“中心、副标题、上升、中天、福点”，中心外
    `0.20R` 与 `(10,50)` 不命中，外壳点击中心写入并点击空白清除；
  - 比较盘第一/第二盘中心摘要各带“第一盘 · / 第二盘 ·”前缀且含
    各自上升/中天，两列中心外不命中，外壳点击与清除正常；
- 真实 LAP（默认参数 `--chart-kind western --utc 2025-08-01T12:00:00
  --latitude 39.9042 --longitude 116.4074`）：
  - 单轮点击 `(810,458.1)` 得到“中心 · 本命盘 · Placidus · 上升
    水瓶 22°17′ · 中天 射手 8°29′ · 福点 天蝎 22°36′”；
  - 比较盘（第一盘 2025-08-01 04:00 UTC 北京，第二盘 2010-05-15
    08:30 UTC 上海）点击 `(436.7,348.0)` 与 `(1192.7,348.0)` 得到
    “第一盘 · 中心 · 本命盘 · Placidus · 上升 天秤 29°00′ · 中天
    狮子 4°06′ · 福点 摩羯 25°03′”与“第二盘 · 中心 · 本命盘 ·
    Placidus · 上升 天秤 27°25′ · 中天 巨蟹 29°46′ · 福点 天蝎
    13°52′”；点击 `(1200,800)` 清空；
- 既有西洋星座带/宫位环 LAP 原先在圆心断言“空”，比较盘环层 LAP
  原先在圆心断言相位文本；本轮改为核对中心摘要，其余环层与相位线
  LAP 断言不变并通过；
- 全部 29 条真实 Wayland LAP、三套构建（含 `-Wall -Wextra -Wpedantic`
  严格警告构建）、CTest（18/18、19/19、19/19）通过；新增
  `qizheng-western-center-tip-2025.png` 与
  `qizheng-western-comparison-center-tip-2025.png`，其余截图不变。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [JAVA-RENDERING.md](../JAVA-RENDERING.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [western_page.hpp](../../app/src/western_page.hpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [shell.cpp](../../app/src/shell.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0125](0125-western-wheel-body-tip.md)、
  [ADR-0135](0135-western-ring-tip.md)、
  [ADR-0137](0137-western-body-label-tip.md)、
  [ADR-0140](0140-western-angle-tip.md)、
  [ADR-0142](0142-western-aspect-tip.md)。
