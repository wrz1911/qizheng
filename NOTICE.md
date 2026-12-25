# 来源与许可说明

## 本仓库代码

- **qizheng**：Copyright (c) 2026 地天泰，MIT License，见 `LICENSE`。

## 当前状态

本仓库当前只包含项目骨架与文档，**尚未纳入第三方代码、星历数据或传统数表**。
以下为已选定的来源与许可；实际导入时更新本文件并保留对应许可文本。

## 计划引入

- **GoodStar `qizheng-data`**：七政四余数表，CC BY 4.0。
  来源：<https://github.com/goodstar-app/qizheng-data>。
  导入时必须署名 GoodStar（<https://goodstar.app>）、保留许可链接并注明修改。
- **何柏良《中国古代天文基本参考星表》**：CC BY 4.0，
  DOI 10.12149/100877。二十八宿距星数据使用时同时署名原星表。
- **JPL DE440/DE441**：NASA/JPL 公开星历数据；数据文件不提交进 Git，
  目前本地开发以 `data/de440s.bsp`（SHA-256 见
  [docs/EPHEMERIS-DATA.md](docs/EPHEMERIS-DATA.md)）验证 SPK 读取器。
- **ERFA**：BSD-3-Clause；若引入，保留其版权与许可声明。
- **tyme4cpp**：MIT；作为独立依赖使用，保留上游署名与许可。

## 明确不使用

- Swiss Ephemeris（AGPL/Professional）、`.se1` 数据；
- Moira 的 Java 源码、`moira_s.prop` 整表或其 GPL-2.0 基线数据；
- 未经许可或仅限非商业用途的规则实现/数据。

## 作者/致谢

- Moira 原作：林国清（At Home Projects）及后续维护者；
- GoodStar 数表与何柏良星表提供七政四余传统规则与距星资料；
- 星历与标准归算依赖 NASA/JPL、IERS、IAU/ERFA 的公开成果。
