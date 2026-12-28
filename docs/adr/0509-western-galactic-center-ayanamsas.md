# ADR-0509：西洋恒星黄道银心动态 ayanamsa（四个银心口径）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `galactic_center_0_sagittarius_ayanamsa_deg`、
  `galactic_center_0_capricorn_ayanamsa_deg`、
  `galactic_center_gil_brand_ayanamsa_deg` 与
  `dhruva_galactic_center_ayanamsa_deg`；
  `src/ephemeris/western_stars.cpp` 复用内部 `star_position_from_record`
  与新增的 Sgr A* 内部记录（公开 ICRS 坐标，自行按 0 处理），并在
  `RecordedStarPosition` 增加极投影黄经；`tests/chart_jpl_test.cpp` 增加
  真实 DE440s 测试；不改 `AyanamsaSystem`、核心 `ayanamsa` 函数、`Chart`、
  公开 60 颗固定恒星目录、应用视图/LAP 或页面
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、公开数据表、依赖或页面
- 承接：[ADR-0448](0448-western-star-defined-ayanamsa.md) 的通用恒星定义、
  [ADR-0507](0507-western-named-true-ayanamsas.md) 与
  [ADR-0508](0508-western-true-revati-pushya-ayanamsas.md) 的命名动态
  入口与内部星位记录模式

## 背景

Swiss Ephemeris 公开文档给出四个以银心（Sgr A*）定义的动态 ayanamsa：
“Galactic Center at 0 Sagittarius”（第 17 号）、“Cochrane (Gal. Center =
0 Cap)”（第 40 号）、“Galactic Center (Gil Brand)”（第 30 号）与
“Dhruva/Gal.Center/Mula (Wilhelm)”（第 36 号）。定义分别是：银心位于
射手 0°（240°）；位于摩羯 0°（270°）；位于天蝎 0°（210°）与水瓶 0°
（300°）之间的黄金分割点（`210° + 90° × 0.3819660113`）；以及沿日期
天极时圈把银心投影到黄道、令该点为 Mula 中段（射手 6°40′ = 246.6667°）。
本轮按这些公开定义自行实现；银心使用公开 ICRS 坐标（Sgr A*：
17h45m40.0409s、−29°00′28.118″，即 RA 266.4168371°、Dec
−29.0078106°；射电/近红外天体测量）与 0 自行，不复制第三方星表。

## 决定

1. 新增四个函数（错误统一带 `galactic center ayanamsa` 上下文；要求
   `jd_tdb` 有限且星位成功）：
   - `galactic_center_0_sagittarius_ayanamsa_deg`：
     `normalize(λ_SgrA* − 240°)`；
   - `galactic_center_0_capricorn_ayanamsa_deg`：
     `normalize(λ_SgrA* − 270°)`；
   - `galactic_center_gil_brand_ayanamsa_deg`：
     `normalize(λ_SgrA* − (210° + 90° × 0.3819660113))`；
   - `dhruva_galactic_center_ayanamsa_deg`：
     `normalize(λ_极投影 − 246.6666666667°)`，其中极投影沿日期真赤道时圈
     （过天极）把银心投到黄道。
2. 视位置链与既有固定恒星一致：自行、太阳引力偏折、周年光行差、岁差与
   IAU 2000B 章动；因此银心 ayanamsa 随周年光行差在一年内有约 ±20″ 的
   起伏（与原 Swiss 文档中银心模式的视位置行为同源）。`RecordedStarPosition`
   增加 `polar_longitude_deg`：由同一恒星的赤道与黄道单位向量解出真黄赤
   交角余弦，再按 `λ = atan2(y, x·cosε)` 求极投影黄经。
3. 不修改 `AyanamsaSystem`、核心 `ayanamsa` 函数或 `Chart`；未接入应用
   或 LAP；需要整盘换算时可用通用恒星定义入口的等效数值，或在后续里程碑
   增加命名整盘入口。
4. 口径说明：Swiss `swe_get_ayanamsa_ut` 的同名模式输出相对平春分点
   （内部置 `SEFLG_NONUT`）并取自其 sefstars 的 Sgr A* 记录；本库结果含
   IAU 2000B 章动，二者差别为章动（约 ±17″）与银心记录/视位置链的微小
   差异。以 J2000 为例：本库为 26.84220° / 356.84220° / 22.46526° /
   20.03523°，Swiss 2.10.03 为 26.84605° / 356.84605° / 22.46911° /
   20.03924°，相差约 0.004°（≈14″）。

## 边界

未实现 galactic-pole/银道面口径（Galactic Equator IAU 1958 / 2010 银极 /
Ardra 等，需 IAU 1958 与 Liu/Zhu/Zhang 2010 银极数据）；公开 60 颗固定
恒星目录与既有视图/LAP 不变；银心体系不写入 `AyanamsaSystem`。

## 验证

- `tests/chart_jpl_test.cpp` 真实 DE440s：J2000 四个 ayanamsa 约为
  26.84220°/356.84220°/22.46526°/20.03523°（±0.05°）；0 Cap = 0 Sag − 30°、
  Gil Brand = 0 Sag − 4.37694°（1e-9）；J2000→J2100 0 Sag 变化约
  1.4020°（±0.02°）、Dhruva 极投影变化约 1.4641°（±0.02°，因恒星黄纬
  随岁差缓慢变化）；NaN TDB 返回错误；`qizheng.chart_jpl` 4.30 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过；LAP 冒烟通过。
