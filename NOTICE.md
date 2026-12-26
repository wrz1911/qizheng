# 来源与许可说明

## 本仓库代码

- **qizheng**：Copyright (c) 2026 地天泰，MIT License，见 `LICENSE`。

## 当前状态

本仓库包含自写代码、项目文档，并通过外部 CMake 包依赖 tyme4cpp。当前已导入
GoodStar `qizheng-data` 的 ΔT 年表、授时历宿度、二十八宿距星、量天尺、
起法（`methods.json`）、庙旺表（`dignity.json`）、恩难表
（`life-helpers.json`）、大限年数表（`limits.json`）、化曜表
（`huayao.json`）与神煞表（`shensha.json`，99 表与七条规则），
均为 CC BY 4.0；JPL DE 星历文件不进入 Git，仍由本地 `data/` 提供。
另从公开 Yale Bright Star Catalogue（BSC5）选取 60 颗传统明星的
J2000 坐标、自行运动与视星等（见下）。
仓库内的可选 `app/` 首版还会在显式开启
`QIZHENG_BUILD_APP` 时链接 libliui（含 LAP 的 agency/agency_host/
canvas_agency 模块）、libpng、nlohmann_json 与 xkbcommon；领域库及默认
构建不链接它们。

## 已导入

- **GoodStar `qizheng-data` 的 ΔT 年表**：CC BY 4.0。
  来源：<https://github.com/goodstar-app/qizheng-data>，版本 1.0.0（2026-12-22），
  提交 `cca4d5b4c23e5298b96c6f4dbe46bf5dfd566bf3`；
  署名 GoodStar（<https://goodstar.app>）。
  原始文件为 [`third_party/goodstar/delta-t.json`](third_party/goodstar/delta-t.json)，
  派生 C++ 表为 [`src/ephemeris/goodstar_delta_t.inc`](src/ephemeris/goodstar_delta_t.inc)；
  修改仅为把 JSON 数值数组转换为 C++ 常量数组，数值未改动。
  许可文本见 [`licenses/CC-BY-4.0.txt`](licenses/CC-BY-4.0.txt)，完整来源记录见
  [`docs/GOODSTAR-DATA.md`](docs/GOODSTAR-DATA.md)。
  该表内部使用 NASA Espenak–Meeus 多项式（截至 1973 年）与美国海军天文台
  的实测/预报（1974 年起）。
- **GoodStar `qizheng-data` 的授时历宿度与二十八宿距星**：CC BY 4.0。
  来源与版本同上。原始文件为
  [`third_party/goodstar/shoushi-mansions.json`](third_party/goodstar/shoushi-mansions.json)
  与
  [`third_party/goodstar/mansion-stars.json`](third_party/goodstar/mansion-stars.json)；
  派生 C++ 表为 [`src/goodstar_mansions.inc`](src/goodstar_mansions.inc) 与
  [`src/goodstar_mansion_stars.inc`](src/goodstar_mansion_stars.inc)。
  修改仅为把 JSON 数值数组转换为 C++ 常量数组，数值未改动。
  宿度数据来源见源文件中的《元史》引文。
  距星数据必须同时署名原星表：Boliang He, *Chinese Ancient Astronomical
  Fundamental Reference Star Catalog*, National Astronomical Data Center,
  2024, DOI 10.12149/100877, CC BY 4.0。
  完整来源记录见 [`docs/GOODSTAR-DATA.md`](docs/GOODSTAR-DATA.md) 与
  [`docs/MANSIONS.md`](docs/MANSIONS.md)。
- **GoodStar `qizheng-data` 的量天尺**：CC BY 4.0。
  来源、版本与许可同上。原始文件为
  [`third_party/goodstar/life-degree-ruler.json`](third_party/goodstar/life-degree-ruler.json)；
  派生 C++ 表为 [`src/goodstar_life_ruler.inc`](src/goodstar_life_ruler.inc)。
  修改仅为把 JSON 的宿起点转换为 C++ 常量，数值未改动；原书出处与
  GoodStar 的取舍说明见该 JSON 的 `sources` 与 `decided` 字段。
  使用口径见 [`docs/LIFE.md`](docs/LIFE.md)。
- **GoodStar `qizheng-data` 的起法（methods.json）**：CC BY 4.0。
  来源、版本与许可同上。原始文件为
  [`third_party/goodstar/methods.json`](third_party/goodstar/methods.json)；
  派生 C++ 表为 [`src/goodstar_ziqi.inc`](src/goodstar_ziqi.inc)。
  该文件包含 `lifePalace`、`lifeDegree` 与 `ziqi` 三项；前两项按文本口径
  实现于 [`include/qizheng/life.hpp`](include/qizheng/life.hpp)，`ziqi`
  的周期与起算常数由 [`tools/generate_goodstar_ziqi.py`](tools/generate_goodstar_ziqi.py)
  生成，数值未改动。原书出处见该 JSON 的 `sources` 字段；紫气口径见
  [`docs/ZIQI.md`](docs/ZIQI.md)。
