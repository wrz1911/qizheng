# ADR-0051：应用流年自身角度/宫位与流年星体间相位

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：流年视图新增目标时刻自身盘；
  `WesternViewModel` 增加流年自身上升/中天、十二宫宫头、十曜自身宫位与
  星体间相位；流年页三列宫头表、双宫位十曜、跨盘/自身合并相位表与
  流年信息行已接入；`qizheng.app`、真实 LAP 与截图验证通过。
- 范围：流年视图模型、流年页数据与布局、`state.transit` 行、文档；
  不改流年叠盘领域、目标输入字段、盘种菜单或其他盘种
- 承接：[ADR-0031](0031-western-transit-domain.md)、
  [ADR-0032](0032-app-western-transit-chart.md)
- 说明：本轮把“流年自身角度/宫位”和“流年星体间相位”接到既有流年页，
  不新增盘种、面板、字段或显示模式；中心线仍只画流年→本命跨盘相位。

## 背景

ADR-0031/0032 的流年领域只计算目标时刻的流年十曜、本命落宫与流年→本命
跨盘相位；流年页的宫位、上升/中天取本命盘，页面明确不展示目标时刻自身
的角度/宫头或流年星体之间的相位。项目后续待办把这两项列为流年进阶内容。
流年视图模型已有目标时刻的 TDB/UT1/TT、本命地点与宫制，可用现有
`western::build_chart` 在目标时刻重建完整的自身 `Chart`，无需修改领域
计算或增加输入面板。

## 决定

1. 视图模型 `make_western_transit_view_model` 在原有流年叠盘之外，以
   `ChartRequest{moment.jd_tdb, moment.jd_ut1, moment.jd_tt, natal_location,
   natal_options}` 调用 `make_western_view_model`，得到目标时刻自身盘：
   - `transit_own_ascendant`/`transit_own_midheaven`：自身上升/中天文本；
   - `transit_own_houses`：自身十二宫宫头文本（WesternRow 数组）；
   - `transit_own_body_houses`：按 `kBodyOrder` 的十曜自身宫位；
   - `transit_own_aspects`：流年星体间主要相位表，文本以“流”开头并带
     “→流”（如“流日→流月 合相 1.2°/1.2°”）；
   - `transit_rows` 追加“流年上升”“流年中天”两行（位于“流年”与留空
     说明之间）。
   自身视图失败（如极区 Placidus）时流年视图失败，该页显示不可用；
   目标时刻留空时自身盘等于本命盘。
2. 流年页：
   - 左栏“本命/流年十二宫宫头”为三列表格（宫、本命、流年），行高
     20.2、表头与行位沿用关系盘三列表格；左栏说明第 3-6 行改为内圈本命/
     外圈流年与左表并列宫头、中心线仍只画流年→本命、流年十曜列双宫位、
     相位表含跨盘与流年自身；
   - 右侧“流年十曜”宫位列改为“本命/流年宫”，内容如“10宫/10宫”，
     速度列仍为流年自身速度；
   - 右侧“流年相位”合并列出跨盘 `transit_aspects` 与流年自身
     `transit_own_aspects`；标题显示“流年相位（跨盘 N · 自身 M）”，表头
     为“跨盘 / 流年自身 相位 角距/容许度”；跨盘行沿用“流日→月”，
     自身行以“流日→流月”区分；超过 48 条时改用三列并压缩行高；
   - 圆盘中心仍只画流年→本命跨盘相位；流年星体间相位只在相位表列出，
     不增加圆盘连线；
   - 左栏“本命盘面”仍显示本命上升/中天/宫制；“流年”块显示本命/流年
     UT1、流年自身上升/中天。
3. `state.transit` 增加“流年上升/流年中天”两行；自身宫头、十曜自身宫位
   与自身相位只在页面展示，不新增 LAP 对象或状态；LAP 文档更新格式。
4. 测试：
   - `qizheng.app` 的流年空目标测试核对五行（本命/流年/流年上升/流年中天/
     说明）、自身盘等于本命盘（上升/中天/十二宫宫头/十曜宫位/22 条相位与
     本命视图一致）、自身相位文本以“流”/“→流”标记；显式目标测试核对
     四行、目标时刻自身视图的上升/中天/宫头/十曜自身宫位与自身相位条数，
     以及原有跨盘相位、太阳位移、水星逆行速度和非有限目标拒绝；
   - 真实 LAP 沿用 `--chart-kind transit` 流程并重新截图，核对双轮页、
     “跨盘 45 · 自身 15”、三列宫头表、双宫位十曜与 `state.transit`
     的上升/中天行。

## 后果

- 流年页现在同时给出本命参照系与流年自身框架：左边并列两套宫头，右边
  并列两套宫位，相位表区分跨盘与流年自身；流年星体之间的相位不在圆盘
  画线，保持中心清晰。
- 额外构建一次自身 `Chart`，会通过同一 provider 再取流年时刻的十曜位置；
  不改变流年叠盘领域语义或 `state.chart_kind`。
- 不新增日期范围搜索界面、流年自身相位过滤、流年自身十曜表或本命自身
  相位表；相关能力仍待后续 ADR。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[WESTERN.md](../WESTERN.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0031](0031-western-transit-domain.md)、
  [ADR-0032](0032-app-western-transit-chart.md)。
