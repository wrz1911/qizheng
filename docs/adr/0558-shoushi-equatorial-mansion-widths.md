# ADR-0558：授时历古赤道宿度表接入与查询 API

- 状态：已接受（2026-12-31）
- 实现状态（2026-12-31）：`tools/generate_goodstar_mansions.py` 增加输出 `kShoushiEquatorialDu` 数组并重新生成 `src/goodstar_mansions.inc`；`include/qizheng/mansion.hpp` 新增 `shoushi_equatorial_circle_du` 与 `mansion_equatorial_width_du`/`_deg`、`mansion_equatorial_start_du`/`_deg`；`src/mansion.cpp`（`qizheng_core`）实现；`ChartViewModel` 新增赤道宿度摘要与 28 行文本、只读 LAP `state.equatorial_mansions`/`_list`；`tests/mansion_test.cpp` 与 `app/tests/app_test.cpp` 新增测试；同步 `docs/MANSIONS.md`、`README.md`、`AGENTS.md`；不改 `MansionScheme` 枚举或视觉
- 范围：上述文件与文档；数据来自仓库已有的 CC BY 4.0 `third_party/goodstar/shoushi-mansions.json`（原文《元史》）
- 关联：补齐 `docs/MANSIONS.md` 记录的“赤道宿度 `equatorial` 尚未生成 C++ 表或接入 API”缺口；与 ADR-0159/ADR-0301 的现代 360° 宿度相互独立

## 背景

授时历二十八宿同时有黄道宿度（`ecliptic`）与赤道宿度（`equatorial`，古度）两套古度数据。《元史·授时历经》赤道宿度单位是古度，一周 365.2575 古度（JSON `circle` 字段），乘 `360 / 365.2575` 换算现代 360° 制。本仓库此前只把 `ecliptic` 生成进 C++ 表并用于 `MansionScheme::Shoushi`，未生成也未公开查询 `equatorial`。本轮把赤道宿度表单独接入公开查询接口，不改动黄道宿制 `MansionScheme`（赤道宿制不等于黄道宿制，不能混用）。

## 决定

1. 数据生成：`tools/generate_goodstar_mansions.py` 在生成 `kShoushiEclipticDu` 的同时按相同 `MANSION_IDS` 顺序从 JSON `mansions[].equatorial` 提取数值生成 `detail::kShoushiEquatorialDu[28]`；保留原 CC BY 4.0 署名与“数值未修改”说明头。重新运行生成器后，`src/goodstar_mansion_stars.inc` 零差异，`src/goodstar_mansions.inc` 仅新增赤道数组块，既有 `kShoushiEclipticDu` 等常量数值完全不变。
2. 公开 API（`mansion.hpp`，核心库 `qizheng_core`）：
   - `shoushi_equatorial_circle_du()`：返回古度满周常量 `365.2575`；
   - `mansion_equatorial_width_du(m)` / `_deg(m)`：某宿赤道宿度宽度（古度，角宿 12.1；或换算 360° 制宽度 `du × 360 / 365.2575`）；
   - `mansion_equatorial_start_du(m)` / `_deg(m)`：从角宿起点 0 起沿古赤道顺序累积的该宿起点位置（古度或换算 360° 制赤道角度偏移，角宿起点为 0，末宿起点 + 末宿宽度 = 满周）；
   - 所有查询只读表常量与累加计算，无效 `Mansion` 枚举返回带 `mansion equatorial` 上下文的错误；不修改 `Chart`、不进入 `locate_mansion` 或 `MansionOptions`，不改变排盘默认宿制。
3. 应用与只读 LAP：`ChartViewModel` 新增 `equatorial_mansions_summary`、`equatorial_mansions_lines`（28 条）与 `equatorial_mansions_text`，由 `make_chart_view_model` 填充（失败留空不影响排盘）；每条格式 `<宿名> 赤道 <古度四位小数> 古度 / <换算角度三位小数>°`；只读 LAP `state.equatorial_mansions`（`古赤道宿度`）与 `_list`（`古赤道宿度列表`）；不改页面、盘种或布局。
4. 测试与验证：
   - `mansion_test`：角宿宽度精确 12.1 古度与换算值锚点；28 宿古度宽度总和精确等于 365.2575、换算 360° 宽度总和精确等于 360.0；相邻宿起点连续累加一致性；箕宿（index 6）起点古度精确等于 68.8（12.1+9.2+16.3+5.6+6.5+19.1）；非法 `Mansion(99)` 报错；
   - `app_test`：核对摘要、28 条向量、角宿首行文本与 `equatorial_mansions_text`；
   - 真实 LAP：摘要 `古赤道宿度 · 28 宿 · 满周 365.2575 古度`，28 条 763 字符（首条 `角 赤道 12.1000 古度 / 11.926°`，末条 `轸 赤道 17.3000 古度 / 17.051°`），无残留窗口。
5. 三套构建（含严格告警 `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 串行执行 19/19、20/20、20/20（`qizheng.mansion` 0.00 秒、`qizheng.chart_jpl` 4.50 秒、`qizheng.app` 8.59 秒）；文档相对链接 6776 个 0 缺失；`git diff --check` 通过。
6. 边界：赤道宿度是相对赤道起算点的宿宽数据，不直接等同于黄道入宿度；完整的赤道宿制排盘开关（把星体投影到赤道后按赤道宿界定位）仍需先定义起算锚点与投影口径，不在本轮做。

## 参考

- 《元史》卷五十四《授時曆經上》（GoodStar `shoushi-mansions.json` 注明出处，CC BY 4.0）。
- 本仓库 `tools/generate_goodstar_mansions.py` 与 `docs/MANSIONS.md`。