- **GoodStar `qizheng-data` 的庙旺表（dignity.json）**：CC BY 4.0。
  来源、版本与许可同上。原始文件为
  [`third_party/goodstar/dignity.json`](third_party/goodstar/dignity.json)；
  派生 C++ 表为 [`src/goodstar_dignity.inc`](src/goodstar_dignity.inc)，
  由 [`tools/generate_goodstar_dignity.py`](tools/generate_goodstar_dignity.py)
  生成。修改为把六状态的“星名 → 宫支”映射转换为十二宫支掩码，映射关系
  未改动。原书出处、卷次与链接见该 JSON 的 `states[].sources` 字段；
  使用口径见 [`docs/DIGNITY.md`](docs/DIGNITY.md)。
- **GoodStar `qizheng-data` 的恩难表（life-helpers.json）**：CC BY 4.0。
  来源、版本与许可同上。原始文件为
  [`third_party/goodstar/life-helpers.json`](third_party/goodstar/life-helpers.json)；
  派生 C++ 表为 [`src/goodstar_helpers.inc`](src/goodstar_helpers.inc)，
  由 [`tools/generate_goodstar_helpers.py`](tools/generate_goodstar_helpers.py)
  生成。修改为把七政的恩、难目标星名单转换成星曜位掩码，关系与目标星名
  未改动；四余随正曜在代码中显式继承。原书出处见该 JSON 的
  `relations[].sources`、`rows[].sources`；使用口径见
  [`docs/HELPERS.md`](docs/HELPERS.md)。
- **GoodStar `qizheng-data` 的大限年数表（limits.json）**：CC BY 4.0。
  来源、版本与许可同上。原始文件为
  [`third_party/goodstar/limits.json`](third_party/goodstar/limits.json)；
  派生 C++ 表为 [`src/goodstar_limits.inc`](src/goodstar_limits.inc)，
  由 [`tools/generate_goodstar_limits.py`](tools/generate_goodstar_limits.py)
  生成。修改为把命宫以后十一段的年数提取为 C++ 常量，数值与宫序未改动。
  起法、宫界量法、星案 31/39 与边界现象见
  [`docs/LIMITS.md`](docs/LIMITS.md)。
- **GoodStar `qizheng-data` 的化曜表（huayao.json）**：CC BY 4.0。
  来源、版本与许可同上。原始文件为
  [`third_party/goodstar/huayao.json`](third_party/goodstar/huayao.json)；
  派生表为 [`src/goodstar_huayao.inc`](src/goodstar_huayao.inc)，由
  [`tools/generate_goodstar_huayao.py`](tools/generate_goodstar_huayao.py)
  从 `huayao.json` 与 `shensha.json` 生成。修改为把 18 个年干化曜、
  24 张表、四凶标记、地支配曜、禄勋/驿马支转换为 C++ 常量、星曜掩码
  与地支索引；取值和关系未改动。使用口径见
  [`docs/HUAYAO.md`](docs/HUAYAO.md)。
- **GoodStar `qizheng-data` 的星格（styles.json）**：CC BY 4.0。
  来源、版本与许可同上。原始文件为
  [`third_party/goodstar/styles.json`](third_party/goodstar/styles.json)，
  保持 GoodStar 固定提交的原文件不变；包含 144 个命名星格、7 组
  参数化条目及各自古籍出处。当前领域只实现可由命盘直接判定的首批
  38 条规则，编码见 [`src/star_pattern.cpp`](src/star_pattern.cpp)，
  规则说明见 [`docs/STAR_PATTERNS.md`](docs/STAR_PATTERNS.md)。
- **GoodStar `qizheng-data` 的神煞表（shensha.json）**：CC BY 4.0。
  来源、版本与许可同上。原始文件为
  [`third_party/goodstar/shensha.json`](third_party/goodstar/shensha.json)；
  派生表为 [`src/goodstar_shensha.inc`](src/goodstar_shensha.inc)，由
  [`tools/generate_goodstar_shensha.py`](tools/generate_goodstar_shensha.py)
  生成。修改为把 99 张表的取值编码为地支/天干/卦名/空值，并提取
  十二长生起支、隔角、四煞宫度、十二干神起止宿度、卦气年干→卦宫映射与
  禄勋支；取值与关系未改动。已实现 99 张表与七条规则：六条由 `shensha`
  返回，卦气由独立 `guaqi` 按《张果星宗》卷 568 算例计算；化曜的禄勋、
  驿马也来自本文件。
