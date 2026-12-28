# ADR-0518：应用宫制启动选项扩展到全部 24 种与宫头相位 provider 视图

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/main.cpp` 的 `parse_house_system` 改为
  忽略大小写并忽略连字符/下划线/空格/括号后匹配全部 24 种宫制的规范名，
  新增 `house_system_id` 供 LAP `state.house_system`/`state.input_house_system`
  使用；`--house-system` 帮助文本列出全部名称；`app/src/western_view_model.hpp/.cpp`
  新增带 provider 的 `make_western_house_cusp_phased_aspect_view_model` 重载
  并抽取共享视图渲染辅助，主程序初始与每次重建改用该重载；
  `app/tests/app_test.cpp` 增加 provider 视图测试；不改页面、布局、绘制、
  截图或输入面板选择器（仍只提供 Placidus/整宫制）；不改领域算法
- 范围：`app/src/main.cpp`、`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不改核心/星历库、`Chart`、`ChartOptions`、LAP 状态名或页面
- 承接：[ADR-0516](0516-western-sunshine-cusp-phased-aspects.md)、
  [ADR-0517](0517-western-sunshine-makransky-house-system.md) 与
  [ADR-0450](0450-app-star-defined-ayanamsa-option-lap-state.md) 的
  “CLI 起选项 + 只读 LAP 状态、界面选择器不变”模式

## 背景

领域已提供 24 种宫制（含 Sunshine 的 Treindl 与 Makransky 两解），但应用
`--house-system` 只解析 `placidus`/`whole-sign`，LAP 的
`state.house_system`/`state.input_house_system` 也把非 Placidus 一律报成
`whole_sign`；同时应用宫头入相/出相视图只调用无 provider 的
`house_cusp_phased_aspects`，即使能构建 Sunshine 盘也会在该视图返回错误。
本轮在不改输入面板与页面的前提下，把 CLI 与 LAP 状态扩到全部宫制，并让
该视图按领域 provider 重载支持 Sunshine。

## 决定

1. `parse_house_system` 先把输入转小写并去掉 `-`、`_`、空格与 `(`/`)`，
   再匹配 24 种规范名：`placidus`、`wholesign`、`porphyry`、`equal`、
   `alcabitius`、`campanus`、`regiomontanus`、`koch`、`equalmc`、`morinus`、
   `topocentric`、`vehlow`、`meridian`、`pullensd`、`pullensr`、`sripati`、
   `krusinski`、`savarda`（亦接受 `savard`）、`carter`（亦接受
   `carterpoliequatorial`）、`apc`、`naturalgradient`、`horizontal`、
   `sunshinetreindl`、`sunshinemakransky`（亦接受 `sunshinealt`）；保留
   中文别名“普拉西德”“整宫制”。非法值仍在启动时以退出码 2 被拒绝。
2. 新增 `house_system_id(HouseSystem)` 返回规范 id：
   `placidus`/`whole_sign`/`porphyry`/`equal`/`alcabitius`/`campanus`/
   `regiomontanus`/`koch`/`equal_mc`/`morinus`/`topocentric`/`vehlow`/
   `meridian`/`pullen_sd`/`pullen_sr`/`sripati`/`krusinski`/`savard_a`/
   `carter`/`apc`/`natural_gradient`/`horizontal`/`sunshine_treindl`/
   `sunshine_makransky`。`state.house_system` 与 `state.input_house_system`
   均返回该 id；既有 Placidus/整宫制的 `placidus`/`whole_sign` 不变。
3. 输入面板选择器仍只有 Placidus/整宫制；CLI 设置其他宫制时面板打开后
   两个单选都不选中，但草稿保持当前宫制，提交不会擅自改回；选择面板按钮
   则照旧在两个选项间切换。未改面板布局、绘制或页面显示。
4. 应用宫头入相/出相视图新增 provider 重载并在主程序的两处（初始与每次
   重建）使用；Sunshine 两解由 provider 在 `jd_tdb ± 0.001` 天求太阳视
   赤纬，其他宫制不调用 provider。无 provider 视图函数保留且对 Sunshine
   仍返回错误；`WesternPhasedAspectViewModel` 格式与 LAP 状态不变。
5. 不改领域、星历数据、`Chart`、`ChartOptions`、LAP 状态名、页面、布局或
   视觉；`--house-system` 仍只影响西洋盘，七政四余宫制不变。

## 验证

- `app/tests/app_test.cpp`：非 Sunshine 盘带 provider 的宫头相位视图成功；
  Sunshine 盘的无 provider 视图报错、provider 视图成功且 `aspects` 条数与
  `summary` 与领域 `house_cusp_phased_aspects(provider, chart)` 一致。
- 真实 LAP（`--house-system` 启动）：
  - `sunshine-treindl`：`state.house_system` 为 `sunshine_treindl`，
    `state.house_cusp_phased_aspects` 为 `12 宫头 · 相位容许度 · 42 条入相
    出相相位`，列表非空，启动约 9.06 秒；
  - `sunshine-makransky`：`sunshine_makransky`，同为 42 条，启动约 8.76 秒；
  - `horizontal`：`horizontal`，`12 宫头 · 相位容许度 · 12 条入相出相相位`，
    启动约 8.91 秒；
  - `--house-system bogus` 以退出码 2 被拒绝。
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.20 秒、
  `qizheng.chart_jpl` 4.32 秒、`qizheng.app` 8.60 秒）；文档相对链接
  6530 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
- 兼容性：Placidus/整宫制的 `state.house_system`/`state.input_house_system`
  值不变；新增其他宫制的规范 id；无 provider 视图函数与既有 LAP 状态格式
  不变；未改核心库公开 API。
