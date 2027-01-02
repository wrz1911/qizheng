# ADR-0570：Meridian、Topocentric 与 Koch 十曜至固定恒星主限

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/western_stars.hpp`/`src/ephemeris/western_stars.cpp`（`qizheng_ephemeris`）新增 `PrimaryDirectionMeridianStar`/`Set`、`PrimaryDirectionTopocentricStar`/`Set`、`PrimaryDirectionKochStar`/`Set` 与 `primary_directions_to_fixed_stars_meridian`/`_topocentric`/`_koch`（内部共享 `compute_to_fixed_star_variant`，通过 `fixed_star_position` 与 `primary_directions` 复用公开核心接口，不依赖 `western.cpp` 内部静态函数）；应用新增三组视图与构建函数、`WesternViewModel` 三个可选字段、6 个只读 LAP 状态；`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `WESTERN.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 API、`Chart`、页面或视觉。
- 范围：上述文件与文档；不新增 CMake 目标、不修改 `qizheng_core` 公开头。
- 关联：承接 ADR-0317（Placidus 十曜至固定恒星主限）、ADR-0539（Regiomontanus 十曜至固定恒星主限）与 ADR-0551（三体系星体间主限的位置圈几何），补齐 `docs/THIRD-PARTY-GAP.md` 第 8 节三体系主限方向点族的最后一块。

## 背景与公开口径调研

固定恒星在 `InMundo`（cum latitudine）下方向点黄纬不为 0（取恒星视黄经与视黄纬，`InZodiaco` 即 sine latitudine 下黄纬置 0），与虚点/中点/宫头等纯黄经方向点不同，而与 ADR-0551 三体系星体间主限（significator 与 promissor 均可带黄纬）完全同构。

公开检索与出处核对记录（遵守合规红线，**未读取或复制 Moira、Swiss Ephemeris、libephemeris 的代码或数据表**，亦未抓取 Moonview Stars 接口）：
- 公开概念口径：Skyscript 论坛主限黄纬讨论帖 <https://old.skyscript.co.uk/forums/viewtopic.php?t=4216> 明确指出主限中 `in mundo`（cum latitudine）指使用天体在黄道平面之外的实际观测位置（含黄纬），`in zodiaco`（sine latitudine）仅取黄道经度；对应本项目 `InMundo` 用恒星视黄纬、`InZodiaco` 黄纬置 0 且允许忽略非有限输入黄纬的既有惯例（ADR-0317/0539/0551 一致）。
- 位置圈几何公开定义：Bob Makransky《Primary Directions: A Primer of Calculation》（Dear Brutus Press / CCRS Publications, 1988, ISBN 0-9677315-0-X）第 IV、VI、VIII 章关于 Meridian、Topocentric 与 Koch 位置圈/斜升几何的公开数学说明（仅参考公开数学概念，由本仓库自行向量与球面几何推导，已在 ADR-0551 落地并由几何锚点验证：中天 `MD=0 ⇒ P=0 ⇒ W=RA` 退化为赤经差；地平线上东侧 `MD/SA=1 ⇒ tan P=tan φ ⇒ W=OA`；Koch `P=±φ ⇒ W=OA/OD`）。
- 单恒星退化跳过与星体侧报错语义：沿用 ADR-0317/0539 的既定规则（恒星目录中某恒星在本命纬度不可升落或位置圈极/交叉斜升无定义时跳过该恒星或星对，`fixed_star_position` 本身失败则整体报错），避免把“某一高赤纬恒星在该纬度不升落”误当成全表失败。

## 决定

1. **领域类型与 API**（`western_stars.hpp`/`western_stars.cpp`，属 `qizheng_ephemeris`，需链接 `Qizheng::Ephemeris`）：
   - `PrimaryDirection*Star`（`body`、`star`（`FixedStar`）及 8 个弧/年/TDB 字段）与各自 `Set`（`natal_jd_tdb`、`ramc_deg`、`arc_deg_per_year`、`year_days`、`frame`、`directions`）；
   - `primary_directions_to_fixed_stars_meridian`、`_topocentric`、`_koch`（签名 `(provider, chart, options = {}, star_options = {})`）：排序 `body`（`kBodyOrder`）→ `star`（`FixedStar` 目录序），最多 `10 × 60 = 600` 条；
   - 公式与 ADR-0551 完全一致：
     - Meridian：`direct = normalize(RA_star − RA_body)`、`converse = normalize(RA_body − RA_star)`（不查半日弧，`|δ|` 不为 90° 即可）；
     - Topocentric：点极 `tan P = sgn · tan φ · (MD/SA)`（`MD/SA` 与 ADR-0551 相同日/夜半弧及 `hour_angle <= -180` 修正，`sgn` 按 `sin(RA − RAMC) >= 0` 取 `±1`），`W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`；
     - Koch：点极 `P = φ`（`sin(RA − RAMC) >= 0`）或 `−φ`；
     - Topocentric/Koch 直接弧 `normalize(W_{P_body}(star) − W_{P_body}(body))`、逆向弧 `normalize(W_{P_star}(body) − W_{P_star}(star))`；两弧 `[0,360)`（1e-9° 内归零），不互补；`direct_years ≥ 0`、`converse_years ≤ 0`，TDB 日期按 `year_days` 映射。
   - 失败与跳过：参数/时间键/地点/`arc_deg_per_year`/`year_days` 非法或十曜自身坐标/极/自身斜升无定义时报错；`fixed_star_position` 返回错误或恒星经纬非有限/越界时报错；恒星位置圈极、自身斜升或星对交叉斜升无定义（如 `tan P · tan δ` 超出 `[-1,1]`）时跳过该恒星/星对。错误前缀分别为 `Meridian/Topocentric/Koch primary directions to fixed stars`（冒号后接细节）。不读取速度、`Chart::aspects` 或 GMST，不改 `Chart`。
2. **应用视图与只读 LAP（不改视觉）**：
   - `Western*FixedStarDirectionsViewModel` 与 `make_western_*_fixed_star_directions_view_model(provider, chart, options = {}, star_options = {})`（错误前缀 `Meridian/Topocentric/Koch fixed star direction view: `）；条目 `太阳→Sirius 直接 …° … 年 逆向 …° … 年`（`fixed_star_name` 沿用既有恒星英文名口径），摘要 `十曜 · 60 固定恒星 · N 条 <Meridian|Topocentric|Koch> 主限弧`（N 为实际条数，上限 600）；
   - `WesternViewModel` 新增 `meridian_fixed_star_directions` 等三个可选字段，`main.cpp` 初始与重建按 `*ephemeris` 与 `--primary-direction-time-key` 构建（失败打印 `<方法> 固定恒星主限视图失败` 并留空）；
   - 只读 LAP 新增 `state.meridian_fixed_star_directions`（`Meridian 固定恒星主限`）/`_list`、`state.topocentric_fixed_star_directions`/`_list`、`state.koch_fixed_star_directions`/`_list` 共 6 个状态。

## 验证

1. `qizheng.chart_jpl`（真实 DE440s，北京经纬度 39.9042°N/116.4074°E）：对三组 × `InMundo`/`InZodiaco` 共 6 组用独立 `atan2`/`asin`/`sin`/`tan` 三角公式重算每一颗星体与 60 颗恒星的极与斜升及跳过条件，逐条核对全部条目的 `body`/`star`/`direct`/`converse`（误差 < 1e-6°）/`years`/`jd_tdb` 与顺序；核对 `InMundo` 与 `InZodiaco` 结果不全同（证明恒星视黄纬参与计算）；零速率报错前缀匹配、`InMundo` 下星体黄纬 NaN 报错。实测 39.9042°N 下 Meridian 600 条，Topocentric/Koch 各 490 条（11 颗恒星因不可升落或位置圈退化被精确跳过，含首颗目录恒星 Achernar）。
2. `qizheng.app`：三组视图与 `set` 的条目文本、`entries_text`、`summary`（N 为实际条数）全量一致，三组互不相同，零速率报错。
3. 真实 LAP 0.3 冒烟（北京 `--latitude 39.9 --longitude 116.4`）：
   - `十曜 · 60 固定恒星 · 600 条 Meridian 主限弧`（600 条 33751 字符，首条 `太阳→Achernar 直接 147.983° 147.983 年 逆向 212.017° 212.017 年`，末条 `冥王星→Zubeneschamali 直接 284.732° 284.732 年 逆向 75.268° 75.268 年`）；
   - `十曜 · 60 固定恒星 · 490 条 Topocentric 主限弧`（490 条 27622 字符，首条 `太阳→Acubens 直接 235.416° 235.416 年 逆向 90.311° 90.311 年`，末条 `冥王星→Zubeneschamali 直接 278.739° 278.739 年 逆向 83.642° 83.642 年`）；
   - `十曜 · 60 固定恒星 · 490 条 Koch 主限弧`（490 条 27544 字符，首条 `太阳→Acubens 直接 230.622° 230.622 年 逆向 74.062° 74.062 年`，末条 `冥王星→Zubeneschamali 直接 271.493° 271.493 年 逆向 88.507° 88.507 年`）；
   - 三组列表互不相同；`lap stop` 后无 `qizheng_app` 残留进程。
4. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 1.97 秒、`qizheng.chart_jpl` 4.57 秒、`qizheng.app` 8.66 秒，warn 套 `qizheng.app` 8.60 秒）；文档相对链接 6889 个 0 缺失；`git diff --check` 通过。

## 边界

- 至此 Meridian/Topocentric/Koch 主限方向点族已全部覆盖（星体间、十二宫头、七赫尔墨斯点、四辅助点、十曜映点、宫头映点、本命中点、扩展中点、六月球虚点、六十固定恒星）。本轮仅合相方向主限，不含 Mundane/黄道相位角世俗主限或独立主限视觉盘种页面。

## 参考

- 公开概念讨论：[Skyscript – Fixed Stars and the Ecliptic（in mundo / in zodiaco）](https://old.skyscript.co.uk/forums/viewtopic.php?t=4216)。
- Bob Makransky, *Primary Directions: A Primer of Calculation*, 1988, ISBN 0-9677315-0-X（第 IV、VI、VIII 章位置圈公开几何，自行推导）。
- 本仓库 ADR-0317、ADR-0539、ADR-0551、ADR-0555。
