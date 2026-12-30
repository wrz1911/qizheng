# ADR-0554：西洋界限分布（distributions through the bounds）

- 状态：已接受（2026-12-31）
- 实现状态（2026-12-31）：`include/qizheng/western.hpp` 新增
  `TermDistributionOrigin`、`TermDistributionOptions`、
  `TermDistributionPeriod`、`TermDistributionSet` 与 `term_distribution`；
  `src/western.cpp`（`qizheng_core`）复用内部 `kEgyptianTerms` 与
  `kPtolemaicTerms` 界表实现分段展开；应用新增
  `WesternTermDistributionViewModel`、
  `make_western_term_distribution_view_model` 与只读 LAP
  `state.term_distribution`/`_list`（默认埃及界、从上升起运、1°/年，
  展示至 80 岁）；`tests/western_test.cpp` 与 `app/tests/app_test.cpp`
  新增测试；同步 `docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改 `Chart`、
  既有庙旺/界查询 API、页面或视觉
- 范围：上述文件与文档；不新增数据表或星历调用
- 关联：承接 ADR-0163 的埃及界与托勒密界表（`TermSystem`）；公开对照
  缺口见 `docs/THIRD-PARTY-GAP.md` 第 8 节

## 背景

公开站点功能对照列出古典时主技法中的界限分布（distributions through
the bounds）。本仓库已有埃及界与托勒密界的查表（用于必然尊贵与接纳），
但没有把黄经按界限逐段展开为时主年龄区间的分布 API。界限分布与主限
同属古典时间术，且纯黄经计算不依赖星历，适合在核心库实现。

## 决定

1. 参数与选项（`TermDistributionOptions`）：
   - `terms`：`TermSystem::Egyptian`（默认）或 `Ptolemaic`，直接复用
     ADR-0163 的内部 `TermSpan{end_deg, ruler}` 表（每星座 5 段，段内
     累计终点度 `end_deg`）；
   - `origin`：`Ascendant`（默认，`chart.angles.ascendant_deg`）、
     `Midheaven`（`chart.angles.midheaven_deg`）或 `Explicit`
     （`start_longitude_deg` 任意有限值归一到 `[0,360)`）；
   - `years_per_degree`：每度对应年数，默认 1.0（须有限且 > 0）；
     `year_days` 默认 365.2422（须有限且 > 0）；`max_years` 为总输出年龄
     跨度（默认 80，须有限且在 `(0, 1200]` 内），末段在该跨度处截断；
   - `converse`：`false`（默认）沿黄经增大方向分布，`true` 沿黄经减小
     方向分布；两种方向下年龄与日期均从出生时点向人生未来递增。
2. 分段算法：令 `dir = converse ? -1 : +1`，在虚拟坐标 `v = dir * lon`
   下遍历所有与目标区间 `[v_start, v_end]`（`v_start = dir * start_lon`、
   `v_end = v_start + max_years / years_per_degree`）相交的界段 `[seg_lo,
   seg_hi)`，每段取交集 `[lo_v, hi_v]`，回算 `start_offset_deg = lo_v -
   v_start`、`end_offset_deg = hi_v - v_start`、`start/end_longitude_deg =
   normalize(dir * lon_v)`、`start/end_years = offset * years_per_degree`
   与 `start/end_jd_tdb = natal_jd_tdb + years * year_days`。相邻段交集
   严格首尾相接、无零长段、首段 `start_offset_deg = 0`、末段 `end_years =
   max_years`；每段完全位于单一星座内，`sign_index` 精确。
3. 校验与边界：非法 `TermSystem` 或 `origin`、非有限 `years_per_degree`/
   `year_days`/`max_years`/起点黄经/本命 TDB、`years_per_degree ≤ 0`、
   `year_days ≤ 0`、`max_years ≤ 0` 或 `> 1200` 均返回带
   `term distribution` 上下文的错误；不调用星历、不修改 `Chart`。
4. 应用与只读 LAP：
   - `make_western_term_distribution_view_model(chart, options)` 生成
     每条 `星座中文名 主星中文名 起黄经°–止黄经° 起年龄–止年龄 岁`（三位小数），
     摘要 `<埃及界|托勒密界> · N 段界限分布`；失败前缀
     `Term distribution view: `；
   - `WesternViewModel` 新增 `term_distribution` 可选字段；主程序默认
     `max_years = 80` 其余默认，初始建盘与每次重建时构建（失败打印
     `界限分布视图失败` 并留空）；只读 LAP `state.term_distribution`
     （`界限分布`）与 `_list`（`界限分布列表`）。不改页面/盘种/视觉。
5. 测试与真实 LAP：
   - 核心测试：白羊埃及界 5 段精确锚点（木星 0–6、金星 6–12、水星
     12–20、火星 20–25、土星 25–30，`max_years = 30` 时恰 5 段无零长尾段）；
     非整界起点截断（10° 起首段 10→12 金星、次段 12→20 水星）；逆向分布
     （10° 逆向首段 10→6 金星 4°、次段 6→0 木星 6°）；`years_per_degree`
     缩放只改年龄不改黄经端点；埃及/托勒密 × 顺/逆随机起点的首尾相接、
     起止年龄与黄经连续性；全套非法参数报错；
   - `app_test`：显式从 0° 起 40 年窗口核对首段含 `木星` 与
     `0.000°–6.000°`、摘要、拼接与零速率报错；
   - 真实 LAP 读取：摘要 `埃及界 · 14 段界限分布`，`14` 条 `580` 字符
     （首条 `狮子 火星 148.079°–150.000° 0.000–1.921 岁`，末条 `天蝎 水星 221.000°–228.079° 72.921–80.000 岁`），无 `qizheng_app` 残留。
6. 三套构建（含严格告警 `-Wall -Wextra -Wpedantic`）零告警；CTest
   19/19、20/20、20/20（`qizheng.western` 2.19 秒、`qizheng.chart_jpl`
   4.38 秒、`qizheng.app` 8.86 秒）；文档相对链接 6756 个 0 缺失；
   `git diff --check` 通过。
7. 兼容性：只新增公开类型/函数、可选视图字段与只读 LAP；不含绕行
   （circumambulations）、其他派生时主算法或独立页面。

## 参考

- 托勒密、比鲁尼等古典文献与公开现代教科书对 distributions through
  the bounds 的通行定义（每 1° 对应 1 岁、埃及界与托勒密界）；本仓库
  按自有界表与算法实现。
- ADR-0163（`TermSystem` 与界表）。
