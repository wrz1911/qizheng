# ADR-0511：西洋恒星黄道补齐 Swiss 剩余三体系（Djwhal Khul、J.N. Bhasin、True Sheoran）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 追加 `DjwhalKhul`、`JNBhasin`；`src/ayanamsa.cpp`
  以 J1900.0（JD 2415020.0 TT）的公开锚点 360° − 333.0369024°（=
  26.9630976°，Djwhal Khul）与 360° − 338.634444°（= 21.365556°，
  J.N. Bhasin）按既有 IAU 2006/P03 总进动传播，名称返回 `Djwhal Khul`、
  `J.N. Bhasin`；`include/qizheng/western_stars.hpp` 新增
  `true_sheoran_ayanamsa_deg(provider, jd_tdb)`（δ Cnc 视黄经 −
  103.49264221625°，Sunil Sheoran 2017）；`app/src/main.cpp` 的
  `--ayanamsa-system` 接受 `djwhal-khul` 与 `jn-bhasin`（及别名）；
  `tests/chart_jpl_test.cpp`、`app/tests/app_test.cpp` 增加测试；不改既有
  体系、视图/LAP 格式、页面、盘种或布局
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`app/src/main.cpp`、
  `tests/chart_jpl_test.cpp`、`app/tests/app_test.cpp`、`docs/WESTERN.md`、
  `docs/APP.md`、`docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、公开数据表、依赖或页面
- 承接：[ADR-0506](0506-western-ayanamsa-remaining-anchors.md) 的静态接入、
  [ADR-0508](0508-western-true-revati-pushya-ayanamsas.md) 的内部星位记录
  模式（δ Cnc HR 3461 已存在）与 [ADR-0509](0509-western-galactic-center-ayanamsas.md)、
  [ADR-0510](0510-western-galactic-equator-ayanamsas.md) 的动态命名入口

## 背景

Swiss Ephemeris 公开 ayanamsa 表预定义 0–46 号共 47 个体系。本库在此前
里程碑已覆盖其中 44 个；剩余三个为：`Djwhal Khul`（J1900 锚点，Graham
Dawson 的 Djwhal Khool 口径，宝瓶座岁差进入 2117-07-01）、`J.N. Bhasin`
（J1900 锚点）与 `True Sheoran`（Sunil Sheoran, "The Science of Time and
Timeline of World History", 2017；δ Cnc 在 103.49264221625° 的动态星位
口径）。本轮补齐三者，使 47 个预定义体系在本库都有对应领域入口。

## 决定

1. `AyanamsaSystem` 追加 `DjwhalKhul` 与 `JNBhasin`：
   - `DjwhalKhul`：J1900.0（JD 2415020.0 TT）的 360° − 333.0369024° =
     26.9630976°，按 P03 传播；名称 `Djwhal Khul`。
   - `JNBhasin`：J1900.0（JD 2415020.0 TT）的 360° − 338.634444° =
     21.365556°，按 P03 传播；名称 `J.N. Bhasin`。
2. 新增 `true_sheoran_ayanamsa_deg(provider, jd_tdb)`：
   `normalize(δ Cnc 视黄经 − 103.49264221625°)`；δ Cnc 复用
   `true_pushya_ayanamsa_deg` 的内部 BSC5 记录（HR 3461），视位置链含自行、
   太阳引力偏折、周年光行差、岁差与 IAU 2000B 章动；故与 True Pushya 的
   差恒为 `106 − 103.49264221625 = 2.50735778375°`。错误带
   `true sheoran ayanamsa` 上下文；不修改 `Chart`、`AyanamsaSystem`，未
   接入应用或 LAP（`--star-defined-ayanamsa` 只按公开 60 颗目录解析）。
3. 应用 `--ayanamsa-system` 接受 `djwhal-khul`（及 `djwhal_khul`、
   `djwhalkhul`、`Djwhal Khul`、`DjwhalKhul`、`Djwhal Khool`、
   `DjwhalKhool`）与 `jn-bhasin`（及 `jn_bhasin`、`j.n.-bhasin`、`bhasin`、
   `J.N. Bhasin`、`JNBhasin`），默认仍 Fagan/Bradley；恒星黄道视图与只读
   LAP 的格式、页面、盘种或布局不变。
4. 不采用 Swiss 的 Newcomb 多项式；静态体系统一 P03。Swiss 同名模式相对
   平春分点（`SEFLG_NONUT`），本库动态星位入口含章动，二者差为当前章动。
   以 J2000 为例：静态 Djwhal Khul / J.N. Bhasin 本库约
   28.3597° / 22.7621°，Swiss 2.10.03 为 28.359679° / 22.762137°；
   True Sheoran 本库约 25.2306°，Swiss 为 25.23445°（差约 0.0038°≈14″）。
5. 覆盖说明：至此 Swiss 公开表 0–46 号的 47 个预定义体系在本库均有领域
   入口——35 个静态 `AyanamsaSystem` 体系与 12 个动态命名函数（True
   Citra/Mula/Revati/Pushya/Sheoran；银心 0 Sag/0 Cap/Gil Brand/Dhruva；
   银道面 IAU 1958/2010 银极/Ardra）。公开 60 颗固定恒星目录不变。

## 边界

静态体系的岁差统一为 P03（部分 Swiss 体系原用 Newcomb 多项式，本库不
复制）；动态体系与 Swiss 同名模式的章动口径差见上；公开恒星目录扩充
（ζ Psc/δ Cnc 等）仍留待另行里程碑。

## 验证

- `tests/chart_jpl_test.cpp`：两个静态体系核对 J1900 锚点（1e-9）、名称、
  J2000 范围与对 Lahiri 差恒定；True Sheoran 核对 J2000 约 25.2306°
  （±0.03°）、与 True Pushya 之差 2.50735778375°（1e-9）、J2000→J2100
  约 1.3972°（±0.02°）与 NaN TDB 错误；`qizheng.chart_jpl` 4.35 秒通过。
- `app/tests/app_test.cpp`：两个静态体系 `+Mean` 视图；真实 LAP 启动
  8.45/8.71 秒，摘要 `恒星黄道 · Djwhal Khul · 平 · 黄经偏移 28.721° ·
  12 锚点` 与 `恒星黄道 · J.N. Bhasin · 平 · 黄经偏移 23.124° · 12 锚点`，
  首条太阳本命 238.922°、恒星分别为 210.201°/215.798°。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过；LAP 冒烟通过。
