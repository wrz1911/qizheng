# 来源与许可说明

## 本仓库代码

- **qizheng**：Copyright (c) 2026 地天泰，MIT License，见 `LICENSE`。

## 当前状态

本仓库目前包含自写代码、项目文档，并通过外部 CMake 包依赖 tyme4cpp；
**尚未纳入星历数据文件或传统数表**。星历数据仍由本地 `data/` 提供。

## 计划引入

- **GoodStar `qizheng-data`**：七政四余数表，CC BY 4.0。
  来源：<https://github.com/goodstar-app/qizheng-data>。
  导入时必须署名 GoodStar（<https://goodstar.app>）、保留许可链接并注明修改。
- **何柏良《中国古代天文基本参考星表》**：CC BY 4.0，
  DOI 10.12149/100877。二十八宿距星数据使用时同时署名原星表。
- **JPL DE440/DE441**：NASA/JPL 公开星历数据；数据文件不提交进 Git，
  目前本地开发以 `data/de440s.bsp`（SHA-256 见
  [docs/EPHEMERIS-DATA.md](docs/EPHEMERIS-DATA.md)）验证 SPK 读取器。
- **ERFA / SOFA 派生公式**：BSD-3-Clause；视位置归算采用 IAU/ERFA 的
  标准岁差、光行差、偏折公式，许可文本见
  [`licenses/erfa-BSD-3-Clause.txt`](licenses/erfa-BSD-3-Clause.txt)。
- **tyme4cpp**：MIT；作为独立 CMake 依赖使用，提供 IAU 2000B 章动与后续
  历法能力；许可文本见 [`licenses/tyme4cpp-MIT.txt`](licenses/tyme4cpp-MIT.txt)。

## 明确不使用

- Swiss Ephemeris（AGPL/Professional）、`.se1` 数据；
- Moira 的 Java 源码、`moira_s.prop` 整表或其 GPL-2.0 基线数据；
- 未经许可或仅限非商业用途的规则实现/数据。

## 作者/致谢

- Moira 原作：林国清（At Home Projects）及后续维护者；
- GoodStar 数表与何柏良星表提供七政四余传统规则与距星资料；
- 星历与标准归算依赖 NASA/JPL、IERS、IAU/ERFA 的公开成果。