- **Yale Bright Star Catalogue, 5th Revised Ed.（BSC5）固定星子集**：
  公开星表（Hoffleit & Warren）；HEASARC `heasarc_bsc5p` 镜像与字段
  说明见
  [Bright Star Catalog](https://heasarc.gsfc.nasa.gov/W3Browse/star-catalog/bsc5p.html)
  与 CDS V/50（
  <https://cdsarc.cds.unistra.fr/viz-bin/Cat/V/50>）；原表要求引用。
  本轮选取 60 颗传统明星，派生 C++ 表为
  [`src/fixed_stars.inc`](src/fixed_stars.inc)；修改为选取子集、保留
  HR 编号与 J2000 赤经/赤纬、自行运动（RA 分量为 μα*）与视星等，
  并把 BSC5 `alt_name` 的 Flamsteed 前缀去掉作为 Bayer 缩写，数值
  未改动。未复制任何第三方软件的 134 星表、代码或资源。

## 待导入或待实现

- **GoodStar `qizheng-data` 的其余数表**：《郑氏星案》四十盘；
  星格其余条目与 7 组参数化条目待后续实现；导入时继续保留署名、
  许可链接与修改记录。
- **何柏良《中国古代天文基本参考星表》**：CC BY 4.0，
  DOI 10.12149/100877；目前仅导入 GoodStar 整理的 28+2 距星条目，更广泛
  星表内容尚未导入；传播距星数据时须同时署名原星表。

## 外部依赖与标准

- **JPL DE440/DE441**：NASA/JPL 公开星历数据；数据文件不提交进 Git，
  目前本地开发以 `data/de440s.bsp`（SHA-256 见
  [docs/EPHEMERIS-DATA.md](docs/EPHEMERIS-DATA.md)）验证 SPK 读取器。
- **ERFA / SOFA 派生公式**：BSD-3-Clause；视位置归算采用 IAU/ERFA 的
  标准岁差、光行差、偏折公式，许可文本见
  [`licenses/erfa-BSD-3-Clause.txt`](licenses/erfa-BSD-3-Clause.txt)。
- **tyme4cpp**：MIT；作为独立 CMake 依赖使用，提供 IAU 2000B 章动、
  历法与六十甲子纳音；公共头不暴露其类型；许可文本见
  [`licenses/tyme4cpp-MIT.txt`](licenses/tyme4cpp-MIT.txt)。
- **libliui**：MIT；应用首版的外部 UI 依赖，仅 `QIZHENG_BUILD_APP=ON`
  时由 `app/` 链接，不复制其源码。来源：
  <https://github.com/wrz1911/libliui>；许可文本见
  [`licenses/libliui-MIT.txt`](licenses/libliui-MIT.txt)。libliui 的
  LAP 模块（agency/agency_host/canvas_agency）同属 libliui；其第三方
  组件许可以 libliui 仓库的 `NOTICE.md` 与 `licenses/` 为准。
- **libpng**：PNG Reference Library License v2；仅用于应用首版的
  窗口快照 PNG 编码，通过系统 CMake 包链接；许可文本见
  [`licenses/libpng.txt`](licenses/libpng.txt)。
- **nlohmann_json**：MIT；仅用于应用 LAP 的 JSON 解析/输出，通过系统
  CMake 包头文件依赖使用，当前构建版本 3.12.0；许可文本见
  [`licenses/nlohmann_json-MIT.txt`](licenses/nlohmann_json-MIT.txt)。
- **xkbcommon**：MIT/ISC 系列许可；仅用于应用 LAP 的键盘注入键名解析，
  通过系统 pkg-config 包链接，当前构建版本 1.13.3；许可文本见
  [`licenses/xkbcommon.txt`](licenses/xkbcommon.txt)。

## 明确不使用

- Swiss Ephemeris（AGPL/Professional）、`.se1` 数据；
- Moira 的 Java 源码、`moira_s.prop` 整表或其 GPL-2.0 基线数据；
- 未经许可或仅限非商业用途的规则实现/数据。

## 作者/致谢

- Moira 原作：林国清（At Home Projects）及后续维护者；
- GoodStar（<https://goodstar.app>）数表与何柏良星表提供七政四余传统规则、
  ΔT 与距星资料；
- 星历与标准归算依赖 NASA/JPL、NASA Espenak–Meeus、美国海军天文台、
  IERS、IAU/ERFA 的公开成果。
