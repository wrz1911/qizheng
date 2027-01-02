#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "qizheng/davison.hpp"
#include "qizheng/ephemeris.hpp"
#include "qizheng/map_projection.hpp"
#include "qizheng/western.hpp"
#include "qizheng/western_stars.hpp"

namespace qizheng::app {

/// 十曜表格中的一行；字段已按界面需要格式化。
struct WesternBodyRow {
    Body body = Body::Sun;
    std::string name;
    std::string short_name;
    /// 星座与星座内度数，如“天蝎 28°55′”。
    std::string sign_degree;
    /// 宫位，如“4宫”。
    std::string house;
    /// 视黄经速度与顺逆，如“逆 0.60°/日”。
    std::string speed;
    bool retrograde = false;
    /// 用于圆盘定位的视黄经，单位度。
    double wheel_longitude_deg = 0.0;
};

/// 西洋页中的一组标签与值。
struct WesternRow {
    std::string label;
    std::string value;
};

/// 主要相位表中的一行；文本已包含双方、相位与角距/容许度。
struct WesternAspectRow {
    std::string text;
};

/// 关系盘互落宫位表的一行：曜、第一盘星落第二盘宫位、第二盘星落第一盘宫位。
struct WesternRelationshipBodyRow {
    Body body = Body::Sun;
    std::string name;
    std::string base_text;
    std::string partner_text;
};

/// 关系盘跨盘相位连线使用的星体对与相位类型。
struct WesternRelationshipLine {
    Body base_body = Body::Sun;
    Body partner_body = Body::Sun;
    western::AspectKind kind = western::AspectKind::Conjunction;
};

/// 关系盘跨盘相位类别筛选；合冲刑与六合拱只是按相位类型分组，不作
/// 吉凶或“硬/软”评价。
enum class RelationshipAspectGroup : std::uint8_t {
    All,
    /// 合相、冲相、刑相。
    Hard,
    /// 六合、拱相。
    Soft,
};

/// 关系盘跨盘相位筛选；体为空表示不限星体，否则保留任一侧为该星体的
/// 相位。
struct RelationshipFilter {
    RelationshipAspectGroup aspect_group =
        RelationshipAspectGroup::All;
    std::optional<Body> body;
};

/// 推运→本命相位连线使用的星体对与相位类型。
struct WesternProgressedLine {
    Body progressed_body = Body::Sun;
    Body natal_body = Body::Sun;
    western::AspectKind kind = western::AspectKind::Conjunction;
};

/// 太阳弧角方向→本命相位连线使用的星体对与相位类型。
struct WesternSolarArcLine {
    Body directed_body = Body::Sun;
    Body natal_body = Body::Sun;
    western::AspectKind kind = western::AspectKind::Conjunction;
};

/// 主限方向族的汇总行；`value` 形如“40 条 · 直接弧 12.345°–179.999°”。
struct WesternPrimaryDirectionRow {
    std::string label;
    std::string value;
};

/// 本命盘主限方向族的语义汇总。
///
/// `rows` 按固定顺序给出角度、星对、黄道平行、宫头、联合、世界、
/// 世界反平行、赫尔墨斯点、辅助点、映点、宫头映点、月虚点（真交点）、
/// 恒星、中点、扩展中点、恒星至角度、恒星之间、恒星至宫头、恒星至七点、
/// 恒星至辅助点、恒星至中点、恒星至映点、恒星至宫头映点与恒星至虚点
/// 二十四条方向族的条数与直接弧范围；`angle_directions`
/// 另存四角方向 40 条弧文本（`日→中天 直接 … 逆向 …`），`angle_years`
/// 另存同一 40 条按所选时间键换算的年数与符号 TDB 日期
/// （`日→中天 直接 X.XXX 年（JD N.NNN） 逆向 Y.YYY 年（JD M.MMM）`；
/// 逆向年数取非负绝对值）；`arc_deg_per_year`/`year_days`/`frame` 回显
/// 本次汇总实际采用的主限选项（默认 1°/年、365.2422 天/年、`InMundo`）。
struct WesternPrimaryDirectionsViewModel {
    std::vector<WesternPrimaryDirectionRow> rows;
    std::string angle_directions;
    std::string angle_years;
    double arc_deg_per_year = 1.0;
    double year_days = 365.2422;
    western::PrimaryDirectionFrame frame =
        western::PrimaryDirectionFrame::InMundo;
};

/// 应用 Regiomontanus 极球法星体间主限语义视图。
///
/// `summary` 为 `十曜 · 90 条 Regiomontanus 极球法主限弧`；`entries`
/// 按领域 `primary_directions_between_bodies_regiomontanus` 顺序
/// （significator 枚举序、promissor 枚举序，跳过同一星体）保存每条
/// `太阳→月亮 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体中文名、正逆弧与按时间键换算的年数三位小数；逆向年数取
/// 非负）；`entries_text` 以 ` · ` 连接。不调用星历、不修改 `Chart`；
/// 不含宫头、其他方向点或其他体系、页面或 LAP 写入。
struct WesternRegiomontanusDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Regiomontanus 极球法十曜至十二宫头主限语义视图。
///
/// `summary` 为 `十曜 · 12 宫头 · 120 条 Regiomontanus 极球法主限方向`；
/// `entries` 按领域
/// `primary_directions_to_house_cusps_regiomontanus` 顺序（星体枚举序、
/// 宫头 1..12）保存每条
/// `太阳→第1宫 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体中文名、宫头序号、正逆弧与按时间键换算的年数三位小数；逆向
/// 年数取非负）；`entries_text` 以 ` · ` 连接。不调用星历、不修改
/// `Chart`；不含星体间、其他方向点或其他体系、页面或 LAP 写入。
struct WesternRegiomontanusCuspDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Regiomontanus 极球法十曜至六月球虚点主限语义视图。
///
/// `summary` 为 `十曜 · 6 月球虚点 · 60 条 Regiomontanus 极球法主限弧`；
/// `entries` 按领域
/// `primary_directions_to_lunar_points_regiomontanus` 顺序（星体枚举序、
/// 虚点枚举序：北交点、南交点、莉莉丝、真莉莉丝、近地点、真近地点，
/// 交点采用 `NodeModel::TrueNode`）保存每条
/// `太阳→北交点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体与虚点中文名、正逆弧与按时间键换算的年数三位小数；逆向年数取
/// 非负）；`entries_text` 以 ` · ` 连接。需星历 provider 求虚点位置，
/// 不修改 `Chart`；不含其他方向点或其他体系、页面或 LAP 写入。
struct WesternRegiomontanusLunarPointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Regiomontanus 极球法十曜至十曜映点与对映点主限语义视图。
///
/// `summary` 为 `十曜 · 20 映点 · 200 条 Regiomontanus 极球法主限弧`；
/// `entries` 按领域 `primary_directions_to_antiscia_regiomontanus` 顺序
/// （星体枚举序、映点来源星枚举序、映点/对映点）保存每条
/// `太阳→太阳 映点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体与来源星中文名、映点/对映点名称、正逆弧与按时间键换算的年数
/// 三位小数；逆向年数取非负）；`entries_text` 以 ` · ` 连接。不调用
/// 星历、不修改 `Chart`；不含其他方向点或其他体系、页面或 LAP 写入。
struct WesternRegiomontanusAntiscionDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Regiomontanus 极球法十曜至十二宫头映点与对映点主限语义视图。
///
/// `summary` 为 `十曜 · 24 宫头映点 · 240 条 Regiomontanus 极球法主限弧`；
/// `entries` 按领域
/// `primary_directions_to_house_cusp_antiscia_regiomontanus` 顺序（星体
/// 枚举序、宫头 1..12、映点/对映点）保存每条
/// `太阳→第1宫 映点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体中文名、宫头序号、映点/对映点名称、正逆弧与按时间键换算的年数
/// 三位小数；逆向年数取非负）；`entries_text` 以 ` · ` 连接。不调用
/// 星历、不修改 `Chart`；不含其他方向点或其他体系、页面或 LAP 写入。
struct WesternRegiomontanusHouseCuspAntiscionDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Regiomontanus 极球法十曜至七赫尔墨斯点主限语义视图。
///
/// `summary` 为 `十曜 · 7 赫尔墨斯点 · 70 条 Regiomontanus 极球法主限弧`；
/// `entries` 按领域 `primary_directions_to_hermetic_lots_regiomontanus`
/// 顺序（星体枚举序、`LotKind` 顺序：福点、精神点、爱欲点、必然点、
/// 勇气点、胜利点、复仇点）保存每条
/// `太阳→福点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体与七点中文名、正逆弧与按时间键换算的年数三位小数；逆向年数取
/// 非负）；`entries_text` 以 ` · ` 连接。不调用星历、不修改 `Chart`；
/// 不含其他方向点或其他体系、页面或 LAP 写入。
struct WesternRegiomontanusLotDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Regiomontanus 极球法十曜至四辅助点主限语义视图。
///
/// `summary` 为 `十曜 · 4 辅助点 · 40 条 Regiomontanus 极球法主限弧`；
/// `entries` 按领域
/// `primary_directions_to_auxiliary_points_regiomontanus` 顺序（星体
/// 枚举序、`AuxiliaryPointKind` 顺序：宿命点、反宿命点、东升点、西降点）
/// 保存每条 `太阳→宿命点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体与辅助点中文名、正逆弧与按时间键换算的年数三位小数；逆向年数取
/// 非负）；`entries_text` 以 ` · ` 连接。不调用星历、不修改 `Chart`；
/// 不含其他方向点或其他体系、页面或 LAP 写入。
struct WesternRegiomontanusAuxiliaryPointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Regiomontanus 极球法十曜至本命中点主限语义视图。
///
/// `summary` 为 `十曜 · 66 对中点 · 1320 条 Regiomontanus 极球法主限弧`；
/// `entries` 按领域 `primary_directions_to_midpoints_regiomontanus` 顺序
/// （星体枚举序、`chart_midpoints` 的中点对顺序、每对先 direct 后
/// opposite）保存每条
/// `太阳→太阳/月亮 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （对点条目在 ` 直接` 前加 ` 对点`；星体与中点锚点中文名、正逆弧与按
/// 时间键换算的年数三位小数；逆向年数取非负）；`entries_text` 以 ` · `
/// 连接。不调用星历、不修改 `Chart`；不含其他方向点或其他体系、页面或
/// LAP 写入。
struct WesternRegiomontanusMidpointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Regiomontanus 极球法十曜至扩展中点主限语义视图。
///
/// `summary` 为
/// `十曜 · 171 对扩展中点 · 3420 条 Regiomontanus 极球法主限弧`；
/// `entries` 按领域
/// `primary_directions_to_extended_midpoints_regiomontanus` 顺序（星体
/// 枚举序、`chart_midpoints_extended` 的 171 对中点顺序、每对先 direct 后
/// opposite）保存每条
/// `太阳→太阳/月亮 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （对点条目在 ` 直接` 前加 ` 对点`；星体与扩展中点锚点名、正逆弧与按
/// 时间键换算的年数三位小数；逆向年数取非负）；`entries_text` 以 ` · `
/// 连接。不调用星历、不修改 `Chart`；不含其他方向点或其他体系、页面或
/// LAP 写入。
struct WesternRegiomontanusExtendedMidpointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Regiomontanus 极球法十曜至固定恒星主限语义视图。
///
/// `summary` 为 `十曜 · 60 固定恒星 · N 条 Regiomontanus 极球法主限弧`
/// （N 为实际条数，位置圈极或斜升坐标无定义的恒星/星对跳过）；
/// `entries` 按领域 `primary_directions_to_fixed_stars_regiomontanus`
/// 顺序（星体枚举序、`FixedStar` 目录顺序）保存每条
/// `太阳→Achernar 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体与恒星英文名、正逆弧与按时间键换算的年数三位小数；逆向年数取
/// 非负）；`entries_text` 以 ` · ` 连接。需星历 provider 求恒星位置，
/// 不修改 `Chart`；不含其他方向点或其他体系、页面或 LAP 写入。
struct WesternRegiomontanusFixedStarDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

struct WesternMeridianFixedStarDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

struct WesternTopocentricFixedStarDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

struct WesternKochFixedStarDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Regiomontanus 极球法固定恒星至七赫尔墨斯点主限语义视图。
///
/// `summary` 为 `60 固定恒星 · 7 赫尔墨斯点 · N 条 Regiomontanus 极球法
/// 主限弧`（N 为实际条数，位置圈极或斜升坐标无定义的恒星/星对跳过）；
/// `entries` 按领域
/// `primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus`
/// 顺序（`FixedStar` 目录顺序、`LotKind` 顺序）保存每条
/// `Sirius→福点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （恒星英文名、点位中文名、正逆弧与按时间键换算的年数三位小数；逆向
/// 年数取非负）；`entries_text` 以 ` · ` 连接。需星历 provider 求恒星
/// 位置，不修改 `Chart`；不含其他方向点或其他体系、页面或 LAP 写入。
struct WesternRegiomontanusFixedStarLotDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Regiomontanus 极球法固定恒星至四辅助点主限语义视图。
///
/// `summary` 为 `60 固定恒星 · 4 辅助点 · N 条 Regiomontanus 极球法主限
/// 弧`（N 为实际条数，位置圈极或斜升坐标无定义的恒星/星对跳过）；
/// `entries` 按领域
/// `primary_directions_from_fixed_stars_to_auxiliary_points_regiomontanus`
/// 顺序（`FixedStar` 目录顺序、`AuxiliaryPointKind` 顺序）保存每条
/// `Sirius→宿命点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （恒星英文名、点位中文名、正逆弧与按时间键换算的年数三位小数；逆向
/// 年数取非负）；`entries_text` 以 ` · ` 连接。需星历 provider 求恒星
/// 位置，不修改 `Chart`；不含其他方向点或其他体系、页面或 LAP 写入。
struct WesternRegiomontanusFixedStarAuxiliaryPointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Meridian（子午法）星体间主限语义视图。
///
/// `summary` 为 `十曜 · N 条 Meridian 主限弧`；`entries` 按领域
/// `primary_directions_between_bodies_meridian` 顺序保存每条
/// `太阳→月亮 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`（星体中文名、
/// 正逆弧与年数三位小数，逆向年数取非负）；`entries_text` 以 ` · ` 连接。
/// 不调用星历、不修改 `Chart`；不含其他方向点、其他体系、页面或 LAP 写入。
struct WesternMeridianDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Topocentric（可变斜升圈法）星体间主限语义视图；格式同
/// `WesternMeridianDirectionsViewModel`，摘要为 `十曜 · N 条 Topocentric 主限弧`。
struct WesternTopocentricDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Koch（斜升/斜降圈法）星体间主限语义视图；格式同
/// `WesternMeridianDirectionsViewModel`，摘要为 `十曜 · N 条 Koch 主限弧`。
struct WesternKochDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用真太阳弧（True Solar Arc in RA）时间键主限语义视图。
///
/// 底层角度弧取 Placidus 比例半日弧（`primary_directions_between_bodies`），
/// 年数由 `true_solar_arc_pair_mapping` 按星历太阳赤经运动逐对求取
/// （1 星历天 = 1 岁，正逆年数符号由映射保证）。`entries` 为 90 条
/// `太阳→月亮 直接 …° … 年 逆向 …° … 年`（三位小数，逆向年数取非负），
/// `summary` 为 `十曜 · 90 条主限真太阳弧方向`，`entries_text` 以 ` · ` 连接。
struct WesternTrueSolarArcDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用行星入座与留事件语义视图（主程序默认水星从本命起 400 天窗口）。
struct WesternPlanetaryMotionEventsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用界限分布语义视图（默认埃及界从上升起运、1°/年，主程序展示至 80 岁）。
struct WesternTermDistributionViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用界限绕行语义视图（默认埃及界从上升斜升绕行、Ptolemy 键，至 80 岁）。
struct WesternCircumambulationsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// Meridian / Topocentric / Koch 十曜至十二宫头主限语义视图。
struct WesternMeridianCuspDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternTopocentricCuspDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternKochCuspDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// Meridian / Topocentric / Koch 十曜至七赫尔墨斯点主限语义视图（ADR-0563）。
struct WesternMeridianLotDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternTopocentricLotDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternKochLotDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// Meridian / Topocentric / Koch 十曜至四辅助点主限语义视图（ADR-0564）。
struct WesternMeridianAuxiliaryPointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternTopocentricAuxiliaryPointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternKochAuxiliaryPointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// Meridian / Topocentric / Koch 十曜至十曜映点主限语义视图（ADR-0565）。
struct WesternMeridianAntiscionDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternTopocentricAntiscionDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternKochAntiscionDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// Meridian / Topocentric / Koch 十曜至本命中点主限语义视图（ADR-0566）。
struct WesternMeridianMidpointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternTopocentricMidpointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternKochMidpointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// Meridian / Topocentric / Koch 十曜至宫头映点主限语义视图（ADR-0567）。
struct WesternMeridianHouseCuspAntiscionDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternTopocentricHouseCuspAntiscionDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternKochHouseCuspAntiscionDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// Meridian / Topocentric / Koch 十曜至扩展中点主限语义视图（ADR-0568）。
struct WesternMeridianExtendedMidpointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternTopocentricExtendedMidpointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternKochExtendedMidpointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// Meridian / Topocentric / Koch 十曜至月球虚点主限语义视图（ADR-0569）。
struct WesternMeridianLunarPointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternTopocentricLunarPointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};
struct WesternKochLunarPointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用相位格局语义视图。
///
/// `patterns` 按 `aspect_patterns` 顺序保存每条格局文本（如
/// `大三角 太阳、月亮、木星`；星群带共同星座，如
/// `星群（天蝎） 太阳、月亮、水星`）；`summary` 为
/// `N 条相位格局：…`（以 ` · ` 连接），无格局时为 `无相位格局`。
struct WesternAspectPatternViewModel {
    std::vector<std::string> patterns;
    std::string summary;
};

/// 应用 ACG 视图中的一个地点最近线结果。
struct WesternAcgProximityViewModel {
    double distance_deg = 0.0;
    Body body = Body::Sun;
    western::AstrocartographyLineKind kind =
        western::AstrocartographyLineKind::Midheaven;
    double nearest_latitude_deg = 0.0;
    double nearest_longitude_deg = 0.0;
    std::string text;
};

/// 应用占星地理线（ACG）语义视图。
///
/// `lines` 按 `astrocartography` 顺序保存 40 条线的文本（中天/天底线为
/// `太阳 中天 经度 123.456°`，上升/下降线为
/// `太阳 上升 纬度 -50.000° 至 50.000°（经度 12.345°→67.890°）`，
/// 无采样点为 `太阳 上升 无采样点`）；`lines_text` 以 ` · ` 连接；
/// `proximities` 为每个输入地点到最近线的结果，`proximities_text`
/// 形如 `地点 纬度 39.904° 经度 116.407° · 最近 太阳 中天 · 距离 12.345°
/// · 最近点 纬度 12.345° 经度 123.456°`（多个地点以 ` · ` 连接）。
struct WesternAcgViewModel {
    std::vector<std::string> lines;
    std::vector<WesternAcgProximityViewModel> proximities;
    std::string lines_text;
    std::string proximities_text;
};

/// 应用固定恒星视位置语义视图。
///
/// `stars` 按 `FixedStar` 枚举（BSC5 英文常用名）顺序保存 60 条文本：
/// `Achernar 黄经 15.123° 黄纬 -59.456° 赤经 15.123° 赤纬 -59.456°`
/// （黄经/赤经归一到 [0,360)，黄纬/赤纬在 [-90,90]）；`summary` 为
/// `60 颗固定恒星：` 加所有文本以 ` · ` 连接。
struct WesternFixedStarViewModel {
    std::vector<std::string> stars;
    std::string summary;
};

/// 应用固定恒星每日升落与中天语义视图。
///
/// `summary` 含地点、UT1 窗口、恒星数与事件条数，如
/// `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21 11:58:51 UT1 · 60 颗固定恒星 · 240 条升落中天事件`；
/// `events` 按 `FixedStar` 枚举顺序与各恒星领域事件顺序保存每条
/// `Achernar 升起 2025-11-20 15:34:56 UT1`（恒星英文名、事件名与 UT1
/// 时刻）；`events_text` 以 ` · ` 连接。
struct WesternFixedStarRiseSetViewModel {
    std::string summary;
    std::vector<std::string> events;
    std::string events_text;
};

/// 应用固定恒星黄经相位语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 12 锚点 · 229 条黄经相位`；`aspects`
/// 按领域 `fixed_star_aspects` 顺序（恒星枚举序、锚点枚举序）保存每条
/// `Achernar 拱相 金星 分离 118.054° 容许 1.946°`（恒星英文名、相位中文名、
/// 锚点中文名、实际角距与容许度三位小数）；`aspects_text` 以 ` · `
/// 连接。
struct WesternFixedStarAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用固定恒星与本命锚点赤纬平行/反平行语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 12 锚点 · 容许 1.200° · N 条赤纬平行反平行`；
/// `aspects` 按领域 `fixed_star_declination_aspects` 顺序（恒星枚举序、
/// 锚点枚举序）保存每条 `Achernar 平行 金星 恒星赤纬 -57.235° 锚点赤纬
/// -4.301° 偏差 1.234°`（恒星英文名、平行/反平行、锚点中文名、恒星与
/// 锚点赤纬、偏差三位小数）；`aspects_text` 以 ` · ` 连接。
struct WesternFixedStarDeclinationAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用固定恒星与本命锚点黄纬平行/反平行语义视图；文本与赤纬视图同构，
/// 字段为恒星黄纬、锚点黄纬，摘要为 `… 条黄纬平行反平行`。
struct WesternFixedStarLatitudeAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用固定恒星之间赤纬平行/反平行语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 容许 1.200° · N 对赤纬平行反平行`；
/// `aspects` 按领域 `fixed_star_pair_declination_aspects` 顺序（first、
/// 再 second 枚举序）保存每条 `Achernar 平行 Adhara 赤纬
/// -57.235°/-28.988° 偏差 1.234°`；`aspects_text` 以 ` · ` 连接。
struct WesternFixedStarPairDeclinationAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用固定恒星之间黄纬平行/反平行语义视图；文本同构，字段为 `黄纬
/// -57.235°/-28.988°`，摘要为 `… 对黄纬平行反平行`。
struct WesternFixedStarPairLatitudeAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用星体容许度与入相/出相语义视图。
///
/// `summary` 为 `十曜 · 星体容许度 · N 条入相出相相位`；`aspects` 按领域
/// `phased_aspects` 顺序（`first < second` 的 `kBodyOrder`）保存每条
/// `太阳 合相 月亮 出相 分离 118.054° 偏差 2.000° 容许 13.500°`
/// （第一星体中文名、相位中文名、第二星体中文名、入相/出相/无、实际
/// 角距、偏差与容许度上限三位小数）；`aspects_text` 以 ` · ` 连接。
struct WesternPhasedAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用角度参与黄经相位语义视图。
///
/// `summary` 为 `十曜、上升与中天 · N 条黄经相位`；`aspects` 按领域
/// `chart_point_aspects` 顺序（`first < second` 的 `ChartPoint` 枚举序）
/// 保存每条 `太阳 刑相 上升 分离 0.000° 容许 0.000°`（第一锚点中文名、
/// 相位中文名、第二锚点中文名、实际角距与容许度三位小数）；`aspects_text`
/// 以 ` · ` 连接。
struct WesternChartPointAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用宫头参与黄经相位语义视图。
///
/// `summary` 为 `十曜与十二宫头 · N 条黄经相位`；`aspects` 按领域
/// `house_cusp_aspects` 顺序（`first < second` 的
/// `AspectPatternHouseMember` 枚举序）保存每条
/// `太阳 合相 第1宫头 分离 0.000° 容许 0.000°`（第一锚点中文名/宫头名、
/// 相位中文名、第二锚点中文名/宫头名、实际角距与容许度三位小数）；
/// `aspects_text` 以 ` · ` 连接。
struct WesternHouseCuspAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用月球虚点参与黄经相位语义视图。
///
/// `summary` 为 `十曜与六月球虚点 · 真交点 · N 条黄经相位`（平交点时为
/// `平交点`）；`aspects` 按领域 `lunar_point_aspects` 顺序（`first < second`
/// 的 `AspectPatternMember` 枚举序）保存每条
/// `太阳 拱相 北交点 分离 119.000° 容许 1.000°`（十曜按 `kBodyOrder`
/// 中文名、虚点按 `lunar_point_name`、相位中文名、实际角距与容许度三位
/// 小数）；`aspects_text` 以 ` · ` 连接。
struct WesternLunarPointAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用七赫尔墨斯点参与黄经相位语义视图。
///
/// `summary` 为 `十曜与七赫尔墨斯点 · 昼盘 · N 条黄经相位`（夜盘时为
/// `夜盘`）；`aspects` 按领域 `hermetic_lot_aspects` 顺序（`first < second`
/// 的 `AspectPatternLotMember` 枚举序）保存每条
/// `太阳 拱相 福点 分离 119.000° 容许 1.000°`（十曜按 `kBodyOrder` 中文名、
/// 七赫尔墨斯点按 `lot_name`、相位中文名、实际角距与容许度三位小数）；
/// `aspects_text` 以 ` · ` 连接。
struct WesternHermeticLotAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用四辅助点参与黄经相位语义视图。
///
/// `summary` 为 `十曜与四辅助点 · N 条黄经相位`；`aspects` 按领域
/// `auxiliary_point_aspects` 顺序（`first < second` 的
/// `AspectPatternAuxiliaryPointMember` 枚举序）保存每条
/// `太阳 拱相 宿命点 分离 119.000° 容许 1.000°`（十曜按 `kBodyOrder`
/// 中文名、四辅助点按 `auxiliary_point_name`、相位中文名、实际角距与
/// 容许度三位小数）；`aspects_text` 以 ` · ` 连接。
struct WesternAuxiliaryPointAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用流年星体对本命上升/中天的精确相位语义视图。
///
/// `summary` 为 `流年 太阳 · 上升与中天 · N 条黄经相位`；`aspects` 按
/// 领域 `find_transit_angle_aspects` 顺序（`jd_tdb` 升序，同一时刻按
/// `angle` 再按 `kind`）保存每条
/// `2025-01-01T00:00:00 UT1 太阳 刑相 上升 分离 90.000° 容许 0.000°`
/// （UT1 民用时间、流年体中文名、相位中文名、`ChartPoint` 上升/中天、
/// 实际角距与残差三位小数）；`aspects_text` 以 ` · ` 连接。
struct WesternTransitAngleAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用流年星体对本命十二宫头的精确相位语义视图。
///
/// `summary` 为 `流年 太阳 · 十二宫头 · N 条黄经相位`；`aspects` 按
/// 领域 `find_transit_house_cusp_aspects` 顺序（`jd_tdb` 升序，同一时刻
/// 按 `house` 再按 `kind`）保存每条
/// `2025-01-01T00:00:00 UT1 太阳 刑相 第1宫头 分离 90.000° 容许 0.000°`
/// （UT1 民用时间、流年体中文名、相位中文名、第N宫头、实际角距与残差
/// 三位小数）；`aspects_text` 以 ` · ` 连接。
struct WesternTransitHouseCuspAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用流年星体之间的精确相位语义视图。
///
/// `summary` 为 `流年 太阳—月亮 · N 条黄经相位`；`aspects` 按领域
/// `find_transit_pair_aspects` 顺序（`jd_tdb` 升序，同一时刻按 `kind`）
/// 保存每条
/// `2025-01-01T00:00:00 UT1 太阳 冲相 月亮 分离 180.000° 容许 0.000°`
/// （UT1 民用时间、两颗流年体中文名、相位中文名、实际角距与残差三位
/// 小数）；`aspects_text` 以 ` · ` 连接。
struct WesternTransitPairAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用本地真太阳时/平太阳时/均时差语义视图。
///
/// 顺序调用 `apparent_solar_time(chart)`、`mean_solar_time(chart)` 与
/// `equation_of_time(chart)`（真 − 平，(−12,12]）；数值字段保留领域
/// 结果：`apparent_hour_angle_deg`（[0,360)）与 `apparent_hours`（[0,24)）、
/// `mean_hours`（[0,24)）、`equation_hours`/`equation_degrees`/
/// `equation_minutes`。`summary` 如 `真太阳时 15.234 时 · 平太阳时
/// 15.123 时 · 均时差 0.111 时`；`rows` 固定三行：`真太阳时`（`时角
/// N.NNN° · N.NNN 时`）、`平太阳时`（`N.NNN 时`）、`均时差`（`N.NNN 时 ·
/// N.NNN° · N.NNN 分`）；`rows_text` 以 ` · ` 连接（`标签 值` 形式）。
/// 计算失败时返回带 `solar time view` 上下文的错误；不调用星历、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含时区、夏令时、民用日期、
/// 城市库或页面。
struct WesternSolarTimeViewModel {
    double apparent_hour_angle_deg = 0.0;
    double apparent_hours = 0.0;
    double mean_hours = 0.0;
    double equation_hours = 0.0;
    double equation_degrees = 0.0;
    double equation_minutes = 0.0;
    std::string summary;
    std::vector<WesternRow> rows;
    std::string rows_text;
};

/// 应用固定恒星与十曜入相/出相语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 10 星体 · 188 条入相出相相位`；`aspects`
/// 按领域 `fixed_star_phased_aspects` 顺序（恒星枚举序、`kBodyOrder`）
/// 保存每条 `Achernar 拱相 金星 出相 分离 118.054° 容许 1.946°`
/// （恒星英文名、相位中文名、星体中文名、入相/出相/无、实际角距与
/// 容许度三位小数）；`aspects_text` 以 ` · ` 连接。
struct WesternFixedStarPhasedAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用固定恒星合相接触语义视图。
///
/// `summary` 含恒星数、锚点数、容许度与接触条数，如
/// `60 颗固定恒星 · 12 锚点 · 容许 1.000° · 5 条合相接触`；`contacts`
/// 按领域 `fixed_star_contacts` 顺序（恒星枚举序、锚点枚举序）保存每条
/// `Alcyone 合相 天王星 角距 0.893°`（恒星英文名、锚点中文名与角距三位
/// 小数）；`contacts_text` 以 ` · ` 连接。
struct WesternFixedStarContactViewModel {
    std::string summary;
    std::vector<std::string> contacts;
    std::string contacts_text;
};

/// 应用固定恒星与上升/中天入相/出相语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 2 角点 · 41 条入相出相相位`；`aspects`
/// 按领域 `fixed_star_angle_phased_aspects` 顺序（恒星枚举序、{上升,
/// 中天}）保存每条 `Alcyone 刑相 上升 入相 分离 87.719° 容许
/// 2.281°`（恒星英文名、相位中文名、角点中文名、入相/出相/无、实际
/// 角距与容许度三位小数）；`aspects_text` 以 ` · ` 连接。
struct WesternFixedStarAnglePhasedAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用固定恒星之间入相/出相语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 534 对入相出相相位`；`aspects` 按领域
/// `fixed_star_pair_phased_aspects` 顺序（first、再 second 枚举序）保存
/// 每条 `Achernar 拱相 Adhara 出相 分离 125.446° 容许 5.446°`
/// （两颗恒星英文名、相位中文名、入相/出相/无、实际角距与容许度三位
/// 小数）；`aspects_text` 以 ` · ` 连接。
struct WesternFixedStarPairPhasedAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用固定恒星与十二宫宫头入相/出相语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 12 宫头 · 236 条入相出相相位`；`aspects`
/// 按领域 `fixed_star_cusp_phased_aspects` 顺序（恒星枚举序、宫头 1..12）
/// 保存每条 `Adhara 冲相 第6宫 出相 分离 172.979° 容许 7.021°`
/// （恒星英文名、相位中文名、宫头序号、入相/出相/无、实际角距与容许度
/// 三位小数）；`aspects_text` 以 ` · ` 连接。
struct WesternFixedStarCuspPhasedAspectViewModel {
    std::string summary;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用固定恒星至四角点主限语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 4 角点 · N 条主限方向`；`entries` 按领域
/// `primary_directions_from_fixed_stars` 顺序（恒星枚举序、目标枚举序）保存
/// 每条 `Sirius→中天 直接 176.448° 176.448 年 逆向 183.552° 183.552 年`
/// （恒星英文名、目标名称、正逆弧与按时间键换算的年数三位小数；逆向年数
/// 取非负）；`entries_text` 以 ` · ` 连接。
struct WesternFixedStarAngleDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用固定恒星之间主限语义视图。
///
/// `summary` 为 `60 颗固定恒星 · N 条主限弧`；`entries` 按领域
/// `primary_directions_between_fixed_stars` 顺序（significator 枚举序、
/// promissor 枚举序，跳过同一恒星）保存每条
/// `Achernar→Adhara 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （恒星英文名、正逆弧与按时间键换算的年数三位小数；逆向年数取非负）；
/// `entries_text` 以 ` · ` 连接。
struct WesternFixedStarPairDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用固定恒星至十二宫头主限语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 12 宫头 · N 条主限方向`；`entries` 按领域
/// `primary_directions_from_fixed_stars_to_house_cusps` 顺序（恒星枚举序、
/// 宫头 1..12）保存每条 `Achernar→第1宫 直接 123.456° 123.456 年 逆向
/// 45.678° 45.678 年`（恒星英文名、宫头序号、正逆弧与按时间键换算的年数
/// 三位小数；逆向年数取非负）；`entries_text` 以 ` · ` 连接。
struct WesternFixedStarCuspDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用固定恒星至七赫尔墨斯点主限语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 7 赫尔墨斯点 · N 条主限方向`；`entries`
/// 按领域 `primary_directions_from_fixed_stars_to_hermetic_lots` 顺序（恒星
/// 枚举序、`LotKind` 顺序）保存每条 `Achernar→福点 直接 123.456° 123.456 年
/// 逆向 45.678° 45.678 年`（恒星英文名、点名、正逆弧与按时间键换算的年数
/// 三位小数；逆向年数取非负）；`entries_text` 以 ` · ` 连接。
struct WesternFixedStarLotDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用固定恒星至四辅助点主限语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 4 辅助点 · N 条主限方向`；`entries` 按领域
/// `primary_directions_from_fixed_stars_to_auxiliary_points` 顺序（恒星枚举
/// 序、`AuxiliaryPointKind` 顺序）保存每条 `Achernar→宿命点 直接 123.456°
/// 123.456 年 逆向 45.678° 45.678 年`（恒星英文名、辅助点名、正逆弧与按
/// 时间键换算的年数三位小数；逆向年数取非负）；`entries_text` 以 ` · `
/// 连接。
struct WesternFixedStarAuxiliaryPointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用固定恒星至本命中点主限语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 66 对中点 · N 条主限方向`；`entries` 按领域
/// `primary_directions_from_fixed_stars_to_midpoints` 顺序（恒星枚举序、
/// 中点对顺序、每对先 direct 后 opposite）保存每条
/// `Achernar→太阳/月亮 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （对点条目标记 ` 对点`，位于中点名之后、` 直接` 之前）；恒星英文名、
/// 中点对名、正逆弧与按时间键换算的年数三位小数（逆向年数取非负）；
/// `entries_text` 以 ` · ` 连接。
struct WesternFixedStarMidpointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用固定恒星至映点与对映点主限语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 20 映点 · N 条主限方向`；`entries` 按领域
/// `primary_directions_from_fixed_stars_to_antiscia` 顺序（恒星枚举序、
/// 来源星、映点/对映点）保存每条
/// `Achernar→太阳 映点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （恒星英文名、来源星名、映点/对映点名称、正逆弧与按时间键换算的年数
/// 三位小数；逆向年数取非负）；`entries_text` 以 ` · ` 连接。
struct WesternFixedStarAntiscionDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用固定恒星至十二宫头映点与对映点主限语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 24 宫头映点 · N 条主限方向`；`entries` 按
/// 领域 `primary_directions_from_fixed_stars_to_house_cusp_antiscia` 顺序
/// （恒星枚举序、宫头 1..12、映点/对映点）保存每条
/// `Achernar→第1宫 映点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （恒星英文名、宫头序号、映点/对映点名称、正逆弧与按时间键换算的年数
/// 三位小数；逆向年数取非负）；`entries_text` 以 ` · ` 连接。
struct WesternFixedStarHouseCuspAntiscionDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用固定恒星至六月球虚点主限语义视图。
///
/// `summary` 为 `60 颗固定恒星 · 6 月球虚点 · N 条主限方向`；`entries` 按
/// 领域 `primary_directions_from_fixed_stars_to_lunar_points` 顺序（恒星
/// 枚举序、`LunarPointKind` 顺序）保存每条
/// `Achernar→北交点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （恒星英文名、虚点名、正逆弧与按时间键换算的年数三位小数；逆向年数
/// 取非负）；`entries_text` 以 ` · ` 连接。
struct WesternFixedStarLunarPointDirectionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用高奎林 36 扇区语义视图。
///
/// `summary` 含正区/中性区计数，如 `高奎林 36 扇区 · 正区 5 · 中性区 5`；
/// `bodies` 按 `kBodyOrder` 保存每条
/// `太阳 扇区 28 正区 黄经 238.922°`（星体中文名、扇区 1..36、分区名
/// 与黄经三位小数）；`sectors` 保存 36 个扇区的星体数文本，如
/// `扇区 16 2 颗`；`bodies_text` 与 `sectors_text` 分别以 ` · ` 连接。
struct WesternGauquelinViewModel {
    std::string summary;
    std::vector<std::string> bodies;
    std::string bodies_text;
    std::vector<std::string> sectors;
    std::string sectors_text;
};

/// 应用西洋交点与平/真莉莉丝语义视图。
///
/// `summary` 为 `6 个日月虚点 · 真交点`（`NodeModel::MeanNode` 时为
/// `平交点`）；`points` 按 `LunarPointKind` 顺序（北交点、南交点、平
/// 莉莉丝、真莉莉丝、平近地点、真近地点）保存每条
/// `北交点 双鱼 15°16′ 7宫 逆 0.24°/日`（虚点名、星座/度数、落宫、顺逆
/// 与速度两位小数）；`points_text` 以 ` · ` 连接。
struct WesternLunarPointViewModel {
    std::string summary;
    std::vector<std::string> points;
    std::string points_text;
};

/// 应用辅助点语义视图。
///
/// `summary` 含个数、地方视恒星时、真黄赤交角与纬度，如
/// `4 个辅助点 · 地方视恒星时 60.250° · 真黄赤交角 23.438° · 纬度 0.000°`；
/// `points` 按 `AuxiliaryPointKind` 顺序（宿命点、反宿命点、东升点、西降点）
/// 保存每条 `宿命点 白羊 0°00′ 7宫`（点名、星座/度数与落宫）；`points_text`
/// 以 ` · ` 连接。
struct WesternAuxiliaryPointViewModel {
    std::string summary;
    std::vector<std::string> points;
    std::string points_text;
};

/// 应用七赫尔墨斯点语义视图。
///
/// `day_chart` 沿用领域 `LotSet::day_chart`；`summary` 形如
/// `夜盘 · 7 个赫尔墨斯点`；`positions` 按 `LotKind` 顺序（福点、精神点、
/// 爱欲点、必然点、勇气点、胜利点、复仇点）保存每条
/// `福点 天秤 10°00′ 10宫`（点名、星座/度数与落宫）；`positions_text`
/// 以 ` · ` 连接。
struct WesternHermeticLotViewModel {
    bool day_chart = false;
    std::string summary;
    std::vector<std::string> positions;
    std::string positions_text;
};

/// 应用自定义阿拉伯点（Lot）公式语义视图。
///
/// `day_chart` 沿用领域 `CustomLotResult::day_chart`；`summary` 形如
/// `昼盘 · 自定义阿拉伯点 190.000° 天秤 10°00′ 10宫`（昼夜、黄经三位
/// 小数、星座/度数与落宫）；`text` 为 `天秤 10°00′ 10宫`。
struct WesternCustomLotViewModel {
    bool day_chart = false;
    std::string summary;
    std::string text;
};

/// 应用固定传统阿拉伯点（Al-Biruni §476 精选 28 项）语义视图。
struct WesternTraditionalLotsViewModel {
    bool day_chart = false;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用古典行星接纳语义视图。
///
/// `day_chart` 沿用领域 `ReceptionSet::day_chart`；`summary` 含昼夜、
/// 接纳条数与互惠对数，如 `夜盘 · 接纳 28 条 · 互惠 4 对`；`receptions`
/// 按领域顺序（接收者、被接收者、尊贵类别）保存每条
/// `太阳 接纳 金星 十度`（接收者、`接纳`、被接收者与尊贵类别名）；
/// `mutual` 按领域顺序保存每条 `太阳 ↔ 金星`；`receptions_text` 与
/// `mutual_text` 分别以 ` · ` 连接。
struct WesternReceptionViewModel {
    bool day_chart = false;
    std::string summary;
    std::vector<std::string> receptions;
    std::string receptions_text;
    std::vector<std::string> mutual;
    std::string mutual_text;
};

/// 应用太阳附近状态（combustion）语义视图。
///
/// `summary` 含太阳黄经与四种状态计数，如
/// `太阳 黄经 238.922° · 9 曜 · 日核 0 · 焦伤 2 · 光束下 2 · 无 5`；`bodies`
/// 按 `kBodyOrder` 去掉太阳顺序（月、水、金、火、木、土、天、海、冥）保存
/// 每条 `月亮 焦伤 黄经 246.701° 距日 7.779°`（星体中文名、状态名、黄经与
/// 最短角距三位小数）；`bodies_text` 以 ` · ` 连接。
struct WesternSolarProximityViewModel {
    std::string summary;
    std::vector<std::string> bodies;
    std::string bodies_text;
};

/// 应用月空亡语义视图。
///
/// `summary` 含范围、口径与判定，如 `传统 · 精确成相 · 非空亡`；`details`
/// 按固定顺序保存：`月亮 黄经 246.701° 速度 11.879°/日 离星座 1.961 天`、
/// 有下一相位时的 `下一相位 火星 合相 0.468 天`、有上一相位时的
/// `上一相位 水星 六合 -0.123 天`、`下一相位在离星座后`（仅真）与
/// `星座例外`（仅真）；`details_text` 以 ` · ` 连接。
struct WesternVoidOfCourseViewModel {
    bool void_of_course = false;
    std::string summary;
    std::vector<std::string> details;
    std::string details_text;
};

/// 应用十二宫宫头宫神星语义视图。
///
/// `day_chart` 沿用领域计算所用的昼夜；`summary` 含昼夜与七古典行星
/// 作为宫神星出现的宫头次数，如 `夜盘 · 12 宫头 · 太阳 1 · 月亮 3 · 水星
/// 1 · 金星 1 · 火星 3 · 木星 1 · 土星 3`（并列时每颗都计入）；`houses`
/// 按第 1..12 宫头顺序保存每条 `第1宫 狮子 28°04′ 太阳`（宫号、宫头
/// 星座/度数与并列宫神星中文名用 `、` 连接，如 `第9宫 金牛 2°26′
/// 月亮、金星`）；`houses_text` 以 ` · ` 连接。
struct WesternHouseAlmutenViewModel {
    bool day_chart = false;
    std::string summary;
    std::vector<std::string> houses;
    std::string houses_text;
};

/// 应用任意度数（以本命上升接入）与中天宫神星语义视图。
///
/// `summary` 含点数与昼夜，如 `宫神星 2 点 · 夜盘`；`entries` 按上升、
/// 中天顺序保存每条 `上升 狮子 28°04′ 太阳`（点名称、该黄经的星座/
/// 度数与并列宫神星中文名用 `、` 连接）；`entries_text` 以 ` · ` 连接。
struct WesternDegreeAlmutenViewModel {
    bool day_chart = false;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用行星喜乐宫语义视图。
///
/// `summary` 含行星数与在喜乐宫数，如 `7 古典行星 · 1 颗在喜乐宫`；
/// `bodies` 按日、月、水、金、火、木、土顺序保存每条
/// `太阳 喜乐宫 9宫 实际 3宫 不在喜乐宫`（星体中文名、传统喜乐宫号、
/// 按本命宫头判定的实际落宫与是否在喜乐宫）；`bodies_text` 以 ` · `
/// 连接。
struct WesternPlanetaryJoyViewModel {
    std::string summary;
    std::vector<std::string> bodies;
    std::string bodies_text;
};

/// 应用古典行星必然尊贵评分语义视图。
///
/// `day_chart` 沿用领域 `DignityScoreSet::day_chart`；`summary` 含昼夜与
/// 最高分行星（并列取枚举序先者），如 `夜盘 · 最高 木星 6 分`；`bodies`
/// 按日、月、水、金、火、木、土顺序保存每条 `太阳 -5 分 游走` 或
/// `金星 -5 分 非游走`（星体中文名、Lilly 必然尊贵总分与是否游走）；
/// `bodies_text` 以 ` · ` 连接。
struct WesternDignityScoreViewModel {
    bool day_chart = false;
    std::string summary;
    std::vector<std::string> bodies;
    std::string bodies_text;
};

/// 应用古典行星定位星链语义视图。
///
/// `summary` 含终点与闭环数，如 `7 古典行星 · 终点 无 · 闭环 1`；
/// `chains` 按 `ClassicalRuler` 枚举序（日、月、水、金、火、木、土）保存
/// 每条，自庙星为 `太阳 自庙`，其余按次序以 ` → ` 连接（如 `太阳 → 火星
/// → 木星 → 月亮 闭环`），进入不含自庙终点的闭环时追加 ` 闭环`；
/// `chains_text` 以 ` · ` 连接。
struct WesternDispositorViewModel {
    std::string summary;
    std::vector<std::string> chains;
    std::string chains_text;
};

/// 应用古典行星光线传递与收集语义视图。
///
/// `summary` 含传递与收集条数，如 `传递 3 条 · 收集 0 条`；`translations`
/// 按领域顺序保存每条 `月亮 传递 太阳 合相（7.779°）→ 火星 合相（5.221°）`
/// （传递者、源星与相位/角距误差、目标星与相位/角距误差）；
/// `collections` 按领域顺序保存每条 `土星 收集 水星 合相（0.123°）/ 金星
/// 合相（0.456°）`（收集者、第一/第二星与相位/角距误差）；两个 `_text`
/// 字段分别以 ` · ` 连接。
struct WesternLightTransferViewModel {
    std::string summary;
    std::vector<std::string> translations;
    std::string translations_text;
    std::vector<std::string> collections;
    std::string collections_text;
};

/// 应用行星宗派半球（halb）与 hayz 语义视图。
///
/// `day_chart` 为真表示昼盘；`summary` 含昼夜与 halb/hayz 计数，如
/// `夜盘 · halb 1 · hayz 0`；`bodies` 按日、月、水、金、火、木、土顺序
/// 保存每条 `太阳 昼生 阳 天蝎 高度 -69.781° 地平线下 halb 非hayz`
/// （星体中文名、宗派归属、性别、所在星座、几何高度、地平线上下及
/// halb/hayz 判定；水星为 `共 中性` 且不判）；`bodies_text` 以 ` · `
/// 连接。
struct WesternHayzViewModel {
    bool day_chart = false;
    std::string summary;
    std::vector<std::string> bodies;
    std::string bodies_text;
};

/// 应用行星黄经相位（oriental/occidental）语义视图。
///
/// `summary` 含太阳黄经与东出/西入/未定计数，如
/// `太阳 黄经 238.922° · 5 曜 · 东出 3 · 西入 2 · 未定 0`；`bodies` 按
/// 水、金、火、木、土顺序保存每条 `水星 东出 黄经 237.485° 顺行角距
/// 1.437°`（星体中文名、相位名、黄经与从行星黄经顺行到太阳黄经的角距
/// 三位小数）；`bodies_text` 以 ` · ` 连接。
struct WesternPlanetaryPhaseViewModel {
    std::string summary;
    std::vector<std::string> bodies;
    std::string bodies_text;
};

/// 应用古典行星偶然尊贵评分语义视图。
///
/// `summary` 含最高分行星（并列取枚举序先者），如
/// `古典行星 · 最高 火星 4 分`；`bodies` 按日、月、水、金、火、木、土
/// 顺序保存每条 `太阳 3宫 总分 3 分 宫位 +1、快行 +2`（星体中文名、宫位、
/// 总分与已命中分项：分项名、带符号权重，部分相成相附 `（见证星）`，如
/// 土星 `吉星拱相 +4（木星）`）；`bodies_text` 以 ` · ` 连接。
struct WesternAccidentalDignityViewModel {
    std::string summary;
    std::vector<std::string> bodies;
    std::string bodies_text;
};

/// 应用星历层偶然尊贵扩展语义视图。
///
/// `summary` 含最高分行星（并列取枚举序先者）与“星历偶然”，如
/// `星历偶然 · 最高 火星 4 分`；`bodies` 按日、月、水、金、火、木、土
/// 顺序保存每条宫位、总分与已命中分项文本（分项含节点与 Regulus/
/// Spica/Algol 合相项）；`bodies_text` 以 ` · ` 连接；`points` 按北交点、
/// 南交点、Regulus、Spica、Algol 顺序保存每条 `北交点 黄经 345.270°`
/// （黄经三位小数）；`points_text` 以 ` · ` 连接。
struct WesternEphemerisAccidentalDignityViewModel {
    std::string summary;
    std::vector<std::string> bodies;
    std::string bodies_text;
    std::vector<std::string> points;
    std::string points_text;
};

/// 应用古典行星尊贵合计语义视图。
///
/// `summary` 含最高合计分行星（并列取枚举序先者），如
/// `7 古典行星 · 最高 木星 15 分`；`bodies` 按日、月、水、金、火、木、土
/// 顺序保存每条 `太阳 必然 -5 · 互容 0 · 偶然 3 · 合计 -2`（星体中文名
/// 与必然/互容/偶然/合计四项分数）；`bodies_text` 以 ` · ` 连接。
struct WesternDignityTotalViewModel {
    std::string summary;
    std::vector<std::string> bodies;
    std::string bodies_text;
};

/// 应用星历层尊贵合计语义视图。
///
/// `summary` 含最高合计分行星（并列取枚举序先者）与“星历合计”，如
/// `星历合计 7 古典行星 · 最高 木星 15 分`；`bodies` 按日、月、水、金、
/// 火、木、土顺序保存每条 `太阳 必然 -5 · 互容 0 · 偶然 3 · 合计 -2`
/// （偶然分含节点与固定恒星项）；`bodies_text` 以 ` · ` 连接。
struct WesternEphemerisDignityTotalViewModel {
    std::string summary;
    std::vector<std::string> bodies;
    std::string bodies_text;
};

/// 应用古典行星夹宫与吉星围合语义视图。
///
/// `summary` 含凶星夹宫与吉星围合条数，如 `凶星夹宫 0 条 · 吉星围合 0 条`；
/// `besiegements` 按领域顺序保存每条 `太阳 夹宫 后 火星 12.345° 前 土星
/// 11.000°`（目标、`夹宫`、后/前夹持星与各自角距三位小数；无条目时为空）；
/// `benefic_besiegements` 以同样格式保存 `太阳 围合 后 金星 …° 前 木星
/// …°`；两个 `_text` 字段分别以 ` · ` 连接。
struct WesternBesiegementViewModel {
    std::string summary;
    std::vector<std::string> besiegements;
    std::string besiegements_text;
    std::vector<std::string> benefic_besiegements;
    std::string benefic_besiegements_text;
};

/// 应用古典行星光线围攻（Sahl 口径）语义视图。
///
/// `summary` 含条数，如 `凶星光线围攻 0 条`；`ray_besiegements` 按领域
/// 顺序保存每条 `太阳 光线围攻 离 火星 合相 5.221° 入 土星 刑相 3.456°`
/// （目标、`光线围攻`、`离`/`入`、凶星、相位中文名与角距三位小数）；
/// `ray_besiegements_text` 以 ` · ` 连接，无条目时为空。
struct WesternRayBesiegementViewModel {
    std::string summary;
    std::vector<std::string> ray_besiegements;
    std::string ray_besiegements_text;
};

/// 应用 al-Biruni 围合（星座层面身体围困）语义视图。
///
/// `summary` 含条数与夹持星对，如 `al-Biruni 围困 0 条 · 凶星`；`entries`
/// 按领域顺序保存每条 `太阳 同星座 后 火星 12.345° 前 土星 11.000°`
/// （目标、`同星座`/`相邻星座`、前后夹持星与各自角距三位小数）；
/// `entries_text` 以 ` · ` 连接，无条目时为空。
struct WesternAlBiruniBesiegementViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 al-Biruni 光线围困语义视图。
///
/// `summary` 含条数与夹持星对，如 `al-Biruni 光线围困 0 条 · 凶星`；
/// `entries` 按领域顺序保存每条 `太阳 六合 前 火星 5.221° 后 土星
/// 4.456°`（目标、相位中文名、前/后夹持星与各自有向黄经差三位小数）；
/// `entries_text` 以 ` · ` 连接，无条目时为空。
struct WesternAlBiruniRayBesiegementViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用围困干预（intervention）语义视图。
///
/// `summary` 含条数与夹持星对，如 `围困干预 6 条 · 凶星`；`entries` 按
/// 领域顺序保存每条 `太阳 水星 合相 干预 落点 237.485° 偏移 -1.437°
/// 容许 1.437°`（目标、干预星、相位中文名、`干预`、落点黄经、从目标到
/// 落点的有向偏移（正为前方、负为后方）与绝对偏差，均三位小数）；
/// `entries_text` 以 ` · ` 连接，无条目时为空。
struct WesternEnclosureInterventionViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用遏制（containment，perischesis）语义视图。
///
/// `summary` 含条数，如 `遏制 8 条`；`entries` 按领域顺序保存每条
/// `月亮 被 木星 遏制 目标 射手 后 天蝎 拱相 前 摩羯 冲相`（目标、包围
/// 星、`遏制`、目标星座、后/前相邻星座及对应相位中文名）；`entries_text`
/// 以 ` · ` 连接，无条目时为空。
struct WesternContainmentViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用围攻虐待（未受干预的身体围困）语义视图。
///
/// `summary` 含条数与夹持星对，如 `围攻虐待 0 条 · 凶星`；`entries` 按
/// 领域顺序保存每条 `太阳 夹宫 后 火星 12.345° 前 土星 11.000°`
/// （凶星对）或 `太阳 围合 后 金星 12.345° 前 木星 11.000°`
/// （吉星对；目标、`夹宫`/`围合`、前后夹持星与各自角距三位小数）；
/// `entries_text` 以 ` · ` 连接，无条目时为空。
struct WesternUnmitigatedBesiegementViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用映点与对映点位置语义视图。
///
/// `summary` 含锚点数，如 `映点位置 12 点`；`entries` 按 `ChartPoint`
/// 枚举序（十曜、上升、中天）保存每条 `太阳 黄经 238.922° 映点
/// 301.078° 水瓶 6宫 对映点 121.078° 狮子 12宫`（锚点名、源黄经、映点/
/// 对映点黄经、星座与落宫，黄经三位小数）；`entries_text` 以 ` · `
/// 连接。
struct WesternAntiscionPositionViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用映点直接接触语义视图。
///
/// `summary` 含条数与容许度，如 `映点接触 2 条 · 容许 1.000°`；
/// `entries` 按领域顺序保存每条 `太阳 与 冥王星 映点 接触 反射
/// 301.078° 容许 0.628°`（第一锚点、`与`、第二锚点、`映点`/`对映点`、
/// `接触`、第一锚点的反射黄经与圆周偏差，均三位小数）；`entries_text`
/// 以 ` · ` 连接，无条目时为空。
struct WesternAntiscionContactViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用赤纬位置语义视图。
///
/// `summary` 含锚点数，如 `赤纬位置 12 点`；`entries` 按 `ChartPoint`
/// 枚举序（十曜、上升、中天）保存每条 `太阳 黄经 238.922° 黄纬
/// -0.000° 赤纬 -19.918°`（锚点名、源黄经、黄纬与赤道赤纬，均三位
/// 小数）；`entries_text` 以 ` · ` 连接。
struct WesternDeclinationPositionViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用赤纬平行/反平行语义视图。
///
/// `summary` 含条数与容许度，如 `赤纬相位 7 条 · 容许 1.200°`；`entries`
/// 按领域顺序保存每条 `太阳 与 水星 平行 赤纬 -19.918°/-18.872° 容许
/// 1.046°`（第一/第二锚点、`平行`/`反平行`、第一与第二锚点赤纬、圆周
/// 偏差，均三位小数）；`entries_text` 以 ` · ` 连接，无条目时为空。
struct WesternDeclinationAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用宫头映点与对映点位置语义视图。
///
/// `summary` 含宫头数，如 `宫头映点 12 宫`；`entries` 按 1..12 宫顺序保存
/// 每条 `1宫 黄经 148.079° 映点 31.921° 金牛 8宫 对映点 211.921°
/// 天蝎 2宫`（宫号、源黄经、映点/对映点黄经、星座与落宫，黄经三位
/// 小数）；`entries_text` 以 ` · ` 连接。
struct WesternHouseCuspAntiscionViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用宫头赤纬位置语义视图。
///
/// `summary` 含宫头数，如 `宫头赤纬 12 宫`；`entries` 按 1..12 宫顺序保存
/// 每条 `1宫 黄经 148.079° 赤纬 12.141°`（宫号、源黄经与赤道赤纬，
/// 黄经与赤纬三位小数）；`entries_text` 以 ` · ` 连接。
struct WesternHouseCuspDeclinationViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用宫头赤纬相位语义视图。
///
/// `summary` 含条数与容许度，如 `宫头赤纬相位 24 条 · 容许 1.200°`；
/// `entries` 按领域顺序保存每条 `1宫 与 上升 平行 赤纬
/// 12.141°/12.141° 容许 0.000°`（宫号、`与`、锚点、`平行`/`反平行`、
/// 宫头与锚点赤纬、圆周偏差，均三位小数）；`entries_text` 以 ` · `
/// 连接，无条目时为空。
struct WesternHouseCuspDeclinationAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用映点/对映点相位语义视图。
///
/// `summary` 含条数，如 `映点相位 144 条`；`entries` 按领域顺序保存每条
/// `太阳 与 月亮 映点 六合 反射黄经 301.078° 精确 60.000° 角距
/// 54.377° 容许 5.623°`（第一/第二锚点、`映点`/`对映点`、相位名、反射
/// 黄经、精确相位角、实际角距与偏差，均三位小数）；`entries_text` 以
/// ` · ` 连接，无条目时为空。
struct WesternAntiscionAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用宫头映点/对映点相位语义视图。
///
/// `summary` 含条数，如 `宫头映点相位 146 条`；`entries` 按领域顺序保存
/// 每条 `1宫 与 木星 映点 刑相 反射黄经 31.921° 精确 90.000° 角距
/// 83.087° 容许 6.913°`（宫号、`与`、锚点、`映点`/`对映点`、相位名、
/// 反射黄经、精确相位角、实际角距与偏差，均三位小数）；`entries_text`
/// 以 ` · ` 连接，无条目时为空。
struct WesternHouseCuspAntiscionAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用古典特殊度数语义视图。
///
/// `summary` 含锚点数，如 `特殊度数 12 点`；`entries` 按锚点顺序保存每条
/// `太阳 黄经 238.922° 天蝎 28.922° 无`（锚点、源黄经、星座名、星座内
/// 度数；黄经与度数三位小数；命中标记按 `陷度`/`慢病`/`增福` 顺序以
/// 空格分隔，未命中任一类别时以 `无` 表示）；`entries_text` 以 ` · `
/// 连接。
struct WesternSpecialDegreeViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用固定恒星偕日合语义视图。
///
/// `summary` 含 UT1 窗口、恒星数与次数，如
/// `窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 60 颗固定恒星 · 2 次偕日合`；
/// `events` 按 `FixedStar` 枚举顺序与各恒星领域事件顺序保存每条
/// `Antares 偕日合 2025-12-02 01:34:07 UT1 黄经 250.119°`（恒星英文名、
/// UT1 时刻与合时黄经三位小数）；`events_text` 以 ` · ` 连接。
struct WesternHeliacalConjunctionViewModel {
    std::string summary;
    std::vector<std::string> events;
    std::string events_text;
};

/// 应用固定恒星偕日升/偕日没语义视图。
///
/// `summary` 含地点、UT1 窗口、恒星数与事件条数，如
/// `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 60 颗固定恒星 · 4 条偕日升落事件`；
/// `events` 按 `FixedStar` 枚举顺序与各恒星领域事件顺序保存每条
/// `Antares 偕日没 2025-11-25 18:13:45 UT1 太阳高度 -6.212° 时角 96.652°`
/// （恒星英文名、事件名、UT1 时刻、太阳高度与时角三位小数）；
/// `events_text` 以 ` · ` 连接。
struct WesternHeliacalEventViewModel {
    std::string summary;
    std::vector<std::string> events;
    std::string events_text;
};

/// 应用地方空间线（Local Space）语义视图。
///
/// `lines` 按 `local_space_lines` 顺序保存 10 条文本：
/// `太阳 方位 123.456° 高度 -10.234° 采样 361`（方位角从真北顺时针、
/// 归一到 [0,360)，高度为地平上下 [-90,90]，采样数为该线的 points
/// 数量；默认整圈 360°、步长 1° 为 361）；`lines_text` 以 ` · ` 连接。
struct WesternLocalSpaceViewModel {
    std::vector<std::string> lines;
    std::string lines_text;
};

/// 应用 Parans（同时成角）语义视图。
///
/// `parans` 按 `parans` 领域顺序（纬度、经度、星体与角型枚举序）保存
/// 每条文本：`太阳 上升 × 月亮 中天 纬度 -12.345° 经度 67.890°`
/// （星体中文名、角型中文名、纬度/经度三位小数）；`parans_text` 以
/// ` · ` 连接。数量由领域结果决定（10 曜两两组合，默认最多 270 条）。
struct WesternParanViewModel {
    std::vector<std::string> parans;
    std::string parans_text;
};

/// 应用 Parans 纬度带与出生地筛选语义视图。
///
/// `bands` 按 `paran_latitude_bands` 顺序保存每条文本：
/// `土星 天底 × 海王星 下降 纬度 -88.544°`（星体中文名、角型中文名与
/// 纬度三位小数）；`bands_text` 以 ` · ` 连接（默认满组合 270 条）。
/// `proximities` 按 `paran_latitude_proximities` 的地点与匹配顺序保存：
/// `地点 纬度 0.000° 经度 0.000° · 土星 天底 × 海王星 下降 纬度
/// -88.544° · 距离 88.544° · 最近点 纬度 -88.544° 经度 0.000°`；
/// `proximities_text` 以 ` · ` 连接；`places` 为空时 proximities 为空。
struct WesternParanLatitudeViewModel {
    std::vector<std::string> bands;
    std::string bands_text;
    std::vector<std::string> proximities;
    std::string proximities_text;
};

/// 应用 ACG 地图投影语义视图。
///
/// `summary` 为投影与视口摘要，如
/// `等距圆柱 · 视口 经度 -180.000°–180.000° 纬度 -80.000°–80.000° · 40 条线 · 1 个地点`；
/// `lines` 按 `astrocartography` 顺序保存 40 条文本：有点线为
/// `太阳 中天 179 点 起点 (0.9901, 1.0562) 终点 (0.9901, -0.0563)`，
/// 无采样点为 `太阳 上升 无采样点`；`lines_text` 以 ` · ` 连接。
/// `locations` 按 places 顺序保存
/// `地点 纬度 0.000° 经度 0.000° 投影 (0.5000, 0.5000)`；
/// `locations_text` 以 ` · ` 连接。
struct WesternAcgMapViewModel {
    std::string summary;
    std::vector<std::string> lines;
    std::string lines_text;
    std::vector<std::string> locations;
    std::string locations_text;
};

/// 应用 ACG 本地成角时间窗语义视图。
///
/// `summary` 形如
/// `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21 11:58:51 UT1 · 容许度 1.000° · 扫描步长 0.020 天 · 39 条`；
/// `windows` 按领域顺序保存每条文本：
/// `太阳 下降 精确 2025-11-20 17:45:44 UT1 窗口 2025-11-20 17:41:29–2025-11-20 17:49:59 UT1`
/// （时刻由 `ut1_jd_from_tdb` 与 `civil_from_ut1_jd` 转为 UT1 民用时后
/// 用 `format_civil_time` 形成）；`windows_text` 以 ` · ` 连接。
struct WesternAcgTimingViewModel {
    std::string summary;
    std::vector<std::string> windows;
    std::string windows_text;
};

/// ACG 地理线交点（Crossings）语义视图（ADR-0579，纯文本不改视觉）。
struct WesternAcgCrossingsViewModel {
    std::size_t pair_count_checked = 0;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用太阳出没与 24 行星时语义视图。
///
/// `summary` 含地点、日出/日落/下一次日出/上中天（UT1）、星期与日主、
/// 当前行星时；`hours` 按 0..23 保存 24 条文本：
/// `第01时 昼 木星 2025-11-20 05:42:04–2025-11-20 06:42:40 UT1`；
/// `hours_text` 以 ` · ` 连接。星期取太阳日出时刻的 UT1 民用日期
/// （应用未接入时区/DST；领域 `planetary_hours` 可由调用方显式提供本地
/// 星期）。
struct WesternPlanetaryHoursViewModel {
    std::string summary;
    std::vector<std::string> hours;
    std::string hours_text;
};

/// 应用月相时刻语义视图。
///
/// `summary` 含 UT1 窗口与条数，如
/// `窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 4 条月相时刻`；
/// `phases` 按领域时间/相位顺序保存每条 `下弦 2025-11-12 05:28:09 UT1`
/// （月相名与 UT1 时刻）；`phases_text` 以 ` · ` 连接。
struct WesternLunarPhaseViewModel {
    std::string summary;
    std::vector<std::string> phases;
    std::string phases_text;
};

/// 应用月相照明语义视图（相位角、照亮比例、日月地心距离与盈亏）。
///
/// `elongation_deg`、`phase_angle_deg`、`illuminated_fraction`、
/// `moon_distance_km`、`sun_distance_km` 与 `waxing` 直接取自
/// `western::moon_illumination`；`summary` 如
/// `照亮 0.006 · 相位角 170.764° · 亏月或朔望`；`rows` 固定六行（视黄经差、
/// 相位角、照亮比例、月地距离、日地距离、盈亏），`rows_text` 以 ` · `
/// 连接；`盈亏` 行的值为 `盈月`（`waxing=true`）或 `亏月或朔望`
/// （`waxing=false`，含精确朔望时刻）。
struct WesternMoonIlluminationViewModel {
    double elongation_deg = 0.0;
    double phase_angle_deg = 0.0;
    double illuminated_fraction = 0.0;
    double moon_distance_km = 0.0;
    double sun_distance_km = 0.0;
    bool waxing = false;
    std::string summary;
    std::array<WesternRow, 6> rows{};
    std::string rows_text;
};

/// 应用月食语义视图（当前时刻状态与前后 180 天事件）。
///
/// 当前时刻由 `western::lunar_eclipse_state(provider, jd_tdb)` 填充：
/// `kind`、`separation_deg`、`umbral_radius_deg`、`penumbral_radius_deg`、
/// `moon_radius_deg`、`umbral_magnitude`、`penumbral_magnitude`；`rows` 固定
/// 7 行（类型、轴距、本影角半径、半影角半径、月球角半径、本影食分、半影
/// 食分），`rows_text` 以 ` · ` 连接。`summary` 如
/// `当前 无月食 · 前后 180 天 2 次月食`。`events` 为窗口
/// `[jd_tdb − 180, jd_tdb + 180]` 内 `find_lunar_eclipses` 的非 None 事件，
/// 按最大食时刻升序；每条如
/// `月全食 2025-09-07 18:12:58 UT1 · 本影食分 1.344 · 半影食分 2.326`；
/// `events_text` 以 ` · ` 连接（无事件时为空）。`contact_events` 为同窗口
/// 各事件由 `western::lunar_eclipse_contacts` 求出的接触时刻，每条以事件
/// 类型/最大食 UT1 时刻开头，后接存在的 `P1/U1/U2/U3/U4/P4` 各项完整
/// UT1 日期时间（如 `月全食 2025-09-07 18:11:49 UT1 · P1 2025-09-07
/// 15:29:31 UT1 · …`）；`contact_events_text` 以 ` · ` 连接。全部字段按传入的
/// `LunarEclipseOptions` 地影模型计算（默认 `Geometric`）。
/// `visibility_events` 仅在带地点的重载中填充：每窗口事件一条
/// `<类型> <最大食 UT1> UT1 · 最大食高度 <1位>° · 本地可见/本地不可见`
///（本地可见指 P1–P4 任一时刻月球在地平线上）；`visibility_events_text`
/// 以 ` · ` 连接；不带地点的重载留空。
struct WesternLunarEclipseViewModel {
    western::LunarEclipseKind kind =
        western::LunarEclipseKind::None;
    double separation_deg = 0.0;
    double umbral_radius_deg = 0.0;
    double penumbral_radius_deg = 0.0;
    double moon_radius_deg = 0.0;
    double umbral_magnitude = 0.0;
    double penumbral_magnitude = 0.0;
    std::string summary;
    std::array<WesternRow, 7> rows{};
    std::string rows_text;
    std::vector<std::string> events;
    std::string events_text;
    std::vector<std::string> contact_events;
    std::string contact_events_text;
    std::vector<std::string> visibility_events;
    std::string visibility_events_text;
};

/// 应用日食语义视图（当前时刻状态与前后 180 天事件）。
///
/// 当前时刻由 `western::solar_eclipse_state(provider, jd_tdb)` 填充：
/// `kind`、`separation_deg`、`sun_radius_deg`、`moon_radius_deg`、`gamma`、
/// `axis_distance_km`、`umbral_radius_km`、`penumbral_radius_km`；`rows` 固定
/// 8 行（类型、日月角距、太阳角半径、月球角半径、gamma、影轴距、本影半径、
/// 半影半径），`rows_text` 以 ` · ` 连接。`summary` 如
/// `当前 无日食 · 前后 180 天 2 次日食`。`events` 为窗口
/// `[jd_tdb − 180, jd_tdb + 180]` 内 `find_solar_eclipses` 的非 None 事件，
/// 按最大食时刻升序；每条如
/// `日全食 2024-04-08 18:17:20 UT1 · gamma 0.343 · 轴距 2188.6 km`；
/// `events_text` 以 ` · ` 连接（无事件时为空）。`local_events` 仅在带地点
/// 的重载中填充：每窗口事件一条
/// `<类型> <最大食 UT1> UT1 · 本地 <本地类型> <本地最大食 UT1> UT1 ·
/// 食分 <3位> · 遮掩率 <1位>% · 太阳高度 <1位>° · 本地可见/本地不可见`；
/// 本地无食时为 `<类型> <最大食 UT1> UT1 · 本地 无日食`；
/// `local_events_text` 以 ` · ` 连接；不带地点的重载留空。`contact_events`
/// 为窗口各事件的全局接触时刻（两个重载都填充），每条以事件类型/最大食
/// UT1 时刻开头，后接存在的 `P1/U1/U4/P4` 各项完整 UT1 日期时间（如
/// `日全食 2024-04-08 18:17:20 UT1 · P1 2024-04-08 15:42:14 UT1 · U1
/// 2024-04-08 16:38:50 UT1 · U4 2024-04-08 19:55:50 UT1 · P4 2024-04-08
/// 20:52:29 UT1`）；`contact_events_text` 以 ` · ` 连接。
struct WesternSolarEclipseViewModel {
    western::SolarEclipseKind kind =
        western::SolarEclipseKind::None;
    double separation_deg = 0.0;
    double sun_radius_deg = 0.0;
    double moon_radius_deg = 0.0;
    double gamma = 0.0;
    double axis_distance_km = 0.0;
    double umbral_radius_km = 0.0;
    double penumbral_radius_km = 0.0;
    std::string summary;
    std::array<WesternRow, 8> rows{};
    std::string rows_text;
    std::vector<std::string> events;
    std::string events_text;
    std::vector<std::string> contact_events;
    std::string contact_events_text;
    std::vector<std::string> local_events;
    std::string local_events_text;
};

/// 应用星体升落与中天语义视图。
///
/// `summary` 含地点、UT1 窗口、星体数与事件条数，如
/// `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21 11:58:51 UT1 · 10 星体 · 39 条升落中天事件`；
/// `events` 按 `kBodyOrder` 与各星体领域事件顺序保存每条
/// `太阳 落下 2025-11-20 17:49:17 UT1`（星体名、事件名与 UT1 时刻）；
/// `events_text` 以 ` · ` 连接。
struct WesternRiseSetViewModel {
    std::string summary;
    std::vector<std::string> events;
    std::string events_text;
};

/// 应用法达语义视图：目标时刻所在的法达主/子周期与主周期表。
///
/// `summary` 形如“目标 0.000 岁 · 昼生 · 主周期 太阳 0.000–10.000 岁 ·
/// 子周期 太阳 0.000–1.429 岁”（节点主周期默认无子周期时不写子周期；
/// `options.max_level` 为 3/4/5/6 时追加第三层/第四层/第五层/第六层）；
/// `periods` 为主周期表摘要（每个主周期“统治者 起–止 岁”，以 ` · ` 连接）。
struct WesternFirdariaViewModel {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double age_years = 0.0;
    bool day_chart = true;
    western::FirdariaRuler major_ruler =
        western::FirdariaRuler::Sun;
    std::optional<western::FirdariaRuler> subperiod_ruler;
    std::optional<western::FirdariaRuler>
        subsubperiod_ruler;
    std::optional<western::FirdariaRuler>
        subsubsubperiod_ruler;
    std::optional<western::FirdariaRuler>
        subsubsubsubperiod_ruler;
    std::optional<western::FirdariaRuler>
        subsubsubsubsubperiod_ruler;
    std::string summary;
    std::string periods;
};

/// 应用小限语义视图：目标时刻的年度/月度/日度/时度小限与 12 年表。
///
/// `summary` 形如
/// `目标 0.000 岁 · 年度 第1宫 白羊 火星 · 月度 第1宫 白羊 火星 · 日度 第1宫 白羊 火星 · 时度 第1宫 白羊 火星`；
/// `years` 为 12 个年度小限的摘要，形如
/// `第1年 第1宫 白羊 火星 0.000–1.000 岁 · … · 第12年 第12宫 双鱼 木星 11.000–12.000 岁`
/// （宫序、星座与守护星取自 `profection_at`，年龄区间按 `year_days`）。
struct WesternProfectionViewModel {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double age_years = 0.0;
    double year_days = 365.2422;
    std::uint64_t completed_years = 0;
    std::uint8_t month_index = 0;
    std::uint8_t day_index = 0;
    std::uint8_t hour_index = 0;
    western::ZodiacSign origin_sign =
        western::ZodiacSign::Aries;
    western::ProfectionPeriod year{};
    western::ProfectionPeriod month{};
    western::ProfectionPeriod day{};
    western::ProfectionPeriod hour{};
    bool converse = false;
    bool thirteen_division = false;
    std::string summary;
    std::string years;
};

/// 应用中世纪连续度数小限语义视图。
///
/// `summary` 形如
/// `目标 0.000 岁 · 推进 天蝎 28°55′（0.000°） · 年主 天蝎 火星`
/// （推进为连续推进黄经的星座度数文本，括号内为累计位移 30 × 年龄，
/// 逆向为负；年主为完成整年处整宫星座及其传统守护星）。
struct WesternMedievalProfectionViewModel {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double year_days = 365.2422;
    double age_years = 0.0;
    std::uint64_t completed_years = 0;
    double origin_longitude_deg = 0.0;
    western::ZodiacPosition origin_zodiac{};
    bool converse = false;
    double shift_deg = 0.0;
    double progressed_longitude_deg = 0.0;
    western::ZodiacPosition progressed_zodiac{};
    western::ZodiacSign year_sign =
        western::ZodiacSign::Aries;
    western::ProfectionRuler year_ruler =
        western::ProfectionRuler::Sun;
    std::string summary;
};

/// 应用中世纪小限整盘旋转点语义视图。
///
/// `summary` 含点数、目标年龄与累计位移，如 `小限旋转点 12 点 · 目标
/// 0.000 岁 · 位移 0.000°`；`points` 按 `ChartPoint` 枚举序（十曜与
/// `ChartPoint` 同序，随后上升、中天）保存每条 `太阳 本命 238.922°
/// 推进 238.922°`（锚点、本命与推进黄经，均三位小数）；`points_text`
/// 以 ` · ` 连接。
struct WesternMedievalProfectionPointsViewModel {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double age_years = 0.0;
    double shift_deg = 0.0;
    std::string summary;
    std::vector<std::string> points;
    std::string points_text;
};

/// 应用中世纪小限上升/中天精确相位搜索语义视图。
///
/// `summary` 含条数与年龄范围，如 `小限角点相位 135 条 · 年龄
/// 0.000–100.000 岁`（无条目时为 `小限角点相位 0 条`）；`entries` 按
/// 领域顺序（年龄升序、再按目标点与相位枚举序）保存每条 `年龄 0.000
/// 岁 上升 合相 推进 148.079°`（年龄与推进黄经三位小数）；`entries_text`
/// 以 ` · ` 连接。
struct WesternMedievalProfectionAngleAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用中世纪小限行星目标精确相位搜索语义视图。
///
/// `summary` 含条数与年龄范围，如 `小限行星相位 467 条 · 年龄
/// 0.028–99.904 岁`（无条目时为 `小限行星相位 0 条`）；`entries` 按
/// 领域顺序（年龄升序、再按星体与相位枚举序）保存每条 `年龄 0.028 岁
/// 太阳 刑相 推进 148.922°`（年龄与推进黄经三位小数）；`entries_text`
/// 以 ` · ` 连接。
struct WesternMedievalProfectionAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用中世纪小限福点/精神点精确相位搜索语义视图。
///
/// `summary` 含条数与年龄范围，如 `小限福点相位 134 条 · 年龄
/// 0.259–99.741 岁`（无条目时为 `小限福点相位 0 条`）；`entries` 按
/// 领域顺序（年龄升序、再按点与相位枚举序）保存每条 `年龄 0.259 岁
/// 精神点 合相 推进 155.858°`（福点/精神点、相位名、年龄与推进黄经，
/// 均三位小数）；`entries_text` 以 ` · ` 连接。
struct WesternMedievalProfectionLotAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用中世纪小限七赫尔墨斯点精确相位搜索语义视图。
///
/// `summary` 含条数与年龄范围，如 `小限赫尔墨斯点相位 467 条 · 年龄
/// 0.239–99.741 岁`（无条目时为 `小限赫尔墨斯点相位 0 条`）；`entries`
/// 按领域顺序（年龄升序、再按点与相位枚举序）保存每条 `年龄 0.239 岁
/// 必然点 刑相 推进 155.264°`（七赫尔墨斯点、相位名、年龄与推进黄经，
/// 均三位小数）；`entries_text` 以 ` · ` 连接。
struct WesternMedievalProfectionHermeticLotAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用龙首盘（draconic chart）语义视图。
///
/// `summary` 含节点取法、北交点黄经与锚点数，如 `龙首盘 · 真交点 ·
/// 北交点 345.270° · 12 锚点`；`entries` 按 `ChartPoint` 枚举序（十曜、
/// 上升与中天）保存每条 `太阳 本命 238.922° 龙首 253.652°`（本命与龙首
/// 黄经三位小数）；`entries_text` 以 ` · ` 连接。
struct WesternDraconicChartViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用恒星黄道（ayanamsa）语义视图。
///
/// 以本命盘与显式 `AyanamsaSystem`/`AyanamsaKind` 调用
/// `sidereal_chart(chart, system, kind)`；`system` 为 Fagan/Bradley 或
/// Lahiri，`kind` 为平或真；`ayanamsa_deg` 与
/// `ayanamsa_speed_deg_per_day` 保留领域结果；`summary` 如 `恒星黄道 ·
/// Fagan/Bradley · 平 · 黄经偏移 24.123° · 12 锚点`；`entries` 按
/// `ChartPoint` 枚举序（十曜、上升、中天）保存每条 `太阳 本命 238.922°
/// 恒星 214.799°`（本命热带黄经与恒星黄经三位小数）；`entries_text`
/// 以 ` · ` 连接。失败时返回带 `sidereal chart view` 上下文的错误；不
/// 调用星历、不修改 `Chart`、不改变界面视觉或既有视图字段；不含页面、
/// 盘种或 `ChartOptions::sidereal` 的应用输入。
struct WesternSiderealChartViewModel {
    qizheng::AyanamsaSystem system =
        qizheng::AyanamsaSystem::FaganBradley;
    qizheng::AyanamsaKind kind =
        qizheng::AyanamsaKind::True;
    double ayanamsa_deg = 0.0;
    double ayanamsa_speed_deg_per_day = 0.0;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 Spica 定义动态 ayanamsa 的恒星黄道盘语义视图。
///
/// `ayanamsa_deg` 为 `chart.request.jd_tdb` 处的 Spica ayanamsa
/// （`normalize(Spica 视黄经 − 180°)`），`ayanamsa_speed_deg_per_day` 取其
/// TDB ±0.5 天中心差分；`summary` 形如
/// `恒星黄道 · Spica 定义 · 黄经偏移 23.852° · 12 锚点`；`entries` 按
/// `ChartPoint` 顺序保存每条 `太阳 本命 238.922° 恒星 215.070°`；
/// `entries_text` 以 ` · ` 连接。
struct WesternSpicaSiderealChartViewModel {
    double ayanamsa_deg = 0.0;
    double ayanamsa_speed_deg_per_day = 0.0;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用通用恒星定义动态 ayanamsa 的恒星黄道盘语义视图。
///
/// `star`/`sidereal_longitude_deg` 回显定义；`ayanamsa_deg` 为
/// `chart.request.jd_tdb` 处的值，`ayanamsa_speed_deg_per_day` 取 TDB ±0.5
/// 天中心差分；`summary` 形如
/// `恒星黄道 · Regulus 定义 150.000° · 黄经偏移 12.345° · 12 锚点`；
/// `entries` 按 `ChartPoint` 顺序保存每条 `太阳 本命 238.922° 恒星
/// 215.070°`；`entries_text` 以 ` · ` 连接。
struct WesternStarDefinedSiderealChartViewModel {
    western::FixedStar star = western::FixedStar::Spica;
    double sidereal_longitude_deg = 0.0;
    double ayanamsa_deg = 0.0;
    double ayanamsa_speed_deg_per_day = 0.0;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用命名动态 ayanamsa 恒星黄道盘语义视图。
///
/// `ayanamsa` 回显 `NamedDynamicAyanamsa`；`ayanamsa_deg` 为
/// `chart.request.jd_tdb` 处的值，`ayanamsa_speed_deg_per_day` 取 TDB ±0.5
/// 天中心差分；`summary` 形如 `恒星黄道 · <名称> 定义 · 黄经偏移 N.NNN° ·
/// 12 锚点`（名称取自 `named_dynamic_ayanamsa_name`）；`entries` 按
/// `ChartPoint` 顺序保存 `锚点 本命 X° 恒星 Y°`；`entries_text` 以 ` · `
/// 连接；失败返回带 `named dynamic sidereal chart view` 上下文的错误。
/// 只读、不修改 `Chart`、不改变既有 Spica/通用星定义/system-kind 视图；
/// 主程序在启动参数 `--dynamic-ayanamsa` 启用时在本命视图初始与每次重建
/// 后构建并写入 `WesternViewModel::named_dynamic_sidereal_chart`（失败打印
/// `命名动态 ayanamsa 视图失败` 并留空），只供只读 LAP 语义状态与测试
/// 使用；不改变页面、盘种、布局、绘制或截图。
struct WesternNamedDynamicSiderealChartViewModel {
    western::NamedDynamicAyanamsa ayanamsa =
        western::NamedDynamicAyanamsa::TrueCitra;
    double ayanamsa_deg = 0.0;
    double ayanamsa_speed_deg_per_day = 0.0;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用自定义 ayanamsa 锚点的恒星黄道盘语义视图。
///
/// `anchor`/`kind` 回显所用定义；`ayanamsa_deg` 为 `chart.request.jd_tt`
/// 处的值，`ayanamsa_speed_deg_per_day` 取 TT ±0.5 天中心差分；`summary`
/// 形如 `恒星黄道 · 自定义锚点 JD 2451545.000 23.850° · 真 · 黄经偏移
/// 24.199° · 12 锚点`；`entries` 按 `ChartPoint` 顺序保存每条 `太阳 本命
/// 238.922° 恒星 215.070°`；`entries_text` 以 ` · ` 连接。
struct WesternAnchoredSiderealChartViewModel {
    qizheng::AyanamsaAnchor anchor{};
    qizheng::AyanamsaKind kind = qizheng::AyanamsaKind::True;
    double ayanamsa_deg = 0.0;
    double ayanamsa_speed_deg_per_day = 0.0;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用泛音盘（harmonic chart）语义视图。
///
/// `summary` 含谐波数、锚点数与相位数，如 `泛音盘 H5 · 12 锚点 · 0 相位`；
/// `entries` 按 `ChartPoint` 枚举序（十曜、上升与中天）保存每条 `太阳
/// 本命 238.922° 泛音 114.610°`（本命与谐波后黄经三位小数）；
/// `entries_text` 以 ` · ` 连接；`aspects` 按领域顺序（`first < second`
/// 的锚点对序、每对最多一条）保存每条 `太阳 合相 月亮 分离 7.722°
/// 容许 0.278°`；`aspects_text` 以 ` · ` 连接。
struct WesternHarmonicChartViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
    std::vector<std::string> aspects;
    std::string aspects_text;
};

/// 应用中点表（midpoint table）语义视图。
///
/// `summary` 含中点对数与锚点数，如 `中点表 66 对 · 12 锚点`；`entries`
/// 按领域顺序（`first < second` 的 `MidpointAnchor` 枚举序，十曜、上升与
/// 中天共 66 对）保存每条 `太阳/月亮 直接 114.812° 巨蟹 24°48′ 4宫 对点
/// 294.812° 摩羯 24°48′ 10宫`（直接短弧中点与 180° 对点的黄经、星座度分
/// 与落宫）；`entries_text` 以 ` · ` 连接。
struct WesternMidpointViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用中点相位（第三锚点对 66 个独立中点）语义视图。
///
/// `summary` 含相位条数与容许度，如 `中点相位 0 条 · 容许 1.500°`；
/// `entries` 按领域顺序（中点锚点对、触发锚点、direct 后 opposite）保存
/// 每条 `太阳/月亮 刑相 水星 直接 中点 120.000° 分离 90.000° 容许
/// 1.000°`（组成锚点、相位名、触发锚点、极点标记、中点黄经、分离角与
/// 容许度三位小数）；`entries_text` 以 ` · ` 连接。
struct WesternMidpointAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用扩展中点表（含七赫尔墨斯点）语义视图。
///
/// `summary` 含对数与锚点数，如 `扩展中点表 171 对 · 19 锚点`；`entries`
/// 按领域顺序（`first < second` 的 `ExtendedMidpointAnchor` 枚举序，
/// 十曜、上升、中天与七赫尔墨斯点共 171 对）保存每条 `太阳/月亮 直接
/// 242.811° 射手 2°48′ 4宫 对点 62.811° 双子 2°48′ 10宫`（直接短弧
/// 中点与 180° 对点的黄经、星座度分与落宫）；`entries_text` 以 ` · `
/// 连接。
struct WesternExtendedMidpointViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用扩展中点相位（第三扩展锚点对 171 个扩展中点）语义视图。
///
/// `summary` 含相位条数与容许度，如 `扩展中点相位 0 条 · 容许 1.500°`；
/// `entries` 按领域顺序（扩展中点锚点对、触发锚点、direct 后 opposite）
/// 保存每条 `太阳/月亮 刑相 福点 直接 中点 120.000° 分离 90.000° 容许
/// 1.000°`（组成锚点、相位名、触发锚点、极点标记、中点黄经、分离角与
/// 容许度三位小数）；`entries_text` 以 ` · ` 连接。
struct WesternExtendedMidpointAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用“中点与中点相位”（两个不同中点之间的五主相位）语义视图。
///
/// `summary` 含相位条数与容许度，如 `中点间相位 0 条 · 容许 1.500°`；
/// `entries` 按领域顺序（第一个中点对、第二个中点对、direct 后
/// opposite）保存每条 `太阳/月亮 刑相 水星/金星 直接 中点
/// 120.000°/240.000° 分离 90.000° 容许 1.000°`（两个中点的组成锚点、
/// 相位名、极点标记、两中点黄经、间隔角与容许度三位小数）；`entries_text`
/// 以 ` · ` 连接。
struct WesternMidpointToMidpointAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用“扩展中点与中点相位”（两个不同扩展中点之间的五主相位）语义视图。
///
/// `summary` 含相位条数与容许度，如 `扩展中点间相位 0 条 · 容许 1.500°`；
/// `entries` 按领域顺序（第一个扩展中点对、第二个扩展中点对、direct 后
/// opposite）保存每条 `太阳/月亮 刑相 水星/金星 直接 中点
/// 120.000°/240.000° 分离 90.000° 容许 1.000°`（两个扩展中点的组成锚点、
/// 相位名、极点标记、两中点黄经、间隔角与容许度三位小数）；`entries_text`
/// 以 ` · ` 连接。
struct WesternExtendedMidpointToMidpointAspectViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 应用 90°盘与中点树语义视图。
///
/// `summary` 含锚点数、接触数、中点树图像数与容许度，如 `90°盘 12 锚点 ·
/// 0 接触 · 0 图像 · 容许 1.000°`；`entries` 按 `ChartPoint` 枚举序保存
/// 每条 `太阳 黄经 238.922° 盘位 58.922°`（黄经与对 90°取模后的盘位三位
/// 小数）；`contacts` 按领域顺序保存每条 `太阳 刑相 月亮 分离 90.273°
/// 容许 0.273°`；`midpoint_tree` 按焦点与中点对顺序保存每条 `太阳
/// 月亮/水星 合相 中点 120.000° 盘位 30.000° 分离 1.000° 容许 0.000°`；
/// 三组文本各自以 ` · ` 连接。
struct WesternDial90ViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
    std::vector<std::string> contacts;
    std::string contacts_text;
    std::vector<std::string> midpoint_tree;
    std::string midpoint_tree_text;
};

/// 应用 45°/22.5° 折叠盘与中点树语义视图。
///
/// `summary` 含盘面模数/名称、锚点数、接触数、中点树图像数与容许度，
/// 如 `45°折叠盘 12 锚点 · 0 接触 · 0 图像 · 容许 1.000°`（22.5°盘为
/// `22.5°折叠盘`）；`entries` 按 `ChartPoint` 枚举序保存每条 `太阳 黄经
/// 238.922° 盘位 13.922°`（黄经与对盘面模数取模后的盘位三位小数）；
/// `contacts` 保存每条 `太阳 月亮 精确 90.000° 分离 90.273° 容许
/// 0.273°`（数值精确角，不使用相位名）；`midpoint_tree` 保存每条
/// `太阳 月亮/水星 精确 90.000° 中点 120.000° 盘位 30.000° 分离
/// 1.000° 容许 0.000°`；三组文本各自以 ` · ` 连接。
struct WesternFoldedDialViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
    std::vector<std::string> contacts;
    std::string contacts_text;
    std::vector<std::string> midpoint_tree;
    std::string midpoint_tree_text;
};

/// 应用扩展 90°盘与中点树（19 个扩展锚点）语义视图。
///
/// `summary` 含锚点数、接触数、中点树图像数与容许度，如 `扩展 90°盘 19
/// 锚点 · 0 接触 · 0 图像 · 容许 1.000°`；`entries` 按
/// `ExtendedMidpointAnchor` 枚举序保存每条 `太阳 黄经 238.922° 盘位
/// 58.922°`；`contacts` 保存每条 `太阳 冲相 天王星 分离 179.455° 容许
/// 0.545°`；`midpoint_tree` 按焦点与中点对顺序保存每条 `太阳 水星/天王星
/// 刑相 中点 148.476° 盘位 58.476° 分离 90.446° 容许 0.446°`；三组文本
/// 各自以 ` · ` 连接。
struct WesternExtendedDial90ViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
    std::vector<std::string> contacts;
    std::string contacts_text;
    std::vector<std::string> midpoint_tree;
    std::string midpoint_tree_text;
};

/// 应用扩展 45°/22.5° 折叠盘与中点树（19 个扩展锚点）语义视图。
///
/// `summary` 含盘名、锚点数、接触数、中点树图像数与容许度，如
/// `扩展 45°折叠盘 19 锚点 · 0 接触 · 0 图像 · 容许 1.000°`（22.5°盘为
/// `扩展 22.5°折叠盘`）；`entries` 按 `ExtendedMidpointAnchor` 枚举序
/// 保存每条 `太阳 黄经 238.922° 盘位 13.922°`；`contacts` 保存每条
/// `太阳 天王星 精确 180.000° 分离 179.455° 容许 0.545°`（数值精确角）；
/// `midpoint_tree` 保存每条 `太阳 水星/天王星 精确 90.000° 中点
/// 148.476° 盘位 13.476° 分离 90.446° 容许 0.446°`；三组文本各自以
/// ` · ` 连接。
struct WesternExtendedFoldedDialViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
    std::vector<std::string> contacts;
    std::string contacts_text;
    std::vector<std::string> midpoint_tree;
    std::string midpoint_tree_text;
};

/// 应用黄道释放语义视图中的一级周期（从 L1 到最深命中层）。
struct WesternZodiacalReleasingLevel {
    std::uint8_t level = 1;
    western::ZodiacSign sign =
        western::ZodiacSign::Aries;
    western::ClassicalRuler ruler =
        western::ClassicalRuler::Sun;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    bool is_loosing_of_the_bond = false;
    bool is_angular = false;
    bool is_peak = false;
    bool is_major = false;
    bool is_moderate = false;
    bool is_minor = false;
};

/// 应用黄道释放语义视图：目标时刻命中的 L1..L4 周期与 12 个 L1 表。
///
/// 起运默认福点（可选精神点），起运时刻取本命时刻；`summary` 形如
/// `目标 0.000 年 · 起运 福点 双鱼 · L1 双鱼 木星 0.000–12.000 年 · L2 双鱼 木星 0.000–1.000 年`
/// （“年”为 `year_days` 天，默认 360 天；标记按 `（主峰）（峰值）（中峰）
/// （次峰）（角宫）（LB）` 取对应字段）；`periods` 为前 12 个 L1 主周期
/// （一完整 211 年循环），如
/// `双鱼 木星 0.000–12.000 年（主峰） · 白羊 火星 12.000–27.000 年 · …`。
struct WesternZodiacalReleasingViewModel {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double year_days = 360.0;
    western::LotKind lot = western::LotKind::Fortune;
    western::ZodiacSign start_sign =
        western::ZodiacSign::Aries;
    std::vector<WesternZodiacalReleasingLevel> current;
    std::string summary;
    std::string periods;
};

/// 应用希腊十年语义视图中的一级周期（从 L1 到最深命中层）。
struct WesternDecennialsLevel {
    std::uint8_t level = 1;
    western::ClassicalRuler ruler =
        western::ClassicalRuler::Sun;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
};

/// 应用希腊十年语义视图：目标时刻命中的 L1..L4 与 7 个 L1 主周期表。
///
/// `summary` 形如
/// `目标 0.000 年 · 昼生 · 起运 太阳（宗派光体） · L1 太阳 0.000–10.750 年 · L2 水星 0.000–1.583 年`
/// （“年”为 `year_days` 天，默认 360 天）；`periods` 为 7 个 L1 主周期
/// （一完整 903 个月 = 75.25 年循环），如
/// `太阳 0.000–10.750 年 · 月亮 10.750–21.500 年 · …`。
struct WesternDecennialsViewModel {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double year_days = 360.0;
    bool day_chart = false;
    western::ClassicalRuler first_ruler =
        western::ClassicalRuler::Sun;
    western::DecennialsStartRule start_rule =
        western::DecennialsStartRule::SectLight;
    bool sect_light_afflicted = false;
    western::DecennialsSubdivision subdivision =
        western::DecennialsSubdivision::Proportional;
    std::vector<WesternDecennialsLevel> current;
    std::string summary;
    std::string periods;
};

/// 西洋本命盘整页的视图数据，不依赖 libliui。
struct WesternViewModel {
    WesternViewModel() = delete;
    explicit WesternViewModel(western::Chart chart_value);

    western::Chart chart;
    std::string title;
    std::string subtitle;
    std::string location_subtitle;
    std::string footer;
    std::string ascendant;
    std::string midheaven;
    std::string house_system;
    /// 主盘福点（Part of Fortune）；计算失败时 fortune_available 为 false。
    bool fortune_available = false;
    double fortune_longitude_deg = 0.0;
    std::string fortune;
    /// 流年页流年自身福点；其他页面为 false/空。
    bool transit_own_fortune_available = false;
    double transit_own_fortune_longitude_deg = 0.0;
    std::string transit_own_fortune;
    /// 关系盘第二盘福点；其他页面为 false/空。
    bool relationship_partner_fortune_available = false;
    double relationship_partner_fortune_longitude_deg = 0.0;
    std::string relationship_partner_fortune;
    /// 推运页本命盘福点；其他页面为 false/空。
    bool progression_natal_fortune_available = false;
    double progression_natal_fortune_longitude_deg = 0.0;
    std::string progression_natal_fortune;
    std::array<WesternBodyRow, western::kBodyCount> bodies{};
    std::array<WesternRow, western::kHouseCount> houses{};
    std::vector<WesternAspectRow> aspects;
    /// 返照盘的本命/返照/目标/相差信息；进入本命盘时为空。
    std::vector<WesternRow> return_rows;
    /// 流年叠盘；进入其他盘种时为空。
    std::optional<western::TransitChart> transit;
    /// 流年十曜表（宫位为本命宫位）；进入其他盘种时为空。
    std::array<WesternBodyRow, western::kBodyCount> transit_bodies{};
    /// 流年→本命主要相位表；进入其他盘种时为空。
    std::vector<WesternAspectRow> transit_aspects;
    /// 流年盘的本命/流年/流年上升/流年中天/留空说明信息；进入其他盘种时为空。
    std::vector<WesternRow> transit_rows;
    /// 流年时刻自身上升/中天文本；进入其他盘种时为空。
    std::string transit_own_ascendant;
    std::string transit_own_midheaven;
    /// 流年时刻自身十二宫宫头文本；进入其他盘种时为空行。
    std::array<WesternRow, western::kHouseCount> transit_own_houses{};
    /// 流年十曜自身宫位（按 kBodyOrder）；进入其他盘种为零。
    std::array<std::uint8_t, western::kBodyCount>
        transit_own_body_houses{};
    /// 流年星体之间的主要相位表；进入其他盘种时为空。
    std::vector<WesternAspectRow> transit_own_aspects;
    /// 推运盘的本命/目标/推运/年龄信息；进入其他盘种时为空。
    std::vector<WesternRow> progression_rows;
    /// 推运盘内圈的本命十曜；进入其他盘种时为空行。
    std::array<WesternBodyRow, western::kBodyCount>
        progression_natal_bodies{};
    /// 推运→本命跨盘主要相位表；进入其他盘种时为空。
    std::vector<WesternAspectRow> progression_cross_aspects;
    /// 推运→本命跨盘相位连线；进入其他盘种时为空。
    std::vector<WesternProgressedLine> progression_lines;
    /// 组合盘的第一盘/第二盘时间与地点信息；进入其他盘种时为空。
    std::vector<WesternRow> composite_rows;
    /// 戴维森盘的第一盘/第二盘时间、地点与中点说明；进入其他盘种时为空。
    std::vector<WesternRow> davison_rows;
    /// 重置盘的本命/重置地点、上升/中天对照与说明；进入其他盘种时为空。
    std::vector<WesternRow> relocation_rows;
    /// 组合盘是否采用参考地点宫头法；进入其他盘种为 false。
    bool composite_reference_place = false;
    /// 参考地点文本（如“22.32°,114.17°”）；中点宫头法为空。
    std::string composite_reference_location_text;
    /// 关系盘的第一盘/第二盘时间、地点与说明；进入其他盘种时为空。
    std::vector<WesternRow> relationship_rows;
    /// 关系盘第二盘十曜（外圈与互落宫位表）；进入其他盘种时为空。
    std::array<WesternBodyRow, western::kBodyCount> relationship_bodies{};
    /// 关系盘双方星曜互落对方宫位表；进入其他盘种时为空。
    std::vector<WesternRelationshipBodyRow> relationship_table;
    /// 关系盘跨盘主要相位表；进入其他盘种时为空。
    std::vector<WesternAspectRow> relationship_aspects;
    /// 关系盘跨盘相位连线；进入其他盘种时为空。
    std::vector<WesternRelationshipLine> relationship_lines;
    /// 当前关系盘相位筛选的显示文本（如“合冲刑 · 日”）；未筛选时为空。
    std::string relationship_filter_label;
    /// 关系盘第二盘上升/中天与十二宫宫头文本；进入其他盘种为空。
    std::string relationship_partner_ascendant;
    std::string relationship_partner_midheaven;
    std::array<WesternRow, western::kHouseCount>
        relationship_partner_houses{};
    /// 关系盘第二盘十二宫宫头的数值黄经（供圆盘叠加细线）；其他盘种为零。
    std::array<double, western::kHouseCount>
        relationship_partner_cusps_deg{};
    /// 太阳弧角方向的本命/目标/推进/年龄/太阳弧信息；进入其他盘种为空。
    std::vector<WesternRow> solar_arc_rows;
    /// 太阳弧方向十曜（外圈与右侧表）；进入其他盘种时为空行。
    std::array<WesternBodyRow, western::kBodyCount> solar_arc_bodies{};
    /// 太阳弧方向→本命相位表；进入其他盘种时为空。
    std::vector<WesternAspectRow> solar_arc_aspects;
    /// 太阳弧方向→本命相位连线；进入其他盘种时为空。
    std::vector<WesternSolarArcLine> solar_arc_lines;
    /// 太阳弧（度，[0,360)）；进入其他盘种为零。
    double solar_arc_deg = 0.0;
    /// 主限方向族语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternPrimaryDirectionsViewModel> primary_directions;
    /// Regiomontanus 极球法星体间主限语义汇总；仅本命视图由主程序填充，
    /// 其他盘种或失败时为空。
    std::optional<WesternRegiomontanusDirectionsViewModel>
        regiomontanus_directions;
    /// Regiomontanus 极球法十曜至十二宫头主限语义汇总；仅本命视图由
    /// 主程序填充，其他盘种或失败时为空。
    std::optional<WesternRegiomontanusCuspDirectionsViewModel>
        regiomontanus_cusp_directions;
    /// Regiomontanus 极球法十曜至六月球虚点主限语义汇总；仅本命视图由
    /// 主程序填充，其他盘种或失败时为空。
    std::optional<WesternRegiomontanusLunarPointDirectionsViewModel>
        regiomontanus_lunar_point_directions;
    /// Regiomontanus 极球法十曜至十曜映点与对映点主限语义汇总；仅本命
    /// 视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternRegiomontanusAntiscionDirectionsViewModel>
        regiomontanus_antiscion_directions;
    /// Regiomontanus 极球法十曜至十二宫头映点与对映点主限语义汇总；仅本命
    /// 视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternRegiomontanusHouseCuspAntiscionDirectionsViewModel>
        regiomontanus_house_cusp_antiscion_directions;
    /// Regiomontanus 极球法十曜至七赫尔墨斯点主限语义汇总；仅本命视图由
    /// 主程序填充，其他盘种或失败时为空。
    std::optional<WesternRegiomontanusLotDirectionsViewModel>
        regiomontanus_lot_directions;
    /// Regiomontanus 极球法十曜至四辅助点主限语义汇总；仅本命视图由
    /// 主程序填充，其他盘种或失败时为空。
    std::optional<WesternRegiomontanusAuxiliaryPointDirectionsViewModel>
        regiomontanus_auxiliary_point_directions;
    /// Regiomontanus 极球法十曜至本命中点主限语义汇总；仅本命视图由主
    /// 程序填充，其他盘种或失败时为空。
    std::optional<WesternRegiomontanusMidpointDirectionsViewModel>
        regiomontanus_midpoint_directions;
    /// Regiomontanus 极球法十曜至扩展中点主限语义汇总；仅本命视图由主
    /// 程序填充，其他盘种或失败时为空。
    std::optional<WesternRegiomontanusExtendedMidpointDirectionsViewModel>
        regiomontanus_extended_midpoint_directions;
    /// Regiomontanus 极球法十曜至固定恒星主限语义汇总；仅本命视图由
    /// 主程序填充，其他盘种或失败时为空。
    std::optional<WesternRegiomontanusFixedStarDirectionsViewModel>
        regiomontanus_fixed_star_directions;
    std::optional<WesternMeridianFixedStarDirectionsViewModel>
        meridian_fixed_star_directions;
    std::optional<WesternTopocentricFixedStarDirectionsViewModel>
        topocentric_fixed_star_directions;
    std::optional<WesternKochFixedStarDirectionsViewModel>
        koch_fixed_star_directions;
    /// Regiomontanus 极球法固定恒星至七赫尔墨斯点主限语义汇总；仅本命
    /// 视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternRegiomontanusFixedStarLotDirectionsViewModel>
        regiomontanus_fixed_star_lot_directions;
    /// Regiomontanus 极球法固定恒星至四辅助点主限语义汇总；仅本命视图
    /// 由主程序填充，其他盘种或失败时为空。
    std::optional<
        WesternRegiomontanusFixedStarAuxiliaryPointDirectionsViewModel>
        regiomontanus_fixed_star_auxiliary_point_directions;
    /// Meridian 子午法星体间主限语义汇总；仅本命视图由主程序填充。
    std::optional<WesternMeridianDirectionsViewModel>
        meridian_directions;
    /// Topocentric 可变斜升圈法星体间主限语义汇总；仅本命视图由主程序填充。
    std::optional<WesternTopocentricDirectionsViewModel>
        topocentric_directions;
    /// Koch 斜升/斜降圈法星体间主限语义汇总；仅本命视图由主程序填充。
    std::optional<WesternKochDirectionsViewModel> koch_directions;
    /// 真太阳弧时间键主限语义汇总；仅本命视图由主程序填充。
    std::optional<WesternTrueSolarArcDirectionsViewModel>
        true_solar_arc_directions;
    /// 水星入座与留事件语义视图（400 天窗口）；仅本命视图填充。
    std::optional<WesternPlanetaryMotionEventsViewModel>
        mercury_motion_events;
    /// 界限分布语义视图；仅本命视图由主程序填充。
    std::optional<WesternTermDistributionViewModel> term_distribution;
    /// 界限绕行语义视图；仅本命视图由主程序填充。
    std::optional<WesternCircumambulationsViewModel> circumambulations;
    std::optional<WesternMeridianCuspDirectionsViewModel>
        meridian_cusp_directions;
    std::optional<WesternTopocentricCuspDirectionsViewModel>
        topocentric_cusp_directions;
    std::optional<WesternKochCuspDirectionsViewModel>
        koch_cusp_directions;
    /// 三体系十曜至七赫尔墨斯点主限语义视图（ADR-0563）；仅本命视图填充。
    std::optional<WesternMeridianLotDirectionsViewModel>
        meridian_lot_directions;
    std::optional<WesternTopocentricLotDirectionsViewModel>
        topocentric_lot_directions;
    std::optional<WesternKochLotDirectionsViewModel>
        koch_lot_directions;
    /// 三体系十曜至四辅助点主限语义视图（ADR-0564）；仅本命视图填充。
    std::optional<WesternMeridianAuxiliaryPointDirectionsViewModel>
        meridian_auxiliary_point_directions;
    std::optional<WesternTopocentricAuxiliaryPointDirectionsViewModel>
        topocentric_auxiliary_point_directions;
    std::optional<WesternKochAuxiliaryPointDirectionsViewModel>
        koch_auxiliary_point_directions;
    std::optional<WesternMeridianAntiscionDirectionsViewModel>
        meridian_antiscion_directions;
    std::optional<WesternTopocentricAntiscionDirectionsViewModel>
        topocentric_antiscion_directions;
    std::optional<WesternKochAntiscionDirectionsViewModel>
        koch_antiscion_directions;
    std::optional<WesternMeridianMidpointDirectionsViewModel>
        meridian_midpoint_directions;
    std::optional<WesternTopocentricMidpointDirectionsViewModel>
        topocentric_midpoint_directions;
    std::optional<WesternKochMidpointDirectionsViewModel>
        koch_midpoint_directions;
    std::optional<WesternMeridianHouseCuspAntiscionDirectionsViewModel>
        meridian_house_cusp_antiscion_directions;
    std::optional<WesternTopocentricHouseCuspAntiscionDirectionsViewModel>
        topocentric_house_cusp_antiscion_directions;
    std::optional<WesternKochHouseCuspAntiscionDirectionsViewModel>
        koch_house_cusp_antiscion_directions;
    std::optional<WesternMeridianExtendedMidpointDirectionsViewModel>
        meridian_extended_midpoint_directions;
    std::optional<WesternTopocentricExtendedMidpointDirectionsViewModel>
        topocentric_extended_midpoint_directions;
    std::optional<WesternKochExtendedMidpointDirectionsViewModel>
        koch_extended_midpoint_directions;
    std::optional<WesternMeridianLunarPointDirectionsViewModel>
        meridian_lunar_point_directions;
    std::optional<WesternTopocentricLunarPointDirectionsViewModel>
        topocentric_lunar_point_directions;
    std::optional<WesternKochLunarPointDirectionsViewModel>
        koch_lunar_point_directions;
    /// 相位格局语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternAspectPatternViewModel> aspect_patterns;
    /// 宫头参与（22 点）相位格局的语义汇总；仅本命视图由主程序填充，
    /// 其他盘种或失败时为空。
    std::optional<WesternAspectPatternViewModel>
        house_cusp_aspect_patterns;
    /// 七赫尔墨斯点参与（17 点）相位格局的语义汇总；仅本命视图由主程序
    /// 填充，其他盘种或失败时为空。
    std::optional<WesternAspectPatternViewModel>
        hermetic_lot_aspect_patterns;
    /// 四辅助点参与（14 点）相位格局的语义汇总；仅本命视图由主程序填充，
    /// 其他盘种或失败时为空。
    std::optional<WesternAspectPatternViewModel>
        auxiliary_point_aspect_patterns;
    /// ACG 语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternAcgViewModel> acg;
    /// 高奎林 36 扇区语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternGauquelinViewModel> gauquelin;
    /// 交点与平/真莉莉丝语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternLunarPointViewModel> lunar_points;
    /// 辅助点语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    /// 七赫尔墨斯点语义汇总；仅本命视图由主程序填充，其他盘种或失败时
    /// 为空。
    std::optional<WesternHermeticLotViewModel> hermetic_lots;
    /// 自定义阿拉伯点（应用固定福点公式）语义汇总；仅本命视图由主程序
    /// 填充，其他盘种或失败时为空。
    std::optional<WesternCustomLotViewModel> custom_lot;
    /// 固定传统阿拉伯点（28 项）语义汇总；仅本命视图由主程序填充。
    std::optional<WesternTraditionalLotsViewModel> traditional_lots;
    std::optional<WesternAuxiliaryPointViewModel> auxiliary_points;
    /// 固定恒星视位置语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarViewModel> fixed_stars;
    /// 固定恒星黄经相位语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarAspectViewModel> fixed_star_aspects;
    /// 固定恒星与锚点赤纬平行/反平行语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarDeclinationAspectViewModel>
        fixed_star_declination_aspects;
    /// 固定恒星与锚点黄纬平行/反平行语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarLatitudeAspectViewModel>
        fixed_star_latitude_aspects;
    /// 固定恒星之间赤纬平行/反平行语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarPairDeclinationAspectViewModel>
        fixed_star_pair_declination_aspects;
    /// 固定恒星之间黄纬平行/反平行语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarPairLatitudeAspectViewModel>
        fixed_star_pair_latitude_aspects;
    /// 星体容许度与入相/出相语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternPhasedAspectViewModel> phased_aspects;
    /// 角度参与黄经相位语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternChartPointAspectViewModel>
        chart_point_aspects;
    /// 宫头参与黄经相位语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternHouseCuspAspectViewModel>
        house_cusp_aspects;
    /// 月球虚点参与黄经相位语义汇总；仅本命视图由主程序填充，其他盘种或
    /// 失败时为空。
    std::optional<WesternLunarPointAspectViewModel>
        lunar_point_aspects;
    /// 七赫尔墨斯点参与黄经相位语义汇总；仅本命视图由主程序填充，其他盘种
    /// 或失败时为空。
    std::optional<WesternHermeticLotAspectViewModel>
        hermetic_lot_aspects;
    /// 四辅助点参与黄经相位语义汇总；仅本命视图由主程序填充，其他盘种或
    /// 失败时为空。
    std::optional<WesternAuxiliaryPointAspectViewModel>
        auxiliary_point_aspects;
    /// 流年星体对本命上升/中天的精确相位语义汇总；仅本命视图由主程序
    /// 填充，其他盘种或失败时为空。
    std::optional<WesternTransitAngleAspectViewModel>
        transit_angle_aspects;
    /// 流年星体对本命十二宫头的精确相位语义汇总；仅本命视图由主程序
    /// 填充，其他盘种或失败时为空。
    std::optional<WesternTransitHouseCuspAspectViewModel>
        transit_house_cusp_aspects;
    /// 流年星体之间的精确相位语义汇总；仅本命视图由主程序填充，其他盘种
    /// 或失败时为空。
    std::optional<WesternTransitPairAspectViewModel>
        transit_pair_aspects;
    /// 宫头之间（十二宫头两两）入相/出相相位语义汇总；仅本命视图由主程序
    /// 填充，其他盘种或失败时为空。
    std::optional<WesternPhasedAspectViewModel>
        house_cusp_phased_aspects;
    /// 真太阳时/平太阳时/均时差语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternSolarTimeViewModel> solar_time;
    /// 固定恒星与十曜入相/出相语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarPhasedAspectViewModel>
        fixed_star_phased_aspects;
    /// 固定恒星合相接触语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarContactViewModel> fixed_star_contacts;
    /// 固定恒星与上升/中天入相/出相语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarAnglePhasedAspectViewModel>
        fixed_star_angle_phased_aspects;
    /// 固定恒星之间入相/出相语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarPairPhasedAspectViewModel>
        fixed_star_pair_phased_aspects;
    /// 固定恒星与十二宫宫头入相/出相语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarCuspPhasedAspectViewModel>
        fixed_star_cusp_phased_aspects;
    /// 固定恒星至四角点主限语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarAngleDirectionsViewModel>
        fixed_star_angle_directions;
    /// 固定恒星之间主限语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarPairDirectionsViewModel>
        fixed_star_pair_directions;
    /// 固定恒星至十二宫头主限语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarCuspDirectionsViewModel>
        fixed_star_cusp_directions;
    /// 固定恒星至七赫尔墨斯点主限语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarLotDirectionsViewModel>
        fixed_star_lot_directions;
    /// 固定恒星至四辅助点主限语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarAuxiliaryPointDirectionsViewModel>
        fixed_star_auxiliary_point_directions;
    /// 固定恒星至本命中点主限语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarMidpointDirectionsViewModel>
        fixed_star_midpoint_directions;
    /// 固定恒星至十曜映点与对映点主限语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarAntiscionDirectionsViewModel>
        fixed_star_antiscion_directions;
    /// 固定恒星至十二宫头映点与对映点主限语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarHouseCuspAntiscionDirectionsViewModel>
        fixed_star_house_cusp_antiscion_directions;
    /// 固定恒星至六月球虚点主限语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarLunarPointDirectionsViewModel>
        fixed_star_lunar_point_directions;
    /// 固定恒星每日升落与中天语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFixedStarRiseSetViewModel> fixed_star_rise_set;
    /// 固定恒星偕日合语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternHeliacalConjunctionViewModel> heliacal_conjunctions;
    /// 固定恒星偕日升/偕日没语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternHeliacalEventViewModel> heliacal_events;
    /// 地方空间线语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternLocalSpaceViewModel> local_space;
    /// Parans 语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternParanViewModel> parans;
    /// Parans 纬度带与出生地筛选语义汇总；仅本命视图由主程序填充，
    /// 其他盘种或失败时为空。
    std::optional<WesternParanLatitudeViewModel> paran_latitude;
    /// ACG 地图投影语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternAcgMapViewModel> acg_map;
    /// ACG 本地成角时间窗语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternAcgTimingViewModel> acg_timing;
    std::optional<WesternAcgCrossingsViewModel> acg_crossings;
    /// 太阳出没与行星时语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternPlanetaryHoursViewModel> planetary_hours;
    /// 月相时刻语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternLunarPhaseViewModel> lunar_phases;
    /// 月相照明语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternMoonIlluminationViewModel> moon_illumination;
    /// 月食语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternLunarEclipseViewModel> lunar_eclipse;
    /// 月食 Danjon 地影口径的语义汇总（只读 LAP 对照）；仅本命视图由主程序
    /// 填充，其他盘种或失败时为空。
    std::optional<WesternLunarEclipseViewModel> lunar_eclipse_danjon;
    /// 日食语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternSolarEclipseViewModel> solar_eclipse;
    /// 星体升落与中天语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternRiseSetViewModel> rise_set;
    /// 古典行星接纳语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternReceptionViewModel> receptions;
    /// 太阳附近状态语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternSolarProximityViewModel> solar_proximity;
    /// 月空亡语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternVoidOfCourseViewModel> void_of_course;
    /// 十二宫宫头宫神星语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternHouseAlmutenViewModel> house_almutens;
    /// 任意度数（以本命上升接入）与中天宫神星语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternDegreeAlmutenViewModel> degree_almutens;
    /// 行星喜乐宫语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternPlanetaryJoyViewModel> planetary_joys;
    /// 古典行星必然尊贵评分语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternDignityScoreViewModel> dignity_scores;
    /// 古典行星定位星链语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternDispositorViewModel> dispositors;
    /// 古典行星光线传递与收集语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternLightTransferViewModel> light_transfer;
    /// 行星宗派半球与 hayz 语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternHayzViewModel> hayz;
    /// 行星黄经相位（东出/西入）语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternPlanetaryPhaseViewModel> planetary_phases;
    /// 古典行星偶然尊贵评分语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternAccidentalDignityViewModel> accidental_dignities;
    /// 星历层偶然尊贵扩展语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternEphemerisAccidentalDignityViewModel>
        ephemeris_accidental_dignities;
    /// 古典行星尊贵合计语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternDignityTotalViewModel> dignity_totals;
    /// 星历层尊贵合计语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternEphemerisDignityTotalViewModel>
        ephemeris_dignity_totals;
    /// 古典行星夹宫与吉星围合语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternBesiegementViewModel> besiegements;
    /// 古典行星光线围攻语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternRayBesiegementViewModel> ray_besiegements;
    /// al-Biruni 星座层面身体围困语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternAlBiruniBesiegementViewModel> al_biruni_besiegements;
    /// al-Biruni 光线围困语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternAlBiruniRayBesiegementViewModel>
        al_biruni_ray_besiegements;
    /// 围困干预语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternEnclosureInterventionViewModel>
        enclosure_interventions;
    /// 遏制（整宫星座层面）语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternContainmentViewModel> containments;
    /// 围攻虐待（未受干预的身体围困）语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternUnmitigatedBesiegementViewModel>
        unmitigated_besiegements;
    /// 映点与对映点位置语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternAntiscionPositionViewModel>
        antiscion_positions;
    /// 映点直接接触语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternAntiscionContactViewModel>
        antiscion_contacts;
    /// 赤纬位置语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternDeclinationPositionViewModel>
        declination_positions;
    /// 赤纬平行/反平行语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternDeclinationAspectViewModel>
        declination_aspects;
    /// 宫头映点与对映点位置语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternHouseCuspAntiscionViewModel>
        house_cusp_antiscia;
    /// 宫头赤纬位置语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternHouseCuspDeclinationViewModel>
        house_cusp_declinations;
    /// 宫头赤纬相位语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternHouseCuspDeclinationAspectViewModel>
        house_cusp_declination_aspects;
    /// 映点/对映点相位语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternAntiscionAspectViewModel>
        antiscion_aspects;
    /// 宫头映点/对映点相位语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternHouseCuspAntiscionAspectViewModel>
        house_cusp_antiscion_aspects;
    /// 古典特殊度数语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternSpecialDegreeViewModel>
        special_degrees;
    /// 中世纪小限上升/中天精确相位搜索语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternMedievalProfectionAngleAspectViewModel>
        medieval_profection_angle_aspects;
    /// 中世纪小限行星目标精确相位搜索语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternMedievalProfectionAspectViewModel>
        medieval_profection_aspects;
    /// 中世纪小限福点/精神点精确相位搜索语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternMedievalProfectionLotAspectViewModel>
        medieval_profection_lot_aspects;
    /// 中世纪小限七赫尔墨斯点精确相位搜索语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternMedievalProfectionHermeticLotAspectViewModel>
        medieval_profection_hermetic_lot_aspects;
    /// 龙首盘语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternDraconicChartViewModel>
        draconic_chart;
    /// 恒星黄道盘语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternSiderealChartViewModel>
        sidereal_chart;
    /// Spica 定义动态 ayanamsa 恒星黄道盘语义汇总；仅本命视图由主程序
    /// 填充，其他盘种或失败时为空。
    std::optional<WesternSpicaSiderealChartViewModel>
        spica_sidereal_chart;
    /// 通用恒星定义动态 ayanamsa 恒星黄道盘语义汇总；仅本命视图在
    /// `--star-defined-ayanamsa` 启用时由主程序填充，其他情况为空。
    std::optional<WesternStarDefinedSiderealChartViewModel>
        star_defined_sidereal_chart;
    /// 命名动态 ayanamsa 恒星黄道盘语义汇总；仅本命视图在
    /// `--dynamic-ayanamsa` 启用且成功时由主程序填充，其他情况为空。
    std::optional<WesternNamedDynamicSiderealChartViewModel>
        named_dynamic_sidereal_chart;
    /// 自定义 ayanamsa 锚点恒星黄道盘语义汇总；仅本命视图在
    /// `--ayanamsa-anchor` 启用时由主程序填充，其他情况为空。
    std::optional<WesternAnchoredSiderealChartViewModel>
        anchored_sidereal_chart;
    /// 泛音盘语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternHarmonicChartViewModel>
        harmonic_chart;
    /// 中点表语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternMidpointViewModel>
        midpoints;
    /// 中点相位语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternMidpointAspectViewModel>
        midpoint_aspects;
    /// 扩展中点表语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternExtendedMidpointViewModel>
        extended_midpoints;
    /// 扩展中点相位语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternExtendedMidpointAspectViewModel>
        extended_midpoint_aspects;
    /// 中点与中点相位语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternMidpointToMidpointAspectViewModel>
        midpoint_to_midpoint_aspects;
    /// 扩展中点与中点相位语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternExtendedMidpointToMidpointAspectViewModel>
        extended_midpoint_to_midpoint_aspects;
    /// 90°盘与中点树语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternDial90ViewModel>
        dial90;
    /// 45°/22.5° 折叠盘与中点树语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternFoldedDialViewModel>
        folded_dial;
    /// 扩展 90°盘与中点树语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternExtendedDial90ViewModel>
        extended_dial90;
    /// 扩展 45°/22.5° 折叠盘与中点树语义汇总；仅本命视图由主程序填充，其他盘种或失败时为空。
    std::optional<WesternExtendedFoldedDialViewModel>
        extended_folded_dial;
};

/// 比较盘：两张各自独立计算的本命盘，左右并列显示；
/// `rows` 为两盘的时间、地点、上升/中天与宫制摘要。
struct WesternComparisonViewModel {
    WesternViewModel first;
    WesternViewModel second;
    std::vector<WesternRow> rows;
    std::string footer;
};

/// 马盘（Marks chart）：由一方本命盘与戴维森关系盘再做一次戴维森中点
/// 得到，两方各一张；`first` 为第一方马盘视图、`second` 为第二方马盘
/// 视图，`rows` 为两张马盘 UT1、关系盘 UT1、双方本命地点与说明摘要。
struct WesternMarksViewModel {
    WesternViewModel first;
    WesternViewModel second;
    std::vector<WesternRow> rows;
    std::string footer;
};

/// 共享目标时刻的显式输入；为空时由流年/推运视图使用本命时刻。
struct WesternTargetMoment {
    double jd_tdb = 0.0;
    double jd_ut1 = 0.0;
    double jd_tt = 0.0;
};

/// 由星历 provider 与显式请求构建西洋本命盘视图模型。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_view_model(const EphemerisProvider& provider,
                        const western::ChartRequest& request);

/// 由已建本命盘与星历 provider 构建主限方向汇总视图模型。
///
/// 以 `options`（默认 `PrimaryDirectionOptions`：1°/年、365.2422 天/年、
/// `InMundo`）依次调用二十四个主限方向 API：
/// `primary_directions`、`primary_directions_between_bodies`、
/// `primary_directions_zodiacal_parallels`、
/// `primary_directions_to_house_cusps`、
/// `primary_directions_rapt_parallels`、
/// `primary_directions_mundane_parallels`、
/// `primary_directions_mundane_contra_parallels`、
/// `primary_directions_to_hermetic_lots`、
/// `primary_directions_to_auxiliary_points`、
/// `primary_directions_to_antiscia`、
/// `primary_directions_to_house_cusp_antiscia`、
/// `primary_directions_to_lunar_points`（应用在此显式选择
/// `NodeModel::TrueNode`）、`primary_directions_to_fixed_stars`、
/// `primary_directions_to_midpoints` 与
/// `primary_directions_to_extended_midpoints`，以及
/// `primary_directions_from_fixed_stars`、
/// `primary_directions_between_fixed_stars`、
/// `primary_directions_from_fixed_stars_to_house_cusps`、
/// `primary_directions_from_fixed_stars_to_hermetic_lots`、
/// `primary_directions_from_fixed_stars_to_auxiliary_points`、
/// `primary_directions_from_fixed_stars_to_midpoints`、
/// `primary_directions_from_fixed_stars_to_antiscia`、
/// `primary_directions_from_fixed_stars_to_house_cusp_antiscia` 与
/// `primary_directions_from_fixed_stars_to_lunar_points`（应用在此显式
/// 选择 `NodeModel::TrueNode`）；每族汇总条数与直接弧最小值/最大值，
/// 并另存四角方向 40 条逐条文本。任一方向族失败时返回带其错误上下文的
/// 错误；不修改 `Chart`、不改变界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternPrimaryDirectionsViewModel, std::string>
make_western_primary_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由本命盘构建 Regiomontanus 极球法星体间主限语义视图。
///
/// 以 `options`（默认 1°/年、365.2422 天/年、`InMundo`）调用
/// `primary_directions_between_bodies_regiomontanus(chart, options)`，
/// 按领域顺序生成 90 条 `太阳→月亮 直接 123.456° 123.456 年 逆向
/// 45.678° 45.678 年`（星体中文名、正逆弧与年数三位小数；逆向年数取
/// 非负），`summary` 为 `十曜 · 90 条 Regiomontanus 极球法主限弧`，
/// `entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus direction view` 上下文的错误。不调用星历、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含宫头、其他方向点或
/// 其他体系、页面或 LAP 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusDirectionsViewModel, std::string>
make_western_regiomontanus_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由本命盘构建 Regiomontanus 极球法十曜至十二宫头主限语义视图。
///
/// 以 `options` 调用
/// `primary_directions_to_house_cusps_regiomontanus(chart, options)`，
/// 按领域顺序生成 120 条 `太阳→第1宫 直接 123.456° 123.456 年 逆向
/// 45.678° 45.678 年`（星体中文名、宫头序号、正逆弧与年数三位小数；
/// 逆向年数取非负），`summary` 为
/// `十曜 · 12 宫头 · 120 条 Regiomontanus 极球法主限方向`，
/// `entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus cusp direction view` 上下文的错误。不调用星历、
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含星体间、其他
/// 方向点或其他体系、页面或 LAP 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusCuspDirectionsViewModel, std::string>
make_western_regiomontanus_cusp_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由星历 provider 与本命盘构建 Regiomontanus 极球法十曜至六月球虚点
/// 主限语义视图。
///
/// 以 `options` 调用
/// `primary_directions_to_lunar_points_regiomontanus(provider, chart,
/// NodeModel::TrueNode, options)`（应用显式选择真交点），按领域顺序生成
/// 60 条 `太阳→北交点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体与虚点中文名、正逆弧与年数三位小数；逆向年数取非负），
/// `summary` 为 `十曜 · 6 月球虚点 · 60 条 Regiomontanus 极球法主限弧`，
/// `entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus lunar point direction view` 上下文的错误。不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含其他方向点或其他体系、
/// 页面或 LAP 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusLunarPointDirectionsViewModel, std::string>
make_western_regiomontanus_lunar_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由本命盘构建 Regiomontanus 极球法十曜至十曜映点与对映点主限语义视图。
///
/// 以 `options` 调用
/// `primary_directions_to_antiscia_regiomontanus(chart, options)`，按
/// 领域顺序生成 200 条
/// `太阳→太阳 映点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体与来源星中文名、映点/对映点名称、正逆弧与年数三位小数；逆向
/// 年数取非负），`summary` 为
/// `十曜 · 20 映点 · 200 条 Regiomontanus 极球法主限弧`，
/// `entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus antiscion direction view` 上下文的错误。不调用星历、
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含其他方向点或
/// 其他体系、页面或 LAP 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusAntiscionDirectionsViewModel, std::string>
make_western_regiomontanus_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由本命盘构建 Regiomontanus 极球法十曜至十二宫头映点与对映点主限语义
/// 视图。
///
/// 以 `options` 调用
/// `primary_directions_to_house_cusp_antiscia_regiomontanus(chart, options)`，
/// 按领域顺序生成 240 条
/// `太阳→第1宫 映点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体中文名、宫头序号、映点/对映点名称、正逆弧与年数三位小数；逆向
/// 年数取非负），`summary` 为
/// `十曜 · 24 宫头映点 · 240 条 Regiomontanus 极球法主限弧`，
/// `entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus house cusp antiscion direction view` 上下文的错误。
/// 不调用星历、不修改 `Chart`、不改变界面视觉或既有视图字段；不含其他
/// 方向点或其他体系、页面或 LAP 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusHouseCuspAntiscionDirectionsViewModel, std::string>
make_western_regiomontanus_house_cusp_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由本命盘构建 Regiomontanus 极球法十曜至七赫尔墨斯点主限语义视图。
///
/// 以 `options` 调用
/// `primary_directions_to_hermetic_lots_regiomontanus(chart, options)`，按
/// 领域顺序生成 70 条
/// `太阳→福点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体与七点中文名、正逆弧与年数三位小数；逆向年数取非负），
/// `summary` 为 `十曜 · 7 赫尔墨斯点 · 70 条 Regiomontanus 极球法主限弧`，
/// `entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus lot direction view` 上下文的错误。不调用星历、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含其他方向点或其他体系、
/// 页面或 LAP 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusLotDirectionsViewModel, std::string>
make_western_regiomontanus_lot_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由本命盘构建 Regiomontanus 极球法十曜至四辅助点主限语义视图。
///
/// 以 `options` 调用
/// `primary_directions_to_auxiliary_points_regiomontanus(chart, options)`，
/// 按领域顺序生成 40 条
/// `太阳→宿命点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体与辅助点中文名、正逆弧与年数三位小数；逆向年数取非负），
/// `summary` 为 `十曜 · 4 辅助点 · 40 条 Regiomontanus 极球法主限弧`，
/// `entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus auxiliary point direction view` 上下文的错误。不调用
/// 星历、不修改 `Chart`、不改变界面视觉或既有视图字段；不含其他方向点
/// 或其他体系、页面或 LAP 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusAuxiliaryPointDirectionsViewModel, std::string>
make_western_regiomontanus_auxiliary_point_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由本命盘构建 Regiomontanus 极球法十曜至本命中点主限语义视图。
///
/// 以 `options` 调用
/// `primary_directions_to_midpoints_regiomontanus(chart, options)`，按领域
/// 顺序生成 1320 条
/// `太阳→太阳/月亮 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （对点条目为 `太阳→太阳/月亮 对点 直接 …`；星体与中点锚点中文名、正逆
/// 弧与年数三位小数；逆向年数取非负），`summary` 为
/// `十曜 · 66 对中点 · 1320 条 Regiomontanus 极球法主限弧`，
/// `entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus midpoint direction view` 上下文的错误。不调用星历、
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含扩展中点、其他
/// 方向点或其他体系、页面或 LAP 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusMidpointDirectionsViewModel, std::string>
make_western_regiomontanus_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由本命盘构建 Regiomontanus 极球法十曜至扩展中点主限语义视图。
///
/// 以 `options` 调用
/// `primary_directions_to_extended_midpoints_regiomontanus(chart, options)`，
/// 按领域顺序生成 3420 条
/// `太阳→太阳/月亮 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （对点条目为 `太阳→太阳/月亮 对点 直接 …`；星体与扩展中点锚点名、正逆
/// 弧与年数三位小数；逆向年数取非负），`summary` 为
/// `十曜 · 171 对扩展中点 · 3420 条 Regiomontanus 极球法主限弧`，
/// `entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus extended midpoint direction view` 上下文的错误。不调用
/// 星历、不修改 `Chart`、不改变界面视觉或既有视图字段；不含其他方向点
/// 或其他体系、页面或 LAP 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusExtendedMidpointDirectionsViewModel, std::string>
make_western_regiomontanus_extended_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由星历 provider 与本命盘构建 Regiomontanus 极球法十曜至固定恒星主限
/// 语义视图。
///
/// 以 `options` 与 `star_options` 调用
/// `primary_directions_to_fixed_stars_regiomontanus(provider, chart,
/// options, star_options)`，按领域顺序生成 N 条
/// `太阳→Achernar 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （星体与恒星英文名、正逆弧与年数三位小数；逆向年数取非负），
/// `summary` 为 `十曜 · 60 固定恒星 · N 条 Regiomontanus 极球法主限弧`，
/// `entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus fixed star direction view` 上下文的错误。不修改 `Chart`、
/// 不改变界面视觉或既有视图字段；不含其他方向点或其他体系、页面或 LAP
/// 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusFixedStarDirectionsViewModel, std::string>
make_western_regiomontanus_fixed_star_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider 与本命盘构建 Meridian、Topocentric 或 Koch 十曜至六十
/// 固定恒星主限语义视图（ADR-0570）。方向点黄纬在 InMundo 下取视黄纬、
/// InZodiaco 下取 0；不可升落或位置圈无定义的恒星/星对被跳过；失败前缀
/// `Meridian/Topocentric/Koch fixed star direction view: `。不改视觉。
[[nodiscard]] std::expected<
    WesternMeridianFixedStarDirectionsViewModel, std::string>
make_western_meridian_fixed_star_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

[[nodiscard]] std::expected<
    WesternTopocentricFixedStarDirectionsViewModel, std::string>
make_western_topocentric_fixed_star_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

[[nodiscard]] std::expected<
    WesternKochFixedStarDirectionsViewModel, std::string>
make_western_koch_fixed_star_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider 与本命盘构建 Regiomontanus 极球法固定恒星至七赫尔墨斯
/// 点主限语义视图。
///
/// 以 `options` 与 `star_options` 调用
/// `primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus(
/// provider, chart, options, star_options)`，按领域顺序生成 N 条
/// `Sirius→福点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （恒星英文名、点位中文名、正逆弧与年数三位小数；逆向年数取非负），
/// `summary` 为 `60 固定恒星 · 7 赫尔墨斯点 · N 条 Regiomontanus 极球法
/// 主限弧`，`entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus fixed star lot direction view` 上下文的错误。不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含其他方向点或其他体系、
/// 页面或 LAP 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusFixedStarLotDirectionsViewModel, std::string>
make_western_regiomontanus_fixed_star_lot_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider 与本命盘构建 Regiomontanus 极球法固定恒星至四辅助点主限
/// 语义视图。
///
/// 以 `options` 与 `star_options` 调用
/// `primary_directions_from_fixed_stars_to_auxiliary_points_regiomontanus(
/// provider, chart, options, star_options)`，按领域顺序生成 N 条
/// `Sirius→宿命点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
/// （恒星英文名、点位中文名、正逆弧与年数三位小数；逆向年数取非负），
/// `summary` 为 `60 固定恒星 · 4 辅助点 · N 条 Regiomontanus 极球法主限
/// 弧`，`entries_text` 以 ` · ` 连接；失败返回带
/// `Regiomontanus fixed star auxiliary point direction view` 上下文的错误。
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含其他方向点或其他
/// 体系、页面或 LAP 写入。
[[nodiscard]] std::expected<
    WesternRegiomontanusFixedStarAuxiliaryPointDirectionsViewModel,
    std::string>
make_western_regiomontanus_fixed_star_auxiliary_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由本命盘构建 Meridian 子午法星体间主限语义视图。
/// 调用 `primary_directions_between_bodies_meridian(chart, options)`，失败返回
/// 带 `Meridian direction view` 上下文的错误；不修改 `Chart`、不改变视觉。
[[nodiscard]] std::expected<WesternMeridianDirectionsViewModel, std::string>
make_western_meridian_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由本命盘构建 Topocentric 可变斜升圈法星体间主限语义视图。
/// 失败返回带 `Topocentric direction view` 上下文的错误。
[[nodiscard]] std::expected<WesternTopocentricDirectionsViewModel, std::string>
make_western_topocentric_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由本命盘构建 Koch 斜升/斜降圈法星体间主限语义视图。
/// 失败返回带 `Koch direction view` 上下文的错误。
[[nodiscard]] std::expected<WesternKochDirectionsViewModel, std::string>
make_western_koch_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 构建真太阳弧时间键主限视图（Placidus 弧 + 星历太阳时间映射）。
/// `options` 仅使用 `frame`；`year_days` 用于把岁数映射为事件 TDB。失败返回
/// 带 `True solar arc direction view` 上下文的错误。
[[nodiscard]] std::expected<WesternTrueSolarArcDirectionsViewModel, std::string>
make_western_true_solar_arc_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    double year_days = 365.2422);

/// 搜索指定星体在 `[start_jd_tdb, end_jd_tdb]` 内的入座与留事件并生成文本。
/// 每条 `<YYYY-MM-DD HH:MM:SS> UT1 水星 入座 双子座 3.456°` / `留顺` / `留逆`，
/// 摘要 `<星体中文名> · N 条入座与留事件`；失败前缀
/// `Planetary motion events view: `。见 ADR-0553。
[[nodiscard]] std::expected<WesternPlanetaryMotionEventsViewModel, std::string>
make_western_planetary_motion_events_view_model(
    const EphemerisProvider& provider,
    qizheng::Body body,
    double start_jd_tdb,
    double end_jd_tdb);

/// 构建界限分布语义视图：每条 `白羊 木星 0.000°–6.000° 0.000–6.000 岁`
/// （星座中文名、界限主星中文名、起止黄经与起止年龄三位小数），摘要
/// `<埃及界|托勒密界> · N 段界限分布`；失败前缀 `Term distribution view: `。
[[nodiscard]] std::expected<WesternTermDistributionViewModel, std::string>
make_western_term_distribution_view_model(
    const western::Chart& chart,
    const western::TermDistributionOptions& options = {});

/// 构建界限绕行语义视图：每条 `白羊 木星 0.000°–6.000° 0.000–3.512 岁`
/// （星座中文名、界限主星中文名、起止黄经与起止年龄三位小数），摘要
/// `<埃及界|托勒密界> · <斜升|赤经>绕行 · <时间键|自定义速率> · N 段`；
/// 失败前缀 `Circumambulation view: `。见 ADR-0560。
[[nodiscard]] std::expected<WesternCircumambulationsViewModel, std::string>
make_western_circumambulations_view_model(
    const western::Chart& chart,
    const western::CircumambulationOptions& options = {});

[[nodiscard]] std::expected<WesternMeridianCuspDirectionsViewModel, std::string>
make_western_meridian_cusp_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternTopocentricCuspDirectionsViewModel, std::string>
make_western_topocentric_cusp_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternKochCuspDirectionsViewModel, std::string>
make_western_koch_cusp_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

[[nodiscard]] std::expected<WesternMeridianLotDirectionsViewModel, std::string>
make_western_meridian_lot_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternTopocentricLotDirectionsViewModel, std::string>
make_western_topocentric_lot_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternKochLotDirectionsViewModel, std::string>
make_western_koch_lot_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

[[nodiscard]] std::expected<WesternMeridianAuxiliaryPointDirectionsViewModel, std::string>
make_western_meridian_auxiliary_point_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternTopocentricAuxiliaryPointDirectionsViewModel, std::string>
make_western_topocentric_auxiliary_point_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternKochAuxiliaryPointDirectionsViewModel, std::string>
make_western_koch_auxiliary_point_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

[[nodiscard]] std::expected<WesternMeridianAntiscionDirectionsViewModel, std::string>
make_western_meridian_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternTopocentricAntiscionDirectionsViewModel, std::string>
make_western_topocentric_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternKochAntiscionDirectionsViewModel, std::string>
make_western_koch_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternMeridianMidpointDirectionsViewModel, std::string>
make_western_meridian_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternTopocentricMidpointDirectionsViewModel, std::string>
make_western_topocentric_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternKochMidpointDirectionsViewModel, std::string>
make_western_koch_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternMeridianHouseCuspAntiscionDirectionsViewModel, std::string>
make_western_meridian_house_cusp_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternTopocentricHouseCuspAntiscionDirectionsViewModel, std::string>
make_western_topocentric_house_cusp_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternKochHouseCuspAntiscionDirectionsViewModel, std::string>
make_western_koch_house_cusp_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternMeridianExtendedMidpointDirectionsViewModel, std::string>
make_western_meridian_extended_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternTopocentricExtendedMidpointDirectionsViewModel, std::string>
make_western_topocentric_extended_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternKochExtendedMidpointDirectionsViewModel, std::string>
make_western_koch_extended_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternMeridianLunarPointDirectionsViewModel, std::string>
make_western_meridian_lunar_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternTopocentricLunarPointDirectionsViewModel, std::string>
make_western_topocentric_lunar_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});
[[nodiscard]] std::expected<WesternKochLunarPointDirectionsViewModel, std::string>
make_western_koch_lunar_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {});

/// 由已建本命盘构建相位格局语义视图。
///
/// 以 `options`（默认 `AspectPatternOptions`：不含可选五分相/七分相/
/// Huber 族）调用 `aspect_patterns(chart, options)`，按领域顺序生成每条
/// 格局文本与汇总；任一十曜黄经非有限或选项非法时返回带
/// `aspect pattern view` 上下文的错误。不依赖星历 provider、不读取
/// `Chart::aspects`、不修改 `Chart`、不改变界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternAspectPatternViewModel, std::string>
make_western_aspect_pattern_view_model(
    const western::Chart& chart,
    const western::AspectPatternOptions& options = {});

/// 由已建本命盘构建宫头参与的相位格局语义视图。
///
/// 以 `options`（默认 `AspectPatternOptions`）调用
/// `aspect_patterns_with_house_cusps`，点集为十曜与十二宫头（22 点），
/// 按领域顺序生成每条格局文本：十曜使用中文星体名，宫头使用
/// `第N宫头`（N=1..12）；星群带共同星座，如
/// `大三角 太阳、月亮、第1宫头`、`星群（白羊） 太阳、月亮、第1宫头`；
/// `summary` 为 `N 条相位格局：…`（以 ` · ` 连接），无格局时为
/// `无相位格局`；不读取 `Chart::angles`、不调用星历、不修改 `Chart`，
/// 失败返回带 `house cusp aspect pattern view` 上下文的错误。
[[nodiscard]] std::expected<WesternAspectPatternViewModel, std::string>
make_western_house_cusp_aspect_pattern_view_model(
    const western::Chart& chart,
    const western::AspectPatternOptions& options = {});

/// 由已建本命盘构建七赫尔墨斯点参与的相位格局语义视图。
///
/// 以 `options`（默认 `AspectPatternOptions`）调用
/// `aspect_patterns_with_hermetic_lots`，点集为十曜与七赫尔墨斯点（17 点），
/// 按领域顺序生成每条格局文本：十曜使用中文星体名，七点使用 `lot_name`
/// （福点、精神点、爱欲点、必然点、勇气点、胜利点、复仇点）；星群带共同
/// 星座，如 `大三角 太阳、月亮、福点`、`星群（白羊） 太阳、月亮、福点`；
/// `summary` 为 `N 条相位格局：…`（以 ` · ` 连接），无格局时为
/// `无相位格局`；不读取 `Chart::angles`（除 `hermetic_lots` 前提）、
/// 不调用星历、不修改 `Chart`，失败返回带
/// `hermetic lot aspect pattern view` 上下文的错误。
[[nodiscard]] std::expected<WesternAspectPatternViewModel, std::string>
make_western_hermetic_lot_aspect_pattern_view_model(
    const western::Chart& chart,
    const western::AspectPatternOptions& options = {});

/// 由已建本命盘构建四辅助点参与的相位格局语义视图。
///
/// 以 `options`（默认 `AspectPatternOptions`）调用
/// `aspect_patterns_with_auxiliary_points`，点集为十曜与宿命点、反宿命点、
/// 东升点、西降点（14 点），按领域顺序生成每条格局文本：十曜使用中文星体
/// 名，辅助点使用 `auxiliary_point_name`；星群带共同星座，如
/// `大三角 太阳、月亮、宿命点`、`星群（白羊） 太阳、月亮、宿命点`；
/// `summary` 为 `N 条相位格局：…`（以 ` · ` 连接），无格局时为
/// `无相位格局`；不调用星历、不修改 `Chart`，失败返回带
/// `auxiliary point aspect pattern view` 上下文的错误。
[[nodiscard]] std::expected<WesternAspectPatternViewModel, std::string>
make_western_auxiliary_point_aspect_pattern_view_model(
    const western::Chart& chart,
    const western::AspectPatternOptions& options = {});

/// 由已建本命盘与地点列表构建 ACG 语义视图。
///
/// 以 `options`（默认 `AstrocartographyOptions`：纬度上限 89°、步长 1°）
/// 调用 `astrocartography(chart, options)` 与
/// `astrocartography_proximities(chart, places, options)`，生成 40 条线
/// 文本与地点最近线文本；`places` 为空时 `proximities` 为空。任一计算
/// 失败时返回带 `astrocartography view` 上下文的错误。不依赖星历
/// provider、不修改 `Chart`、不改变界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternAcgViewModel, std::string>
make_western_acg_view_model(
    const western::Chart& chart,
    const std::vector<GeoLocation>& places,
    const western::AstrocartographyOptions& options = {});

/// 由星历 provider 与本命盘构建固定恒星视位置语义视图。
///
/// 以 `options`（默认 `FixedStarPositionOptions`：太阳引力偏折开启）对
/// 60 颗 BSC5 子集恒星调用
/// `fixed_star_position(provider, star, chart.request.jd_tdb, options)`，
/// 生成英文常用名与日期真赤道/真黄道视位置文本；任一恒星计算失败时
/// 返回带 `fixed star view` 上下文的错误。需要 `qizheng_ephemeris`；
/// 不修改 `Chart`、不改变界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternFixedStarViewModel, std::string>
make_western_fixed_star_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarPositionOptions& options = {});

/// 由星历 provider 与本命盘构建固定恒星黄经相位语义视图。
///
/// 调用 `fixed_star_aspects(provider, chart, options)`（`options` 默认
/// `FixedStarAspectOptions`：默认 `AspectOrbs` 五项主相位容许度，次相位
/// 仅在显式赋值时参与），核对每颗恒星与十曜、上升、中天各锚点的最佳
/// 黄经相位；生成 `summary` 与逐条文本（恒星英文名、相位中文名、锚点
/// 中文名、实际角距与容许度三位小数）；`aspects_text` 以 ` · ` 连接。
/// 计算失败时返回带 `fixed star aspect view` 上下文的错误；不依赖地点、
/// 宫头、黄纬或地球定向；不修改 `Chart`、不改变界面视觉或既有视图
/// 字段；不含入相/出相、合相接触、恒星之间相位或页面。
[[nodiscard]] std::expected<WesternFixedStarAspectViewModel, std::string>
make_western_fixed_star_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarAspectOptions& options = {});

/// 由星历 provider 与本命盘构建固定恒星赤纬平行/反平行语义视图。
///
/// 调用 `fixed_star_declination_aspects(provider, chart, options)`
/// （`options` 默认 `FixedStarDeclinationAspectOptions`：`orb_deg=1.2°`），
/// 对 60 颗 BSC5 子集恒星与十曜、上升、中天（`kChartPointCount` 锚点）
/// 按赤纬同号/异号判平行/反平行；生成摘要与逐条文本（恒星英文名、
/// 平行/反平行、锚点中文名、恒星与锚点赤纬、偏差三位小数）；
/// `aspects_text` 以 ` · ` 连接。错误带
/// `fixed star declination aspect view` 上下文；需要星历 provider；
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含黄经相位、黄纬、
/// 落宫或恒星之间赤纬相位。
[[nodiscard]] std::expected<WesternFixedStarDeclinationAspectViewModel, std::string>
make_western_fixed_star_declination_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarDeclinationAspectOptions& options = {});

/// 由星历 provider 与本命盘构建固定恒星黄纬平行/反平行语义视图。
///
/// 调用 `fixed_star_latitude_aspects(provider, chart, options)`
/// （`options` 默认 `FixedStarLatitudeAspectOptions`：`orb_deg=1.2°`），
/// 对 60 颗 BSC5 子集恒星与十曜、上升、中天按黄纬同号/异号判平行/
/// 反平行；生成摘要与逐条文本（恒星英文名、平行/反平行、锚点中文名、
/// 恒星与锚点黄纬、偏差三位小数）；`aspects_text` 以 ` · ` 连接。错误带
/// `fixed star latitude aspect view` 上下文；不修改 `Chart`、不改变界面
/// 视觉或既有视图字段。
[[nodiscard]] std::expected<WesternFixedStarLatitudeAspectViewModel, std::string>
make_western_fixed_star_latitude_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarLatitudeAspectOptions& options = {});

/// 由星历 provider 与 TDB 时刻构建固定恒星之间赤纬平行/反平行语义视图。
///
/// 调用 `fixed_star_pair_declination_aspects(provider, jd_tdb, options)`
/// （`options` 默认 `FixedStarPairDeclinationAspectOptions`：`orb_deg=1.2°`），
/// 对 60 颗恒星两两 `first < second` 按赤纬同号/异号判平行/反平行；
/// 生成摘要与逐条文本（两颗恒星英文名、平行/反平行、两颗赤纬与偏差
/// 三位小数）；`aspects_text` 以 ` · ` 连接。错误带
/// `fixed star pair declination aspect view` 上下文；不读取 `Chart`
/// 或宫头、黄经、黄纬、地点；不改变界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternFixedStarPairDeclinationAspectViewModel, std::string>
make_western_fixed_star_pair_declination_aspect_view_model(
    const EphemerisProvider& provider,
    double jd_tdb,
    const western::FixedStarPairDeclinationAspectOptions& options = {});

/// 由星历 provider 与 TDB 时刻构建固定恒星之间黄纬平行/反平行语义视图。
///
/// 调用 `fixed_star_pair_latitude_aspects(provider, jd_tdb, options)`
/// （`options` 默认 `FixedStarPairLatitudeAspectOptions`：`orb_deg=1.2°`），
/// 对 60 颗恒星两两 `first < second` 按黄纬同号/异号判平行/反平行；
/// 生成摘要与逐条文本（两颗恒星英文名、平行/反平行、两颗黄纬与偏差
/// 三位小数）；`aspects_text` 以 ` · ` 连接。错误带
/// `fixed star pair latitude aspect view` 上下文；不修改既有对象、
/// 界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternFixedStarPairLatitudeAspectViewModel, std::string>
make_western_fixed_star_pair_latitude_aspect_view_model(
    const EphemerisProvider& provider,
    double jd_tdb,
    const western::FixedStarPairLatitudeAspectOptions& options = {});

/// 由本命盘构建星体容许度与入相/出相语义视图。
///
/// 调用 `phased_aspects(chart, options)`（`options` 默认
/// `PhasedAspectOptions`：Lilly 七政容许度 `{15,12,7,7,8,9,9,0,0,0}`
/// 与 `Moiety` 组合；三王默认 0 不参与），对每对 `first < second` 的
/// `kBodyOrder` 星体取五大主相位中误差最小者并给出入相/出相判定；生成
/// `summary` 与逐条文本（第一星体中文名、相位中文名、第二星体中文名、
/// 入相/出相/无、实际角距、偏差与容许度上限三位小数）；
/// `aspects_text` 以 ` · ` 连接。计算失败时返回带
/// `phased aspect view` 上下文的错误；不调用星历、不依赖上升/中天、
/// 宫头、黄纬或地点；不修改 `Chart`、不改变界面视觉或既有视图字段；
/// 不含次相位星体容许度、按相位分层容许度、orb 等级或页面。
[[nodiscard]] std::expected<WesternPhasedAspectViewModel, std::string>
make_western_phased_aspect_view_model(
    const western::Chart& chart,
    const western::PhasedAspectOptions& options = {});

/// 由已建本命盘构建角度参与黄经相位语义视图。
///
/// 以 `orbs`（默认 `AspectOrbs` 五主相位，容许度逐项覆盖，次相位字段
/// 显式启用）调用 `chart_point_aspects(chart, orbs)`，按领域顺序生成每条
/// `太阳 刑相 上升 分离 0.000° 容许 0.000°` 文本；`summary` 为
/// `十曜、上升与中天 · N 条黄经相位`；`aspects_text` 以 ` · ` 连接；失败
/// 返回带 `chart point aspect view` 上下文的错误。不调用星历、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含十二宫头其余宫头、恒星、
/// 月球虚点、中点、七赫尔墨斯点、入相/出相、页面或 LAP。
[[nodiscard]] std::expected<WesternChartPointAspectViewModel, std::string>
make_western_chart_point_aspect_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs = {});

/// 由已建本命盘构建宫头参与黄经相位语义视图。
///
/// 以 `orbs`（默认 `AspectOrbs` 五主相位，容许度逐项覆盖，次相位字段
/// 显式启用）调用 `house_cusp_aspects(chart, orbs)`，按领域顺序生成每条
/// `太阳 合相 第1宫头 分离 0.000° 容许 0.000°` 文本（十曜按 `kBodyOrder`
/// 中文名，宫头按 `第N宫头`）；`summary` 为
/// `十曜与十二宫头 · N 条黄经相位`；`aspects_text` 以 ` · ` 连接；失败
/// 返回带 `house cusp aspect view` 上下文的错误。不调用星历、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含 `Chart::angles` 的上升/
/// 中天、恒星、月球虚点、中点、七赫尔墨斯点、入相/出相、页面或 LAP。
[[nodiscard]] std::expected<WesternHouseCuspAspectViewModel, std::string>
make_western_house_cusp_aspect_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs = {});

/// 由星历 provider 与本命盘构建月球虚点参与黄经相位语义视图。
///
/// 以 `orbs`（默认 `AspectOrbs` 五主相位，容许度逐项覆盖，次相位字段
/// 显式启用）与 `node_model` 调用
/// `lunar_point_aspects(provider, chart, node_model, orbs)`，按领域顺序
/// 生成每条 `太阳 拱相 北交点 分离 119.000° 容许 1.000°` 文本（十曜按
/// `kBodyOrder` 中文名、虚点按 `lunar_point_name`）；`summary` 为
/// `十曜与六月球虚点 · 真交点 · N 条黄经相位`（平交点时为 `平交点`）；
/// `aspects_text` 以 ` · ` 连接；失败返回带 `lunar point aspect view`
/// 上下文的错误。不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 上升/中天、十二宫头、恒星、中点、七赫尔墨斯点、入相/出相、页面或
/// LAP 状态。
[[nodiscard]] std::expected<WesternLunarPointAspectViewModel, std::string>
make_western_lunar_point_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    western::NodeModel node_model,
    const western::AspectOrbs& orbs = {});

/// 由本命盘构建七赫尔墨斯点参与黄经相位语义视图。
///
/// 以 `orbs`（默认 `AspectOrbs` 五主相位，容许度逐项覆盖，次相位字段
/// 显式启用）调用 `hermetic_lot_aspects(chart, orbs)`，按领域顺序生成每条
/// `太阳 拱相 福点 分离 119.000° 容许 1.000°` 文本（十曜按 `kBodyOrder`
/// 中文名、七赫尔墨斯点按 `lot_name`）；`summary` 为
/// `十曜与七赫尔墨斯点 · 昼盘 · N 条黄经相位`（夜盘时为 `夜盘`）；
/// `aspects_text` 以 ` · ` 连接；失败返回带 `hermetic lot aspect view`
/// 上下文的错误。不调用星历、不修改 `Chart`、不改变界面视觉或既有视图
/// 字段；不含上升/中天、十二宫头、月球虚点、恒星、中点、入相/出相、
/// 页面或 LAP 状态。
[[nodiscard]] std::expected<WesternHermeticLotAspectViewModel, std::string>
make_western_hermetic_lot_aspect_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs = {});

/// 由本命盘构建四辅助点参与黄经相位语义视图。
///
/// 以 `orbs`（默认 `AspectOrbs` 五主相位，容许度逐项覆盖，次相位字段
/// 显式启用）调用 `auxiliary_point_aspects(chart, orbs)`，按领域顺序生成
/// 每条 `太阳 拱相 宿命点 分离 119.000° 容许 1.000°` 文本（十曜按
/// `kBodyOrder` 中文名、四辅助点按 `auxiliary_point_name`）；`summary`
/// 为 `十曜与四辅助点 · N 条黄经相位`；`aspects_text` 以 ` · ` 连接；
/// 失败返回带 `auxiliary point aspect view` 上下文的错误。不调用星历、
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含上升/中天、十二
/// 宫头、月球虚点、七赫尔墨斯点、恒星、中点、入相/出相、页面或 LAP
/// 状态。
[[nodiscard]] std::expected<WesternAuxiliaryPointAspectViewModel, std::string>
make_western_auxiliary_point_aspect_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs = {});

/// 由星历 provider 与本命盘构建流年星体对本命上升/中天的精确相位语义
/// 视图。
///
/// 以 `options`（默认 `TransitSearchOptions`：步长 0.5 天、事件上限
/// 1024、五主相位，次相位字段显式启用）调用
/// `find_transit_angle_aspects(provider, natal, transit_body, start_jd_tdb,
/// end_jd_tdb, options)`，按领域顺序生成每条
/// `<UT1 民用时间> UT1 太阳 刑相 上升 分离 90.000° 容许 0.000°`（流年体
/// 中文名、相位名、上升/中天、三位小数）；`summary` 为
/// `流年 太阳 · 上升与中天 · N 条黄经相位`；`aspects_text` 以 ` · ` 连接；
/// 失败返回带 `transit angle aspect view` 上下文的错误。不修改 `Chart`、
/// 不改变界面视觉或既有视图字段；不含流年对其余宫头、流年自身角度/
/// 宫位、流年星体之间相位、按容许度筛选、页面或 LAP 状态。
[[nodiscard]] std::expected<WesternTransitAngleAspectViewModel, std::string>
make_western_transit_angle_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& natal,
    Body transit_body,
    double start_jd_tdb,
    double end_jd_tdb,
    const western::TransitSearchOptions& options = {});

/// 由星历 provider 与本命盘构建流年星体对本命十二宫头的精确相位语义
/// 视图。
///
/// 以 `options`（默认 `TransitSearchOptions`：步长 0.5 天、事件上限
/// 1024、五主相位，次相位字段显式启用）调用
/// `find_transit_house_cusp_aspects(provider, natal, transit_body,
/// start_jd_tdb, end_jd_tdb, options)`，按领域顺序生成每条
/// `<UT1 民用时间> UT1 太阳 刑相 第1宫头 分离 90.000° 容许 0.000°`
/// （流年体中文名、相位名、第N宫头、三位小数）；`summary` 为
/// `流年 太阳 · 十二宫头 · N 条黄经相位`；`aspects_text` 以 ` · ` 连接；
/// 失败返回带 `transit house cusp aspect view` 上下文的错误。不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含流年星体对本命上升/
/// 中天（由 `find_transit_angle_aspects` 视图提供）、流年自身角度/
/// 宫位、流年星体之间相位、按容许度筛选、页面或 LAP 状态。
[[nodiscard]] std::expected<WesternTransitHouseCuspAspectViewModel, std::string>
make_western_transit_house_cusp_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& natal,
    Body transit_body,
    double start_jd_tdb,
    double end_jd_tdb,
    const western::TransitSearchOptions& options = {});

/// 由星历 provider 构建流年星体之间的精确相位语义视图。
///
/// 以 `options`（默认 `TransitSearchOptions`：步长 0.5 天、事件上限
/// 1024、五主相位，次相位字段显式启用）调用
/// `find_transit_pair_aspects(provider, first_body, second_body,
/// start_jd_tdb, end_jd_tdb, options)`，按领域顺序生成每条
/// `<UT1 民用时间> UT1 太阳 冲相 月亮 分离 180.000° 容许 0.000°`
/// （两颗流年体中文名、相位名、三位小数）；`summary` 为
/// `流年 太阳—月亮 · N 条黄经相位`；`aspects_text` 以 ` · ` 连接；失败
/// 返回带 `transit pair aspect view` 上下文的错误。不读取本命盘、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含对本命星体/角点/宫头的
/// 相位、流年自身角度/宫位、按容许度筛选、页面或 LAP 状态。
[[nodiscard]] std::expected<WesternTransitPairAspectViewModel, std::string>
make_western_transit_pair_aspect_view_model(
    const EphemerisProvider& provider,
    Body first_body,
    Body second_body,
    double start_jd_tdb,
    double end_jd_tdb,
    const western::TransitSearchOptions& options = {});

/// 由已建本命盘构建十二宫头之间入相/出相相位语义视图。
///
/// 以 `orbs`（默认 `AspectOrbs` 五主相位，容许度逐项覆盖）调用
/// `house_cusp_phased_aspects`，按领域顺序（`first < second` 宫头对）生成
/// 每条 `第N宫头 相位名 第M宫头 入相/出相 分离 X.XXX° 偏差 Y.YYY°` 文本；
/// `summary` 为 `12 宫头 · 相位容许度 · N 条入相出相相位`；`aspects_text`
/// 以 ` · ` 连接；失败返回带 `house cusp phased aspect view` 上下文的
/// 错误。不调用星历、不修改 `Chart`、不改变既有星体/恒星入相出相视图；
/// 复用 `WesternPhasedAspectViewModel` 结构。无 provider 重载遇到
/// `SunshineTreindl`/`SunshineMakransky`（需要太阳视赤纬）会返回错误；
/// 需要 Sunshine 时使用下方带 provider 的重载。
[[nodiscard]] std::expected<WesternPhasedAspectViewModel, std::string>
make_western_house_cusp_phased_aspect_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs = {});

/// 带星历 provider 的十二宫头入相/出相相位语义视图重载。
///
/// 以 `house_cusp_phased_aspects(provider, chart, orbs)` 求相位集合并按
/// 相同格式生成字段；`SunshineTreindl`/`SunshineMakransky` 在建盘时刻与
/// `jd_tdb ± 0.001` 天由 provider 太阳视位置求太阳赤纬，其他宫制不调用
/// provider；错误带 `house cusp phased aspect view` 上下文；不修改 `Chart`、
/// 不改变既有视图函数、字段或 LAP 状态。
[[nodiscard]] std::expected<WesternPhasedAspectViewModel, std::string>
make_western_house_cusp_phased_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::AspectOrbs& orbs = {});

/// 由本命盘构建真太阳时、平太阳时与均时差语义视图。
///
/// 依次调用 `apparent_solar_time(chart)`、`mean_solar_time(chart)` 与
/// `equation_of_time(chart)`（真 − 平，(−12,12]）；生成数值字段、
/// `summary`、三行 `rows` 与 `rows_text`（`标签 值` 以 ` · ` 连接）。
/// 计算失败时返回带 `solar time view` 上下文的错误；不调用星历、不修改
/// `Chart`、不改变界面视觉或既有视图字段；恒星黄道盘或非法太阳/GAST/
/// 交角/经度时传播领域错误；不含时区、夏令时、民用日期或页面。
[[nodiscard]] std::expected<WesternSolarTimeViewModel, std::string>
make_western_solar_time_view_model(const western::Chart& chart);

/// 由星历 provider 与本命盘构建固定恒星与十曜入相/出相语义视图。
///
/// 调用 `fixed_star_phased_aspects(provider, chart, options)`（`options`
/// 默认 `FixedStarPhasedAspectOptions`：默认 `AspectOrbs` 五项主相位
/// 容许度，次相位仅在显式赋值时参与），对 60 颗 BSC5 子集恒星与十曜
/// （不含上升/中天）每对取最佳黄经相位并给出入相/出相判定；生成
/// `summary` 与逐条文本（恒星英文名、相位中文名、星体中文名、入相/
/// 出相/无、实际角距与容许度三位小数）；`aspects_text` 以 ` · ` 连接。
/// 计算失败时返回带 `fixed star phased aspect view` 上下文的错误；不
/// 依赖上升/中天、宫头、黄纬、地点或地球定向；不修改 `Chart`、不改变
/// 界面视觉或既有视图字段；不含上升/中天入相/出相、合相接触、恒星之间
/// 相位或页面。
[[nodiscard]] std::expected<WesternFixedStarPhasedAspectViewModel, std::string>
make_western_fixed_star_phased_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarPhasedAspectOptions& options = {});

/// 由星历 provider 与本命盘构建固定恒星合相接触语义视图。
///
/// 调用 `fixed_star_contacts(provider, chart, options)`（`options` 默认
/// `FixedStarContactOptions`：`orb_deg=1.0`），对 60 颗 BSC5 子集恒星与
/// 12 个锚点（十曜、上升、中天）求黄经合相接触；生成 `summary` 与逐条
/// 文本（恒星英文名、合相、锚点中文名与角距三位小数）；`contacts_text`
/// 以 ` · ` 连接。计算失败时返回带 `fixed star contact view` 上下文的
/// 错误；不依赖宫头、黄纬、地点或地球定向；不修改 `Chart`、不改变
/// 界面视觉或既有视图字段；不含其他相位、黄纬、落宫或页面。
[[nodiscard]] std::expected<WesternFixedStarContactViewModel, std::string>
make_western_fixed_star_contact_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarContactOptions& options = {});

/// 由星历 provider 与本命盘构建固定恒星与上升/中天入相/出相语义视图。
///
/// 调用 `fixed_star_angle_phased_aspects(provider, chart, options)`
/// （`options` 默认 `FixedStarAnglePhasedAspectOptions`：默认
/// `AspectOrbs` 五项主相位容许度），对 60 颗 BSC5 子集恒星与上升/中天
/// 两个角点求最佳黄经相位与入相/出相判定（恒星速度由 ±0.5 天中心差分，
/// 角点速度由地球定向与 `angles` 重算）；生成 `summary` 与逐条文本
/// （恒星英文名、相位中文名、角点中文名、入相/出相/无、实际角距与
/// 容许度三位小数）；`aspects_text` 以 ` · ` 连接。计算失败时返回带
/// `fixed star angle phased aspect view` 上下文的错误；不依赖宫头、
/// 黄纬或落宫；不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 十曜入相/出相、宫头入相/出相、恒星之间相位或页面。
[[nodiscard]] std::expected<WesternFixedStarAnglePhasedAspectViewModel,
                            std::string>
make_western_fixed_star_angle_phased_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarAnglePhasedAspectOptions& options = {});

/// 由星历 provider 与 TDB 时刻构建固定恒星之间入相/出相语义视图。
///
/// 调用 `fixed_star_pair_phased_aspects(provider, jd_tdb, options)`
/// （`options` 默认 `FixedStarPairPhasedAspectOptions`：默认 `AspectOrbs`
/// 五项主相位容许度），对 60 颗 BSC5 子集恒星两两取最佳黄经相位与
/// 入相/出相判定（速度由 ±0.5 天中心差分）；生成 `summary` 与逐条文本
/// （两颗恒星英文名、相位中文名、入相/出相/无、实际角距与容许度三位
/// 小数）；`aspects_text` 以 ` · ` 连接。计算失败时返回带
/// `fixed star pair phased aspect view` 上下文的错误；不依赖 Chart、
/// 地点、地球定向或宫头；不修改领域对象、不改变界面视觉或既有视图
/// 字段；不含恒星与盘点相位、宫头入相/出相或页面。
[[nodiscard]] std::expected<WesternFixedStarPairPhasedAspectViewModel,
                            std::string>
make_western_fixed_star_pair_phased_aspect_view_model(
    const EphemerisProvider& provider,
    double jd_tdb,
    const western::FixedStarPairPhasedAspectOptions& options = {});

/// 由星历 provider 与本命盘构建固定恒星与十二宫宫头入相/出相语义视图。
///
/// 调用 `fixed_star_cusp_phased_aspects(provider, chart, options)`
/// （`options` 默认 `FixedStarCuspPhasedAspectOptions`：默认 `AspectOrbs`
/// 五项主相位容许度），对 60 颗 BSC5 子集恒星与 12 个宫头求最佳黄经相位
/// 与入相/出相判定（恒星速度由 ±0.5 天中心差分，宫头速度按本命宫制
/// 重算）；生成 `summary` 与逐条文本（恒星英文名、相位中文名、宫头序号、
/// 入相/出相/无、实际角距与容许度三位小数）；`aspects_text` 以 ` · `
/// 连接。计算失败时返回带 `fixed star cusp phased aspect view` 上下文的
/// 错误；不依赖十曜锚点、上升/中天、黄纬或落宫；不修改 `Chart`、不改变
/// 界面视觉或既有视图字段；不含恒星与盘点相位、恒星之间相位或页面。
[[nodiscard]] std::expected<WesternFixedStarCuspPhasedAspectViewModel,
                            std::string>
make_western_fixed_star_cusp_phased_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarCuspPhasedAspectOptions& options = {});

/// 由星历 provider 与本命盘构建固定恒星至四角点主限语义视图。
///
/// 调用 `primary_directions_from_fixed_stars(provider, chart, options,
/// star_options)`（默认 1°/年、365.2422 天/年、`InMundo` 与计入太阳引力
/// 偏折），对 60 颗 BSC5 子集恒星到中天/天底/上升/下降给出直接/逆向弧与
/// 年数；生成 `summary` 与逐条文本（恒星英文名、目标名称、正逆弧与年数
/// 三位小数，逆向年数非负）；`entries_text` 以 ` · ` 连接。计算失败时返回
/// 带 `fixed star angle direction view` 上下文的错误；不依赖十曜、宫头或
/// 速度；不修改 `Chart`、不改变界面视觉或既有视图字段；不含十曜至恒星、
/// 恒星之间、其他方向点、解释文本或页面。
[[nodiscard]] std::expected<WesternFixedStarAngleDirectionsViewModel,
                            std::string>
make_western_fixed_star_angle_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider 与本命盘构建固定恒星之间主限语义视图。
///
/// 调用 `primary_directions_between_fixed_stars(provider, chart, options,
/// star_options)`（默认 1°/年、365.2422 天/年、`InMundo` 与计入太阳引力
/// 偏折），对 60 颗 BSC5 子集恒星两两有序 `(significator, promissor)` 给出
/// Placidus 比例半日弧正逆弧与年数；生成 `summary` 与逐条文本（恒星英文名
/// 正逆弧与年数三位小数，逆向年数非负）；`entries_text` 以 ` · ` 连接。
/// 计算失败时返回带 `fixed star pair direction view` 上下文的错误；不依赖
/// 十曜、宫头或速度；不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 十曜至恒星、恒星至四角点、其他方向点、解释文本或页面。
[[nodiscard]] std::expected<WesternFixedStarPairDirectionsViewModel,
                            std::string>
make_western_fixed_star_pair_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider 与本命盘构建固定恒星至十二宫头主限语义视图。
///
/// 调用 `primary_directions_from_fixed_stars_to_house_cusps(provider, chart,
/// options, star_options)`（默认 1°/年、365.2422 天/年、`InMundo` 与计入
/// 太阳引力偏折），对 60 颗 BSC5 子集恒星到十二宫头（角宫头四角弧、其余
/// Placidus 比例半日弧）给出正逆弧与年数；生成 `summary` 与逐条文本
/// （恒星英文名、宫头序号、正逆弧与年数三位小数，逆向年数非负）；
/// `entries_text` 以 ` · ` 连接。计算失败时返回带
/// `fixed star cusp direction view` 上下文的错误；不依赖十曜、速度或
/// `Chart::aspects`；不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 十曜至恒星/宫头、恒星至四角点、恒星之间、其他方向点、解释文本或页面。
[[nodiscard]] std::expected<WesternFixedStarCuspDirectionsViewModel,
                            std::string>
make_western_fixed_star_cusp_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider 与本命盘构建固定恒星至七赫尔墨斯点主限语义视图。
///
/// 调用 `primary_directions_from_fixed_stars_to_hermetic_lots(provider,
/// chart, options, star_options)`（默认 1°/年、365.2422 天/年、`InMundo` 与
/// 计入太阳引力偏折），对 60 颗 BSC5 子集恒星到七赫尔墨斯点（方向点取
/// `hermetic_lots`，黄纬视为 0）给出 Placidus 比例半日弧正逆弧与年数；
/// 生成 `summary` 与逐条文本（恒星英文名、点名、正逆弧与年数三位小数，
/// 逆向年数非负）；`entries_text` 以 ` · ` 连接。计算失败时返回带
/// `fixed star lot direction view` 上下文的错误；需要七赫尔墨斯点前提；
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含十曜至恒星/七点、
/// 恒星至四角点/宫头、恒星之间或其他方向点、解释文本或页面。
[[nodiscard]] std::expected<WesternFixedStarLotDirectionsViewModel,
                            std::string>
make_western_fixed_star_lot_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider 与本命盘构建固定恒星至四辅助点主限语义视图。
///
/// 调用 `primary_directions_from_fixed_stars_to_auxiliary_points(provider,
/// chart, options, star_options)`（默认 1°/年、365.2422 天/年、`InMundo` 与
/// 计入太阳引力偏折），对 60 颗 BSC5 子集恒星到四辅助点（方向点取
/// `auxiliary_points`，黄纬视为 0）给出 Placidus 比例半日弧正逆弧与年数；
/// 生成 `summary` 与逐条文本（恒星英文名、辅助点名、正逆弧与年数三位
/// 小数，逆向年数非负）；`entries_text` 以 ` · ` 连接。计算失败时返回带
/// `fixed star auxiliary point direction view` 上下文的错误；需要四辅助点
/// 前提；不修改 `Chart`、不改变界面视觉或既有视图字段；不含十曜至恒星/
/// 辅助点、恒星至四角点/宫头/七赫尔墨斯点、恒星之间或其他方向点、解释
/// 文本或页面。
[[nodiscard]] std::expected<WesternFixedStarAuxiliaryPointDirectionsViewModel,
                            std::string>
make_western_fixed_star_auxiliary_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider 与本命盘构建固定恒星至本命中点主限语义视图。
///
/// 调用 `primary_directions_from_fixed_stars_to_midpoints(provider, chart,
/// options, star_options)`（默认 1°/年、365.2422 天/年、`InMundo` 与计入
/// 太阳引力偏折），对 60 颗 BSC5 子集恒星到本命 66 对中点（含对点，方向点
/// 黄纬视为 0）给出 Placidus 比例半日弧正逆弧与年数；生成 `summary` 与逐条
/// 文本（恒星英文名、中点对名、对点标记、正逆弧与年数三位小数，逆向年数
/// 非负）；`entries_text` 以 ` · ` 连接。计算失败时返回带
/// `fixed star midpoint direction view` 上下文的错误；需要本命中点前提；
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含十曜至恒星/中点、
/// 恒星的其余方向点、解释文本或页面。
[[nodiscard]] std::expected<WesternFixedStarMidpointDirectionsViewModel,
                            std::string>
make_western_fixed_star_midpoint_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider 与本命盘构建固定恒星至十曜映点与对映点主限语义视图。
///
/// 调用 `primary_directions_from_fixed_stars_to_antiscia(provider, chart,
/// options, star_options)`（默认 1°/年、365.2422 天/年、`InMundo` 与计入
/// 太阳引力偏折），对 60 颗 BSC5 子集恒星到十曜映点与对映点（方向点取
/// `antiscion_positions` 十曜的映点/对映点，黄纬视为 0，不含上升/中天映点）
/// 给出 Placidus 比例半日弧正逆弧与年数；生成 `summary` 与逐条文本（恒星
/// 英文名、来源星名、映点/对映点名称、正逆弧与年数三位小数，逆向年数
/// 非负）；`entries_text` 以 ` · ` 连接。计算失败时返回带
/// `fixed star antiscion direction view` 上下文的错误；需要映点前提；不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含十曜至恒星/映点、恒星的其余
/// 方向点、解释文本或页面。
[[nodiscard]] std::expected<WesternFixedStarAntiscionDirectionsViewModel,
                            std::string>
make_western_fixed_star_antiscion_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider 与本命盘构建固定恒星至十二宫头映点与对映点主限语义视图。
///
/// 调用 `primary_directions_from_fixed_stars_to_house_cusp_antiscia(provider,
/// chart, options, star_options)`（默认 1°/年、365.2422 天/年、`InMundo` 与
/// 计入太阳引力偏折），对 60 颗 BSC5 子集恒星到十二宫头映点与对映点（方向点
/// 取 `house_cusp_antiscia` 的映点/对映点，黄纬视为 0）给出 Placidus 比例
/// 半日弧正逆弧与年数；生成 `summary` 与逐条文本（恒星英文名、宫头序号、
/// 映点/对映点名称、正逆弧与年数三位小数，逆向年数非负）；`entries_text`
/// 以 ` · ` 连接。计算失败时返回带
/// `fixed star house cusp antiscion direction view` 上下文的错误；需要宫头
/// 映点前提；不修改 `Chart`、不改变界面视觉或既有视图字段；不含十曜至
/// 恒星/宫头映点、恒星的其余方向点、解释文本或页面。
[[nodiscard]] std::expected<WesternFixedStarHouseCuspAntiscionDirectionsViewModel,
                            std::string>
make_western_fixed_star_house_cusp_antiscion_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider 与本命盘构建固定恒星至六月球虚点主限语义视图。
///
/// 调用 `primary_directions_from_fixed_stars_to_lunar_points(provider,
/// chart, node_model, options, star_options)`（默认 1°/年、365.2422 天/年、
/// `InMundo` 与计入太阳引力偏折），对 60 颗 BSC5 子集恒星到六月球虚点
/// （方向点取 `lunar_point_positions`，黄纬视为 0，`node_model` 显式选择）
/// 给出 Placidus 比例半日弧正逆弧与年数；生成 `summary` 与逐条文本（恒星
/// 英文名、虚点名、正逆弧与年数三位小数，逆向年数非负）；`entries_text` 以
/// ` · ` 连接。计算失败时返回带
/// `fixed star lunar point direction view` 上下文的错误；需要月球虚点前提；
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含十曜至恒星/虚点、恒星
/// 的其余方向点、解释文本或页面。
[[nodiscard]] std::expected<WesternFixedStarLunarPointDirectionsViewModel,
                            std::string>
make_western_fixed_star_lunar_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    western::NodeModel node_model,
    const western::PrimaryDirectionOptions& options = {},
    const western::FixedStarPositionOptions& star_options = {});

/// 由星历 provider、TDB 起止时刻与地点构建固定恒星每日升落与中天语义视图。
///
/// 对 60 颗 BSC5 子集恒星逐个调用
/// `fixed_star_rise_set_events(provider, star, start_jd_tdb, end_jd_tdb,
/// location, options)`（默认 `RiseSetOptions{}`：恒星升落阈值 -0.5667°，
/// 仅标准折射），并将每个事件的 TDB 时刻经 `ut1_jd_from_tdb`/
/// `civil_from_ut1_jd` 转为 UT1 民用时文本；窗口长度须为正且不超过 32 天；
/// 任一恒星计算或时间换算失败时返回带 `fixed star rise set view` 上下文的
/// 错误，不静默跳过。需要 `qizheng_ephemeris`；不修改领域对象、不改变界面
/// 视觉或既有视图字段；不含偕日升落/偕日合、恒星环或页面。
[[nodiscard]] std::expected<WesternFixedStarRiseSetViewModel, std::string>
make_western_fixed_star_rise_set_view_model(
    const EphemerisProvider& provider,
    double start_jd_tdb,
    double end_jd_tdb,
    const GeoLocation& location,
    const western::RiseSetOptions& options = {});

/// 由星历 provider 与 TDB 起止时刻构建固定恒星偕日合语义视图。
///
/// 对 60 颗 BSC5 子集恒星逐个调用
/// `heliacal_conjunctions(provider, star, start_jd_tdb, end_jd_tdb)`，
/// 将每个事件的 TDB 时刻经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为
/// UT1 民用时文本；窗口须为正且不超过 366 天；任一恒星计算或时间换算
/// 失败时返回带 `heliacal conjunction view` 上下文的错误，不静默跳过。
/// 不需要地点、地球定向或宫头。需要 `qizheng_ephemeris`；不修改领域
/// 对象、不改变界面视觉或既有视图字段；不含偕日升落、恒星环或页面。
[[nodiscard]] std::expected<WesternHeliacalConjunctionViewModel, std::string>
make_western_heliacal_conjunction_view_model(
    const EphemerisProvider& provider,
    double start_jd_tdb,
    double end_jd_tdb);

/// 由星历 provider、TDB 起止时刻、地点与选项构建固定恒星偕日升/偕日没
/// 语义视图。
///
/// 对 60 颗 BSC5 子集恒星逐个调用
/// `heliacal_events(provider, star, start_jd_tdb, end_jd_tdb, location,
/// options)`（默认 `HeliacalOptions{}`：太阳高度阈值 -6°、恒星高度沿用
/// `RiseSetOptions` 默认 -0.5667°），将每个事件的 TDB 时刻经
/// `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本；窗口须为
/// 正且不超过 366 天。任一恒星计算或时间换算失败时返回带
/// `heliacal event view` 上下文的错误，不静默跳过。需要
/// `qizheng_ephemeris`；不修改领域对象、不改变界面视觉或既有视图字段；
/// 不含偕日合、恒星环或页面。
[[nodiscard]] std::expected<WesternHeliacalEventViewModel, std::string>
make_western_heliacal_event_view_model(
    const EphemerisProvider& provider,
    double start_jd_tdb,
    double end_jd_tdb,
    const GeoLocation& location,
    const western::HeliacalOptions& options = {});

/// 由已建本命盘构建地方空间线语义视图。
///
/// 以 `options`（默认 `LocalSpaceOptions`：整圈 360°、步长 1°）调用
/// `local_space_lines(chart, options)`，生成十曜出生地方位角/高度与
/// 采样数文本；计算失败时返回带 `local space view` 上下文的错误。
/// 不依赖星历 provider、不修改 `Chart`、不改变界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternLocalSpaceViewModel, std::string>
make_western_local_space_view_model(
    const western::Chart& chart,
    const western::LocalSpaceOptions& options = {});

/// 由已建本命盘构建 Parans（同时成角）语义视图。
///
/// 以 `options`（默认 `ParanOptions`：纬度上限 89°）调用
/// `parans(chart, options)`，生成十曜地平角×子午角与地平角×地平角交点
/// 文本；计算失败时返回带 `paran view` 上下文的错误。不依赖星历
/// provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 纬度带、出生地筛选、城市库或页面。
[[nodiscard]] std::expected<WesternParanViewModel, std::string>
make_western_paran_view_model(
    const western::Chart& chart,
    const western::ParanOptions& options = {});

/// 由已建本命盘与地点列表构建 Parans 纬度带与出生地筛选语义视图。
///
/// 以 `options`（默认 `ParanLatitudeProximityOptions`：纬度带上限 89°、
/// 地点纬度容差 1°）调用 `paran_latitude_bands(chart, options.bands)` 与
/// `paran_latitude_proximities(chart, places, options)`，生成纬度带文本
/// 与地点匹配文本；`places` 为空时 proximities 为空、bands 仍全量；
/// 计算失败时返回带 `paran latitude view` 上下文的错误。不依赖星历
/// provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含 Parans
/// 经度交点、城市库、地图投影或页面。
[[nodiscard]] std::expected<WesternParanLatitudeViewModel, std::string>
make_western_paran_latitude_view_model(
    const western::Chart& chart,
    const std::vector<GeoLocation>& places,
    const western::ParanLatitudeProximityOptions& options = {});

/// 由已建本命盘与地点列表构建 ACG 地图投影语义视图。
///
/// 调用 `astrocartography(chart)` 取得 40 条线，并以 `projection`（默认
/// `MapProjection::Equirectangular`）与 `viewport`（默认 `MapViewport{}`：
/// 经度 -180°..180°、纬度 -80°..80°）调用 `project_map_path` 投影每条线、
/// `project_map_point` 投影每个地点；坐标按领域约定不裁剪，视口外可给出
/// [0,1] 之外的值。`places` 为空时 locations 为空、lines 仍 40 条；
/// 计算失败时返回带 `acg map view` 上下文的错误。不依赖星历 provider、
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不包含地图底图、城市库
/// 或页面。
[[nodiscard]] std::expected<WesternAcgMapViewModel, std::string>
make_western_acg_map_view_model(
    const western::Chart& chart,
    const std::vector<GeoLocation>& places,
    MapProjection projection = MapProjection::Equirectangular,
    const MapViewport& viewport = {});

/// 由星历 provider 按地点与 TDB 起止时刻构建 ACG 本地成角时间窗语义视图。
///
/// 以 `options`（默认 `AstrocartographyTimingOptions`：`orb_deg=1.0`、
/// `scan_step_days=0.02`）调用
/// `astrocartography_time_windows(provider, location, start_jd_tdb,
/// end_jd_tdb, options)`；每个窗口的精确/起止 JD 经 `ut1_jd_from_tdb`
/// 与 `civil_from_ut1_jd` 转为 UT1 民用时文本（`format_civil_time`）；
/// 计算或时间换算失败时返回带 `acg timing view` 上下文的错误。需要
/// `qizheng_ephemeris`；不修改任何领域对象、不改变界面视觉或既有视图
/// 字段；不含极区角点替代、城市库、页面。
[[nodiscard]] std::expected<WesternAcgTimingViewModel, std::string>
make_western_acg_timing_view_model(
    const EphemerisProvider& provider,
    const GeoLocation& location,
    double start_jd_tdb,
    double end_jd_tdb,
    const western::AstrocartographyTimingOptions& options = {});

/// 由本命盘构建 40 条 ACG 地理线两两交点（Crossings）语义视图。
/// 条目为 `<星A中文><角点>×<星B中文><角点> 纬度 <±%.3f>° 经度 <±%.3f>°`，
/// 摘要 `ACG 线交点 · N 处（已查 M 对线）`；失败前缀 `ACG crossings view`。
[[nodiscard]] std::expected<WesternAcgCrossingsViewModel, std::string>
make_western_acg_crossings_view_model(
    const western::Chart& chart,
    const western::AstrocartographyCrossingOptions& options = {});

/// 由已建本命盘构建高奎林 36 扇区语义视图。
///
/// 调用 `gauquelin_sector_statistics(chart)`，生成正区/中性区计数摘要、
/// 十曜扇区与黄经文本以及 36 扇区星体数文本；计算失败时返回带
/// `gauquelin view` 上下文的错误。不依赖星历 provider、不修改 `Chart`、
/// 不改变界面视觉或既有视图字段；不含统计检验、显著性判断或页面。
[[nodiscard]] std::expected<WesternGauquelinViewModel, std::string>
make_western_gauquelin_view_model(const western::Chart& chart);

/// 由星历 provider 与本命盘构建西洋交点与平/真莉莉丝语义视图。
///
/// 调用 `lunar_point_positions(provider, chart.request.jd_tdb,
/// chart.houses, node_model)`（默认 `NodeModel::TrueNode`），生成 6 个
/// 虚点的名称、星座/度数、落宫与速度文本；`summary` 记录个数与节点
/// 模型；计算失败时返回带 `lunar points view` 上下文的错误。不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含相位、其他虚点、页面或
/// 统计。
[[nodiscard]] std::expected<WesternLunarPointViewModel, std::string>
make_western_lunar_point_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    western::NodeModel node_model =
        western::NodeModel::TrueNode);

/// 由已建本命盘构建辅助点语义视图。
///
/// 调用 `auxiliary_points(chart)`，生成 4 个辅助点（宿命点、反宿命点、
/// 东升点、西降点）的名称、星座/度数、落宫文本，以及含地方视恒星时、
/// 真黄赤交角与纬度的摘要；计算失败时返回带 `auxiliary points view`
/// 上下文的错误。不依赖星历 provider、不修改 `Chart`、不改变界面视觉
/// 或既有视图字段；不含真莉莉丝、近地点、其他小行星、相位或页面。
[[nodiscard]] std::expected<WesternAuxiliaryPointViewModel, std::string>
make_western_auxiliary_point_view_model(
    const western::Chart& chart);

/// 由已建本命盘构建七赫尔墨斯点语义视图。
///
/// 调用 `hermetic_lots(chart)`，按领域顺序生成七个点文本（点名、星座/
/// 度数与落宫）与 `昼盘/夜盘 · 7 个赫尔墨斯点` 摘要；失败返回带
/// `hermetic lots view` 上下文的错误。不依赖星历 provider、不修改
/// `Chart`、不改变界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternHermeticLotViewModel, std::string>
make_western_hermetic_lot_view_model(
    const western::Chart& chart);

/// 由已建本命盘与自定义阿拉伯点公式构建单点语义视图。
///
/// 以调用方公式调用 `custom_lot(chart, formula)`，生成昼夜、黄经、星座/
/// 度数与落宫摘要；失败返回带 `custom lot view` 上下文的错误。不依赖
/// 星历 provider、不修改 `Chart`、不改变界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternCustomLotViewModel, std::string>
make_western_custom_lot_view_model(
    const western::Chart& chart,
    const western::CustomLotFormula& formula);

/// 以 `traditional_lots(chart)` 生成 28 个传统阿拉伯点文本
/// （`<中文名> <星座度数> <宫>宫`），摘要 `昼盘|夜盘 · 28 个传统阿拉伯点（比鲁尼 §476）`；
/// 失败前缀 `traditional lots view: `。见 ADR-0562。
[[nodiscard]] std::expected<WesternTraditionalLotsViewModel, std::string>
make_western_traditional_lots_view_model(
    const western::Chart& chart);

/// 由已建本命盘构建古典行星接纳语义视图。
///
/// 以 `options`（默认 `ReceptionOptions{}`：不要求成相）调用
/// `receptions(chart, options)`，生成七古典行星间的有向接纳文本与互惠
/// 接纳对文本；计算失败时返回带 `reception view` 上下文的错误。不依赖
/// 星历 provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 外行星、交点、上升/中天接纳、评分、入相/出相或页面。
[[nodiscard]] std::expected<WesternReceptionViewModel, std::string>
make_western_reception_view_model(
    const western::Chart& chart,
    const western::ReceptionOptions& options = {});

/// 由已建本命盘构建太阳附近状态语义视图。
///
/// 以 `options`（默认 `SolarProximityOptions{}`：日核 17′、焦伤 8°30′、
/// 光束下 17°）调用 `solar_proximities(chart, options)`，生成太阳黄经与
/// 九曜（月、水、金、火、木、土、天、海、冥）的状态名、黄经与最短角距
/// 文本；计算失败时返回带 `solar proximity view` 上下文的错误。不依赖
/// 星历 provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 交点、莉莉丝、其他虚点、尊贵评分或页面。
[[nodiscard]] std::expected<WesternSolarProximityViewModel, std::string>
make_western_solar_proximity_view_model(
    const western::Chart& chart,
    const western::SolarProximityOptions& options = {});

/// 由已建本命盘构建月空亡语义视图。
///
/// 以 `options`（默认 `VoidOfCourseOptions{}`：传统范围、`Perfection`
/// 精确成相口径）调用 `void_of_course_moon(chart, options)`，生成范围/
/// 口径/判定摘要、月亮黄经速度与离星座时间，以及下一/上一相位（星体、
/// 相位与相对星盘时刻天数）与标志文本；计算失败时返回带
/// `void of course view` 上下文的错误。不依赖星历 provider、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含次相位、交点/莉莉丝、
/// 偶然尊贵或页面。
[[nodiscard]] std::expected<WesternVoidOfCourseViewModel, std::string>
make_western_void_of_course_view_model(
    const western::Chart& chart,
    const western::VoidOfCourseOptions& options = {});

/// 由已建本命盘构建十二宫宫头宫神星语义视图。
///
/// 以 `options`（默认 `DignityOptions{}`：多罗修斯三分、埃及界、不把
/// 参与主星计入三分）调用 `house_almutens(chart, options)`，生成十二宫
/// 宫头的星座/度数与并列宫神星文本，以及昼夜与各行星宫神星计数摘要；
/// 计算失败时返回带 `house almuten view` 上下文的错误。不依赖星历
/// provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含宫位/
/// 日主/时主加权、宫神星加重、偶然尊贵或其他宫神星变体。
[[nodiscard]] std::expected<WesternHouseAlmutenViewModel, std::string>
make_western_house_almuten_view_model(
    const western::Chart& chart,
    const western::DignityOptions& options = {});

/// 由已建本命盘构建任意度数（以本命上升黄经调用 `almuten_of_degree`）与
/// 中天（调用 `midheaven_almuten`）宫神星语义视图。
///
/// 以 `options`（默认 `DignityOptions{}`：多罗修斯三分、埃及界、不把
/// 参与主星计入三分）求两点的星座/度数与并列宫神星文本；`summary` 为
/// `宫神星 2 点 · 夜盘`；计算失败时返回带 `degree almuten view`
/// 上下文的错误。不依赖星历 provider、不修改 `Chart`、不改变界面视觉
/// 或既有视图字段；不含宫位/日主/时主加权、宫神星加重、偶然尊贵或
/// 页面。
[[nodiscard]] std::expected<WesternDegreeAlmutenViewModel, std::string>
make_western_degree_almuten_view_model(
    const western::Chart& chart,
    const western::DignityOptions& options = {});

/// 由已建本命盘构建行星喜乐宫语义视图。
///
/// 调用 `planetary_joys(chart)`，生成七古典行星（日、月、水、金、火、
/// 木、土）的传统喜乐宫号、按本命宫头判定的实际落宫与是否在喜乐宫文本，
/// 以及行星数与在喜乐宫数摘要；计算失败时返回带
/// `planetary joy view` 上下文的错误。不依赖星历 provider、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含其他喜乐表差异、昼夜
/// 宗派、hayz、相位或页面。
[[nodiscard]] std::expected<WesternPlanetaryJoyViewModel, std::string>
make_western_planetary_joy_view_model(
    const western::Chart& chart);

/// 由已建本命盘构建古典行星必然尊贵评分语义视图。
///
/// 以 `options`（默认 `DignityOptions{}`：多罗修斯三分、埃及界、不把
/// 参与主星计入三分）调用 `dignity_scores(chart, options)`，生成七古典
/// 行星（日、月、水、金、火、木、土）的 Lilly 必然尊贵总分与游走标志
/// 文本，以及昼夜与最高分摘要；计算失败时返回带 `dignity score view`
/// 上下文的错误。不依赖星历 provider、不修改 `Chart`、不改变界面视觉
/// 或既有视图字段；不含偶然尊贵、宫位/日主/时主、宫神星、互容加分或
/// 页面。
[[nodiscard]] std::expected<WesternDignityScoreViewModel, std::string>
make_western_dignity_score_view_model(
    const western::Chart& chart,
    const western::DignityOptions& options = {});

/// 由已建本命盘构建古典行星定位星链语义视图。
///
/// 调用 `dispositor_chains(chart)`，生成七古典行星（日、月、水、金、火、
/// 木、土）的定位星链文本（自庙星为 `星体 自庙`，其余为 ` → ` 连接并
/// 可在闭环时追加 ` 闭环`）与终点/闭环数摘要；计算失败时返回带
/// `dispositor view` 上下文的错误。不依赖星历 provider、不修改 `Chart`、
/// 不改变界面视觉或既有视图字段；不含外行星、旺/三分/界/十度/宫位或
/// 现代守护定位、解释文本或页面。
[[nodiscard]] std::expected<WesternDispositorViewModel, std::string>
make_western_dispositor_view_model(
    const western::Chart& chart);

/// 由已建本命盘构建古典行星光线传递与收集语义视图。
///
/// 以 `orbs`（默认 `AspectOrbs{}`：合、六合、刑、拱、冲；六个次相位字段
/// 显式赋值时参与）调用 `translations_of_light(chart, orbs)` 与
/// `collections_of_light(chart, orbs)`，生成七古典行星的传递光线（传递者、
/// 源星及相位/角距误差、目标星及相位/角距误差）与收集光线（收集者、
/// 第一/第二星及相位/角距误差）文本；计算失败时返回带
/// `light transfer view` 上下文的错误。不依赖星历 provider、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含象征星/宫主判断、历史/
/// 未来入相搜索、外行星参与或页面。
[[nodiscard]] std::expected<WesternLightTransferViewModel, std::string>
make_western_light_transfer_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs = {});

/// 由已建本命盘构建行星宗派半球（halb）与 hayz 语义视图。
///
/// 调用 `planetary_hayz(chart)`，生成七古典行星（日、月、水、金、火、木、
/// 土）的宗派归属、性别、所在星座、几何高度、地平线上下与 halb/hayz
/// 判定文本，以及昼夜与 halb/hayz 计数摘要；计算失败时返回带
/// `hayz view` 上下文的错误。不依赖星历 provider、不修改 `Chart`、
/// 不改变界面视觉或既有视图字段；不含其他流派差异规则、解释文本或
/// 页面。
[[nodiscard]] std::expected<WesternHayzViewModel, std::string>
make_western_hayz_view_model(
    const western::Chart& chart);

/// 由已建本命盘构建行星黄经相位（oriental/occidental）语义视图。
///
/// 调用 `planetary_phases(chart)`，生成水星、金星、火星、木星、土星
/// （`bodies` 顺序）相对太阳的东出/西入/未定相位、归一黄经与顺行角距
/// 文本，以及太阳黄经与三类计数摘要；计算失败时返回带
/// `planetary phase view` 上下文的错误。不依赖星历 provider、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含太阳、月亮盈亏、外行星、
/// 虚点、升落/赤纬、行星吉凶极性或页面。
[[nodiscard]] std::expected<WesternPlanetaryPhaseViewModel, std::string>
make_western_planetary_phase_view_model(
    const western::Chart& chart);

/// 由已建本命盘构建古典行星偶然尊贵评分语义视图。
///
/// 以 `options`（默认 `AccidentalDignityOptions{}`：Lilly 日核/焦伤/
/// 光束下阈值、计入吉/凶星部分相成相与火土夹宫）调用
/// `accidental_dignities(chart, options)`，生成七古典行星（日、月、水、
/// 金、火、木、土）的宫位、总分与已命中分项（分项名、带符号权重与部分
/// 相成相见证星）文本；计算失败时返回带 `accidental dignity view`
/// 上下文的错误。不依赖星历 provider、不修改 `Chart`、不改变界面视觉
/// 或既有视图字段；不含宫位/日主/时主加权、宫神星、星历层节点/恒星
/// 合相扩展或页面。
[[nodiscard]] std::expected<WesternAccidentalDignityViewModel, std::string>
make_western_accidental_dignity_view_model(
    const western::Chart& chart,
    const western::AccidentalDignityOptions& options = {});

/// 由星历 provider 与已建本命盘构建星历层偶然尊贵扩展语义视图。
///
/// 以显式 `NodeModel::TrueNode` 调用
/// `accidental_dignities_with_ephemeris(provider, chart,
/// NodeModel::TrueNode, options)`（默认
/// `EphemerisAccidentalDignityOptions{}`：节点合相 1°、Regulus 6°、
/// Spica 5°、Algol 5°），生成七古典行星的宫位/总分/分项文本与节点、三颗
/// 固定恒星黄经；`summary` 以 `星历偶然` 开头；计算失败时返回带
/// `ephemeris accidental dignity view` 上下文的错误。需要 provider 成功
/// 计算交点与固定恒星位置；不修改 `Chart`、不改变界面视觉或既有视图
/// 字段；不含宫位/日主/时主、宫神星或页面。
[[nodiscard]] std::expected<WesternEphemerisAccidentalDignityViewModel,
                             std::string>
make_western_ephemeris_accidental_dignity_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::EphemerisAccidentalDignityOptions& options = {});

/// 由已建本命盘构建古典行星尊贵合计语义视图。
///
/// 以 `options`（默认 `DignityTotalOptions{}`：Lilly 必然尊贵、计入同
/// 类型双向互容与默认偶然尊贵选项）调用 `dignity_totals(chart,
/// options)`，生成七古典行星（日、月、水、金、火、木、土）的必然、
/// 互容、偶然与合计分数文本及最高分摘要；计算失败时返回带
/// `dignity total view` 上下文的错误。不依赖星历 provider、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含宫位/日主/时主、宫神星、
/// 星历层节点/恒星合相扩展、互容细节或页面。
[[nodiscard]] std::expected<WesternDignityTotalViewModel, std::string>
make_western_dignity_total_view_model(
    const western::Chart& chart,
    const western::DignityTotalOptions& options = {});

/// 由星历 provider 与已建本命盘构建星历层尊贵合计语义视图。
///
/// 以显式 `NodeModel::TrueNode` 调用
/// `dignity_totals_with_ephemeris(provider, chart,
/// NodeModel::TrueNode, options)`（默认 `EphemerisDignityTotalOptions{}`：
/// 节点合相 1°、Regulus 6°、Spica 5°、Algol 5°），生成七古典行星的
/// 必然/互容/偶然/合计文本与最高分行星摘要；`summary` 以 `星历合计`
/// 开头；计算失败时返回带 `ephemeris dignity total view` 上下文的错误。
/// 需要 provider 成功计算交点与固定恒星位置；不修改 `Chart`、不改变
/// 界面视觉或既有视图字段；不含宫位/日主/时主、宫神星加重或页面。
[[nodiscard]] std::expected<WesternEphemerisDignityTotalViewModel,
                             std::string>
make_western_ephemeris_dignity_total_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::EphemerisDignityTotalOptions& options = {});

/// 由已建本命盘构建古典行星夹宫与吉星围合语义视图。
///
/// 以 `options`（默认 `BesiegementOptions{}`：容许度 12°）调用
/// `besiegements(chart, options)` 与 `benefic_besiegements(chart,
/// options)`，生成凶星夹宫（目标位于火星与土星之间）与吉星围合（目标
/// 位于金星与木星之间）的目标、前后夹持星、角距与条数摘要；计算失败时
/// 返回带 `besiegement view` 上下文的错误。不依赖星历 provider、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含光线围攻、围攻虐待、
/// 吉星解救、同星座/最近邻限制或页面。
[[nodiscard]] std::expected<WesternBesiegementViewModel, std::string>
make_western_besiegement_view_model(
    const western::Chart& chart,
    const western::BesiegementOptions& options = {});

/// 由已建本命盘构建古典行星光线围攻语义视图。
///
/// 以 `options`（默认 `RayBesiegementOptions{}`：合 8°、刑 7°、冲 8°）
/// 调用 `ray_besiegements(chart, options)`，生成目标从凶星（火星/土星）
/// 以合/刑/冲分离并向另一凶星以合/刑/冲入相的目标、相位、凶星与角距
/// 文本；计算失败时返回带 `ray besiegement view` 上下文的错误。不依赖
/// 星历 provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 身体围困、围攻虐待、吉星解救、未来/历史入相搜索或页面。
[[nodiscard]] std::expected<WesternRayBesiegementViewModel, std::string>
make_western_ray_besiegement_view_model(
    const western::Chart& chart,
    const western::RayBesiegementOptions& options = {});

/// 由已建本命盘构建 al-Biruni 星座层面身体围困语义视图。
///
/// 以 `options`（默认 `AlBiruniBesiegementOptions{}`：夹持星对为凶星
/// 火星/土星）调用 `al_biruni_besiegements(chart, options)`，生成目标、
/// 围困类型（`同星座`/`相邻星座`）、前后夹持星与角距文本；`summary`
/// 为 `al-Biruni 围困 N 条 · 凶星/吉星`；计算失败时返回带
/// `al-Biruni besiegement view` 上下文的错误。不依赖星历 provider、
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含光线围困、救应/
/// 解除、距离容差、偶然尊贵或页面。
[[nodiscard]] std::expected<WesternAlBiruniBesiegementViewModel, std::string>
make_western_al_biruni_besiegement_view_model(
    const western::Chart& chart,
    const western::AlBiruniBesiegementOptions& options = {});

/// 由已建本命盘构建 al-Biruni 光线围困语义视图。
///
/// 以 `options`（默认 `AlBiruniRayBesiegementOptions{}`：夹持星对为凶星
/// 火星/土星，六合容许度 6°、刑容许度 7°）调用
/// `al_biruni_ray_besiegements(chart, options)`，生成目标、相位中文名、
/// 前/后夹持星与有向黄经差文本；`summary` 为 `al-Biruni 光线围困 N 条
/// · 凶星/吉星`；计算失败时返回带 `al-Biruni ray besiegement view`
/// 上下文的错误。不依赖星历 provider、不修改 `Chart`、不改变界面视觉或
/// 既有视图字段；不含身体围困、入相/出相、Sahl 口径、救应/解除或页面。
[[nodiscard]] std::expected<WesternAlBiruniRayBesiegementViewModel,
                             std::string>
make_western_al_biruni_ray_besiegement_view_model(
    const western::Chart& chart,
    const western::AlBiruniRayBesiegementOptions& options = {});

/// 由已建本命盘构建围困干预语义视图。
///
/// 以 `options`（默认 `EnclosureInterventionOptions{}`：夹持星对为凶星
/// 火星/土星、干预容许度 7°）调用 `enclosure_interventions(chart,
/// options)`，生成目标、干预星、相位中文名、光线落点黄经、有向偏移与
/// 绝对偏差文本；`summary` 为 `围困干预 N 条 · 凶星/吉星`；计算失败时
/// 返回带 `enclosure intervention view` 上下文的错误。不依赖星历
/// provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含围困
/// 判定、遏制、围攻虐待或页面。
[[nodiscard]] std::expected<WesternEnclosureInterventionViewModel,
                             std::string>
make_western_enclosure_intervention_view_model(
    const western::Chart& chart,
    const western::EnclosureInterventionOptions& options = {});

/// 由已建本命盘构建遏制语义视图。
///
/// 调用 `containments(chart)`，生成目标、包围星、目标星座、前后相邻星座
/// 及对应相位中文名文本；`summary` 为 `遏制 N 条`；计算失败时返回带
/// `containment view` 上下文的错误。不依赖星历 provider、不修改 `Chart`、
/// 不改变界面视觉或既有视图字段；不含干预检查、其他围攻口径、评分或
/// 页面。
[[nodiscard]] std::expected<WesternContainmentViewModel, std::string>
make_western_containment_view_model(const western::Chart& chart);

/// 由已建本命盘构建围攻虐待语义视图。
///
/// 以 `options`（默认 `UnmitigatedBesiegementOptions{}`：夹持星对为凶星
/// 火星/土星、身体围困容许度 12°、干预容许度 7°）调用
/// `unmitigated_besiegements(chart, options)`，生成目标、`夹宫`/`围合`、
/// 前后夹持星与各自角距文本；`summary` 为 `围攻虐待 N 条 · 凶星/吉星`；
/// 计算失败时返回带 `unmitigated besiegement view` 上下文的错误。不依赖
/// 星历 provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 光线围困、遏制、救应/解除、评分或页面。
[[nodiscard]] std::expected<WesternUnmitigatedBesiegementViewModel,
                             std::string>
make_western_unmitigated_besiegement_view_model(
    const western::Chart& chart,
    const western::UnmitigatedBesiegementOptions& options = {});

/// 由已建本命盘构建映点与对映点位置语义视图。
///
/// 调用 `antiscion_positions(chart)`，生成十曜、上升、中天的源黄经、
/// 映点/对映点黄经、星座与落宫文本；`summary` 为 `映点位置 N 点`；计算
/// 失败时返回带 `antiscion position view` 上下文的错误。不依赖星历
/// provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含映点
/// 接触、映点相位、宫头映点、赤纬或页面。
[[nodiscard]] std::expected<WesternAntiscionPositionViewModel,
                             std::string>
make_western_antiscion_position_view_model(
    const western::Chart& chart);

/// 由已建本命盘构建映点直接接触语义视图。
///
/// 以 `options`（默认 `AntiscionContactOptions{}`：容许度 1°）调用
/// `antiscion_contacts(chart, options)`，生成第一/第二锚点、`映点`/
/// `对映点`、`接触`、反射黄经与圆周偏差文本；`summary` 为
/// `映点接触 N 条 · 容许 X.XXX°`；计算失败时返回带
/// `antiscion contact view` 上下文的错误。不依赖星历 provider、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含映点位置、映点相位、
/// 宫头映点、赤纬或页面。
[[nodiscard]] std::expected<WesternAntiscionContactViewModel,
                             std::string>
make_western_antiscion_contact_view_model(
    const western::Chart& chart,
    const western::AntiscionContactOptions& options = {});

/// 由已建本命盘构建赤纬位置语义视图。
///
/// 调用 `declination_positions(chart)`，生成十曜、上升、中天的源黄经、
/// 黄纬与赤道赤纬文本；`summary` 为 `赤纬位置 12 点`；计算失败时返回带
/// `declination position view` 上下文的错误。不依赖星历 provider、不
/// 修改 `Chart`、不改变界面视觉或既有视图字段；不含赤纬平行/反平行、
/// 宫头赤纬、宫头赤纬相位或页面。
[[nodiscard]] std::expected<WesternDeclinationPositionViewModel,
                             std::string>
make_western_declination_position_view_model(
    const western::Chart& chart);

/// 由已建本命盘构建赤纬平行/反平行语义视图。
///
/// 以 `options`（默认 `DeclinationAspectOptions{}`：容许度 1.2°）调用
/// `declination_aspects(chart, options)`，生成第一/第二锚点、
/// `平行`/`反平行`、两侧赤纬与偏差文本；`summary` 为
/// `赤纬相位 N 条 · 容许 X.XXX°`；计算失败时返回带
/// `declination aspect view` 上下文的错误。不依赖星历 provider、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含赤纬位置、宫头赤纬、
/// 宫头赤纬相位或页面。
[[nodiscard]] std::expected<WesternDeclinationAspectViewModel,
                             std::string>
make_western_declination_aspect_view_model(
    const western::Chart& chart,
    const western::DeclinationAspectOptions& options = {});

/// 由已建本命盘构建宫头映点与对映点位置语义视图。
///
/// 调用 `house_cusp_antiscia(chart)`，生成十二宫头的源黄经、映点/对映点
/// 黄经、星座与落宫文本；`summary` 为 `宫头映点 12 宫`；计算失败时返回
/// 带 `house cusp antiscion view` 上下文的错误。不依赖星历 provider、
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含宫头接触、
/// 宫头映点相位、宫头赤纬或页面。
[[nodiscard]] std::expected<WesternHouseCuspAntiscionViewModel,
                             std::string>
make_western_house_cusp_antiscion_view_model(
    const western::Chart& chart);

/// 由已建本命盘构建宫头赤纬位置语义视图。
///
/// 调用 `house_cusp_declinations(chart)`，生成十二宫头的源黄经与赤道
/// 赤纬文本；`summary` 为 `宫头赤纬 12 宫`；计算失败时返回带
/// `house cusp declination view` 上下文的错误。不依赖星历 provider、
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含宫头赤纬相位、
/// 宫头映点或页面。
[[nodiscard]] std::expected<WesternHouseCuspDeclinationViewModel,
                             std::string>
make_western_house_cusp_declination_view_model(
    const western::Chart& chart);

/// 由已建本命盘构建宫头赤纬相位语义视图。
///
/// 以 `options`（默认 `HouseCuspDeclinationAspectOptions{}`：容许度
/// 1.2°）调用 `house_cusp_declination_aspects(chart, options)`，生成
/// 宫号、锚点、`平行`/`反平行`、两侧赤纬与偏差文本；`summary` 为
/// `宫头赤纬相位 N 条 · 容许 X.XXX°`；计算失败时返回带
/// `house cusp declination aspect view` 上下文的错误。不依赖星历
/// provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含宫头
/// 赤纬位置、宫头映点或页面。
[[nodiscard]] std::expected<WesternHouseCuspDeclinationAspectViewModel,
                             std::string>
make_western_house_cusp_declination_aspect_view_model(
    const western::Chart& chart,
    const western::HouseCuspDeclinationAspectOptions& options = {});

/// 由已建本命盘求映点/对映点相位语义视图。
///
/// 以默认 `AntiscionAspectOptions{}`（五项主相位默认容许度）调用
/// `antiscion_aspects(chart, options)`，按有序锚点对、`映点`/`对映点` 与
/// 相位生成文本；`summary` 为 `映点相位 N 条`；计算失败时返回带
/// `antiscion aspect view` 上下文的错误。不依赖星历 provider、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含映点位置、直接接触、
/// 宫头映点相位或页面。
[[nodiscard]] std::expected<WesternAntiscionAspectViewModel,
                             std::string>
make_western_antiscion_aspect_view_model(
    const western::Chart& chart,
    const western::AntiscionAspectOptions& options = {});

/// 由已建本命盘求宫头映点/对映点相位语义视图。
///
/// 以默认 `HouseCuspAntiscionAspectOptions{}`（五项主相位默认容许度）
/// 调用 `house_cusp_antiscion_aspects(chart, options)`，按宫头、锚点、
/// `映点`/`对映点` 与相位生成文本；`summary` 为 `宫头映点相位 N 条`；
/// 计算失败时返回带 `house cusp antiscion aspect view` 上下文的错误。
/// 不依赖星历 provider、不修改 `Chart`、不改变界面视觉或既有视图字段；
/// 不含宫头映点位置、锚点映点相位或页面。
[[nodiscard]] std::expected<WesternHouseCuspAntiscionAspectViewModel,
                             std::string>
make_western_house_cusp_antiscion_aspect_view_model(
    const western::Chart& chart,
    const western::HouseCuspAntiscionAspectOptions& options = {});

/// 由已建本命盘求古典特殊度数语义视图。
///
/// 调用 `special_degree_positions(chart)`，按十曜、上升与中天顺序生成
/// 源黄经、星座/度数与 `陷度`/`慢病`/`增福` 标记文本；`summary` 为
/// `特殊度数 N 点`；计算失败时返回带 `special degree view` 上下文的
/// 错误。不依赖星历 provider、不修改 `Chart`、不改变界面视觉或既有
/// 视图字段；不含解释文本、吉凶或页面。
[[nodiscard]] std::expected<WesternSpecialDegreeViewModel,
                             std::string>
make_western_special_degree_view_model(
    const western::Chart& chart);

/// 由已建本命盘与目标时刻构建中世纪小限整盘旋转点语义视图。
///
/// 以 `options`（默认 `MedievalProfectionOptions{}`：365.2422 天/年、
/// 从本命上升起、顺行）调用 `medieval_profection_at` 求目标年龄与累计
/// 位移，并调用 `medieval_profection_points(chart, target_jd_tdb,
/// options)` 求十曜、上升与中天的旋转点；`summary` 含点数、目标年龄与
/// 累计位移；`points` 按 `ChartPoint` 枚举序保存本命与推进黄经文本；
/// 计算失败时返回带 `medieval profection points view` 上下文的错误。
/// 不依赖星历 provider、不修改 `Chart`、不改变界面视觉或既有视图字段；
/// 不含宫头旋转、其他锚点、整宫序号或页面。
[[nodiscard]] std::expected<WesternMedievalProfectionPointsViewModel,
                             std::string>
make_western_medieval_profection_points_view_model(
    const western::Chart& chart, double target_jd_tdb,
    const western::MedievalProfectionOptions& options = {});

/// 由已建本命盘构建中世纪小限上升/中天精确相位搜索语义视图。
///
/// 以 `options`（默认 `MedievalProfectionAspectOptions{}`：365.2422
/// 天/年、上限 100 岁、本命上升起、顺行）调用
/// `medieval_profection_angle_aspects(chart, options)`，生成年龄、目标
/// 点、相位名与推进黄经文本；`summary` 含条数与年龄范围；计算失败时
/// 返回带 `medieval profection angle aspect view` 上下文的错误。不依赖
/// 星历 provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 星体目标、其他虚点/中点或页面。
[[nodiscard]] std::expected<
    WesternMedievalProfectionAngleAspectViewModel, std::string>
make_western_medieval_profection_angle_aspect_view_model(
    const western::Chart& chart,
    const western::MedievalProfectionAspectOptions& options = {});

/// 由已建本命盘构建中世纪小限行星目标精确相位搜索语义视图。
///
/// 以 `options`（默认 `MedievalProfectionAspectOptions{}`：365.2422
/// 天/年、上限 100 岁、本命上升起、顺行）调用
/// `medieval_profection_aspects(chart, options)`，按星体中文名、相位名、
/// 年龄与推进黄经生成文本；`summary` 含条数与年龄范围；计算失败时返回
/// 带 `medieval profection aspect view` 上下文的错误。不依赖星历
/// provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含角点、
/// 福点/精神点、赫尔墨斯点或页面。
[[nodiscard]] std::expected<WesternMedievalProfectionAspectViewModel,
                             std::string>
make_western_medieval_profection_aspect_view_model(
    const western::Chart& chart,
    const western::MedievalProfectionAspectOptions& options = {});

/// 由已建本命盘构建中世纪小限福点/精神点精确相位搜索语义视图。
///
/// 以 `options`（默认 `MedievalProfectionAspectOptions{}`：365.2422
/// 天/年、上限 100 岁、本命上升起、顺行）调用
/// `medieval_profection_lot_aspects(chart, options)`，经 `lot_name`、
/// `aspect_name` 生成年龄、目标点、相位名与推进黄经文本；`summary` 含
/// 条数与年龄范围；需要福点/精神点所需的太阳、月亮、上升、地球定向、
/// 真黄赤交角与地点；计算失败时返回带
/// `medieval profection lot aspect view` 上下文的错误。不依赖星历
/// provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含其他
/// 赫尔墨斯点、星体/角度目标或页面。
[[nodiscard]] std::expected<WesternMedievalProfectionLotAspectViewModel,
                             std::string>
make_western_medieval_profection_lot_aspect_view_model(
    const western::Chart& chart,
    const western::MedievalProfectionAspectOptions& options = {});

/// 由已建本命盘构建中世纪小限七赫尔墨斯点精确相位搜索语义视图。
///
/// 以 `options`（默认 `MedievalProfectionAspectOptions{}`：365.2422
/// 天/年、上限 100 岁、本命上升起、顺行）调用
/// `medieval_profection_hermetic_lot_aspects(chart, options)`，经
/// `lot_name`、`aspect_name` 生成年龄、目标点、相位名与推进黄经文本；
/// `summary` 含条数与年龄范围；需要七赫尔墨斯点所需的七古典行星、上升、
/// 宫头、地球定向、真黄赤交角与地点；计算失败时返回带
/// `medieval profection hermetic lot aspect view` 上下文的错误。不依赖
/// 星历 provider、不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 其他阿拉伯点、星体/角度目标或页面。
[[nodiscard]] std::expected<
    WesternMedievalProfectionHermeticLotAspectViewModel, std::string>
make_western_medieval_profection_hermetic_lot_aspect_view_model(
    const western::Chart& chart,
    const western::MedievalProfectionAspectOptions& options = {});

/// 由已建西洋盘与谐波数构建泛音盘语义视图。
///
/// 以 `harmonic`（默认 5，须为 1..360 的整数）与 `options`（默认
/// `HarmonicChartOptions{}`，即 `AspectOrbs` 主要五项默认容许度）调用
/// `build_harmonic_chart(chart, harmonic, options)`，读取谐波后的十二
/// 锚点黄经与相位；`summary` 含谐波数、锚点数与相位数；`entries` 保存
/// 本命与泛音黄经文本；`aspects` 保存锚点间相位文本；计算失败时返回
/// 带 `harmonic chart view` 上下文的错误。不调用星历、不修改 `Chart`、
/// 不改变界面视觉或既有视图字段；不含宫头、星座、落宫、含义解释或页面。
[[nodiscard]] std::expected<WesternHarmonicChartViewModel, std::string>
make_western_harmonic_chart_view_model(
    const western::Chart& chart,
    std::uint32_t harmonic = 5,
    const western::HarmonicChartOptions& options = {});

/// 由已建西洋盘构建中点表语义视图。
///
/// 调用 `chart_midpoints(chart)` 求十曜、上升与中天两两组合的 66 对中点
/// 轴，读取每对的直接短弧中点与 180° 对点的黄经、星座度分与按本命宫头
/// 判定的落宫；`summary` 含对数与锚点数；`entries` 保存中点轴文本；
/// 计算失败时返回带 `midpoint chart view` 上下文的错误。不调用星历、
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含中点相位、中点与
/// 中点相位、90°盘/折叠盘/中点树、扩展中点或页面。
[[nodiscard]] std::expected<WesternMidpointViewModel, std::string>
make_western_midpoint_view_model(const western::Chart& chart);

/// 由已建西洋盘与中点相位选项构建中点相位语义视图。
///
/// 调用 `midpoint_aspects(chart, options)`（默认 `MidpointAspectOptions{}`：
/// `orb_deg=1.5`、`include_opposite=false`，即仅 direct 短弧中点）求
/// 66 个独立中点对第三锚点的五个主相位，经 `midpoint_anchor_name`、
/// `aspect_name` 生成组成锚点、相位名、触发锚点、极点、中点黄经、分离角
/// 与容许度文本；`summary` 含条数与采用容许度（`include_opposite=true`
/// 时追加 ` · 含对点`）；`entries_text` 以 ` · ` 连接；计算失败时返回
/// 带 `midpoint aspect view` 上下文的错误。不调用星历、不修改 `Chart`、
/// 不改变界面视觉或既有视图字段；不含中点与中点相位、扩展中点相位、
/// 90°盘/折叠盘/中点树或页面。
[[nodiscard]] std::expected<WesternMidpointAspectViewModel, std::string>
make_western_midpoint_aspect_view_model(
    const western::Chart& chart,
    const western::MidpointAspectOptions& options = {});

/// 由已建西洋盘构建扩展中点表语义视图。
///
/// 调用 `chart_midpoints_extended(chart)` 求含七赫尔墨斯点的 19 个锚点
/// （十曜、上升、中天与福点、精神点、爱欲点、必然点、勇气点、胜利点、
/// 复仇点）两两组合的 171 对中点轴，按 `extended_midpoint_anchor_name`、
/// `sign_degree_text` 生成直接短弧中点与 180° 对点的黄经、星座度分与落宫
/// 文本；`summary` 含对数与锚点数；`entries_text` 以 ` · ` 连接；计算
/// 失败时返回带 `extended midpoint view` 上下文的错误。需要 `hermetic_lots`
/// 的全部输入前提；不调用星历、不修改 `Chart`、不改变界面视觉或既有
/// 视图字段；不含扩展中点相位、中点与中点相位、90°盘/折叠盘/中点树或
/// 页面。
[[nodiscard]] std::expected<WesternExtendedMidpointViewModel, std::string>
make_western_extended_midpoint_view_model(
    const western::Chart& chart);

/// 由已建西洋盘与中点相位选项构建扩展中点相位语义视图。
///
/// 调用 `midpoint_aspects_extended(chart, options)`（默认
/// `MidpointAspectOptions{}`：`orb_deg=1.5`、`include_opposite=false`，
/// 即仅 direct 短弧中点）求 19 个扩展锚点所成 171 个独立中点对第三扩展
/// 锚点的五个主相位，经 `extended_midpoint_anchor_name`、`aspect_name`
/// 生成组成锚点、相位名、触发锚点、极点、中点黄经、分离角与容许度文本；
/// `summary` 含条数与采用容许度（`include_opposite=true` 时追加
/// ` · 含对点`）；`entries_text` 以 ` · ` 连接；计算失败时返回带
/// `extended midpoint aspect view` 上下文的错误。需要 `hermetic_lots`
/// 的全部输入前提；不调用星历、不修改 `Chart`、不改变界面视觉或既有
/// 视图字段；不含中点与中点相位、扩展中点与中点相位、90°盘/折叠盘/
/// 中点树或页面。
[[nodiscard]] std::expected<WesternExtendedMidpointAspectViewModel,
                             std::string>
make_western_extended_midpoint_aspect_view_model(
    const western::Chart& chart,
    const western::MidpointAspectOptions& options = {});

/// 由已建西洋盘与中点与中点相位选项构建中点与中点相位语义视图。
///
/// 调用 `midpoint_to_midpoint_aspects(chart, options)`（默认
/// `MidpointToMidpointAspectOptions{}`：`orb_deg=1.5`、
/// `exclude_shared_anchors=false`、`include_opposite=false`）求 12 锚点
/// 所成 66 个独立中点之间两两的五主相位，经 `midpoint_anchor_name`、
/// `aspect_name` 生成两个中点组成锚点、相位名、极点标记、两中点黄经、
/// 间隔角与容许度文本；`summary` 含条数与采用容许度（
/// `include_opposite=true` 时追加 ` · 含对点`，`exclude_shared_anchors=true`
/// 时追加 ` · 排除共锚`）；`entries_text` 以 ` · ` 连接；计算失败时返回
/// 带 `midpoint to midpoint aspect view` 上下文的错误。不调用星历、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含扩展中点与中点相位、宫头/
/// 虚点锚点、次相位、90°盘/折叠盘/中点树或页面。
[[nodiscard]] std::expected<WesternMidpointToMidpointAspectViewModel,
                             std::string>
make_western_midpoint_to_midpoint_aspect_view_model(
    const western::Chart& chart,
    const western::MidpointToMidpointAspectOptions& options = {});

/// 由已建西洋盘与扩展中点间相位选项构建扩展中点与中点相位语义视图。
///
/// 调用 `midpoint_to_midpoint_aspects_extended(chart, options)`（默认
/// `MidpointToMidpointAspectOptions{}`：`orb_deg=1.5`、
/// `exclude_shared_anchors=false`、`include_opposite=false`）求 19 个
/// 扩展锚点所成 171 个独立中点之间两两的五主相位，经
/// `extended_midpoint_anchor_name`、`aspect_name` 生成两个扩展中点组成
/// 锚点、相位名、极点标记、两中点黄经、间隔角与容许度文本；`summary`
/// 含条数与采用容许度（`include_opposite=true` 时追加 ` · 含对点`，
/// `exclude_shared_anchors=true` 时追加 ` · 排除共锚`）；`entries_text`
/// 以 ` · ` 连接；计算失败时返回带
/// `extended midpoint to midpoint aspect view` 上下文的错误。需要
/// `hermetic_lots` 的全部输入前提；不调用星历、不修改 `Chart`、不改变
/// 界面视觉或既有视图字段；不含 12 锚点中点间相位、次相位、宫头/虚点
/// 锚点、90°盘/折叠盘/中点树或页面。
[[nodiscard]] std::expected<
    WesternExtendedMidpointToMidpointAspectViewModel, std::string>
make_western_extended_midpoint_to_midpoint_aspect_view_model(
    const western::Chart& chart,
    const western::MidpointToMidpointAspectOptions& options = {});

/// 由已建西洋盘与 90°盘选项构建 90°盘与中点树语义视图。
///
/// 调用 `dial90(chart, options)`（默认 `Dial90Options{}`：`orb_deg=1.0`）
/// 求十二锚点的 90°盘位置、硬相位接触与按焦点分组的中点树；`summary`
/// 含锚点数、接触数、图像数与容许度；`entries` 保存黄经与盘位文本；
/// `contacts` 保存接触文本；`midpoint_tree` 保存焦点对中点对的图像文本；
/// 计算失败时返回带 `dial 90 view` 上下文的错误。不调用星历、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含 45°/22.5°盘、对点独立
/// 相位、中点与中点相位或页面。
[[nodiscard]] std::expected<WesternDial90ViewModel, std::string>
make_western_dial90_view_model(
    const western::Chart& chart,
    const western::Dial90Options& options = {});

/// 由已建西洋盘与折叠盘选项构建 45°/22.5° 折叠盘与中点树语义视图。
///
/// 以 `dial`（默认 `MidpointDialKind::FortyFive`，可显式传
/// `TwentyTwoPointFive`）与 `options`（默认 `MidpointDialOptions{}`：
/// `orb_deg=1.0`）调用 `midpoint_dial(chart, dial, options)`，求十二锚点
/// 的盘位、数值精确角接触与按焦点分组的中点树；`summary` 含盘名、锚点数、
/// 接触数、图像数与容许度；`entries` 保存黄经与盘位文本；`contacts` 保存
/// 接触数值文本（不使用相位名）；`midpoint_tree` 保存焦点对中点对的图像
/// 文本；计算失败时返回带 `folded dial view` 上下文的错误。不调用星历、
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含 90°盘、360°/其他
/// 模数、对点独立相位、中点与中点相位或页面。
[[nodiscard]] std::expected<WesternFoldedDialViewModel, std::string>
make_western_folded_dial_view_model(
    const western::Chart& chart,
    western::MidpointDialKind dial =
        western::MidpointDialKind::FortyFive,
    const western::MidpointDialOptions& options = {});

/// 由已建西洋盘与 90°盘选项构建扩展 90°盘与中点树语义视图。
///
/// 调用 `dial90_extended(chart, options)`（默认 `Dial90Options{}`：
/// `orb_deg=1.0`）求 19 个扩展锚点（十曜、上升、中天与七赫尔墨斯点）的
/// 90°盘位置、硬相位接触与按焦点分组的中点树，经
/// `extended_midpoint_anchor_name`、`aspect_name` 生成文本；`summary`
/// 含锚点数、接触数、图像数与容许度；`entries` 保存黄经与盘位文本；
/// `contacts` 保存接触文本；`midpoint_tree` 保存焦点对中点对的图像文本；
/// 计算失败时返回带 `extended dial 90 view` 上下文的错误。需要
/// `hermetic_lots` 的全部输入前提；不调用星历、不修改 `Chart`、不改变
/// 界面视觉或既有视图字段；不含 12 锚点 90°盘、45°/22.5°盘或页面。
[[nodiscard]] std::expected<WesternExtendedDial90ViewModel, std::string>
make_western_extended_dial90_view_model(
    const western::Chart& chart,
    const western::Dial90Options& options = {});

/// 由已建西洋盘与折叠盘选项构建扩展 45°/22.5° 折叠盘与中点树语义视图。
///
/// 以 `dial`（默认 `FortyFive`，可显式传 `TwentyTwoPointFive`）与
/// `options`（默认 `MidpointDialOptions{}`：`orb_deg=1.0`）调用
/// `midpoint_dial_extended(chart, dial, options)`，求 19 个扩展锚点的
/// 盘位、数值精确角接触与按焦点分组的中点树，经
/// `extended_midpoint_anchor_name` 生成文本；`summary` 含盘名、锚点数、
/// 接触数、图像数与容许度；`entries` 保存黄经与盘位文本；`contacts` 保存
/// 接触数值文本（不使用相位名）；`midpoint_tree` 保存焦点对中点对的图像
/// 文本；计算失败时返回带 `extended folded dial view` 上下文的错误。需要
/// `hermetic_lots` 的全部输入前提；不调用星历、不修改 `Chart`、不改变
/// 界面视觉或既有视图字段；不含 12 锚点折叠盘、90°盘或页面。
[[nodiscard]] std::expected<WesternExtendedFoldedDialViewModel,
                             std::string>
make_western_extended_folded_dial_view_model(
    const western::Chart& chart,
    western::MidpointDialKind dial =
        western::MidpointDialKind::FortyFive,
    const western::MidpointDialOptions& options = {});

/// 由星历 provider 与已建本命盘构建龙首盘语义视图。
///
/// 以显式 `NodeModel::TrueNode` 调用
/// `build_draconic_chart(provider, chart, NodeModel::TrueNode)`，读取
/// 节点黄经与平移后的十曜、上升/中天黄经；`summary` 含节点取法、北交点
/// 黄经与锚点数；`entries` 保存本命与龙首黄经文本；计算失败时返回带
/// `draconic chart view` 上下文的错误。需要 provider 的月球交点计算成功；
/// 不修改 `Chart`、不改变界面视觉或既有视图字段；不含宫头、星座、落宫、
/// 相位或页面。
[[nodiscard]] std::expected<WesternDraconicChartViewModel, std::string>
make_western_draconic_chart_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart);

/// 由本命盘构建恒星黄道（ayanamsa）语义视图。
///
/// 以显式 `system`（默认 Fagan/Bradley）与 `kind`（默认真，适用于热带
/// 真位置输入）调用 `sidereal_chart(chart, system, kind)`（十曜黄经/
/// 速度、上升/中天与十二宫头按 `normalize(tropical - ayanamsa)` 转换），
/// 记录 ayanamsa 与速度，并为 12 个 `ChartPoint` 锚点生成本命/恒星黄经
/// 文本；错误带 `sidereal chart view` 上下文；不调用星历、不修改
/// `Chart`、不改变界面视觉或既有视图字段；不含页面、盘种或
/// `ChartOptions::sidereal` 应用输入。
[[nodiscard]] std::expected<WesternSiderealChartViewModel, std::string>
make_western_sidereal_chart_view_model(
    const western::Chart& chart,
    qizheng::AyanamsaSystem system =
        qizheng::AyanamsaSystem::FaganBradley,
    qizheng::AyanamsaKind kind =
        qizheng::AyanamsaKind::True);

/// 由已建本命盘与 provider 构建 Spica 定义动态 ayanamsa 恒星黄道盘视图。
///
/// 以 `spica_sidereal_chart(provider, chart)` 换算整盘，按 `ChartPoint`
/// 顺序生成 12 条 `锚点 本命 X° 恒星 Y°` 文本与
/// `恒星黄道 · Spica 定义 · 黄经偏移 N.NNN° · 12 锚点` 摘要；失败返回带
/// `spica sidereal chart view` 上下文的错误。只读；不依赖应用界面、不修改
/// `Chart`、不改变既有恒星黄道（system/kind）视图。
[[nodiscard]] std::expected<WesternSpicaSiderealChartViewModel, std::string>
make_western_spica_sidereal_chart_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart);

/// 由已建本命盘、provider、固定恒星与指定恒星黄经构建通用星位定义恒星
/// 黄道盘视图。
///
/// 以 `star_sidereal_chart(provider, star, sidereal_longitude_deg, chart)`
/// 换算整盘，回显 `star` 与 `sidereal_longitude_deg`，按 `ChartPoint` 顺序
/// 生成 12 条 `锚点 本命 X° 恒星 Y°` 文本与
/// `恒星黄道 · <星名> 定义 N.NNN° · 黄经偏移 N.NNN° · 12 锚点` 摘要；
/// 失败返回带 `star defined sidereal chart view` 上下文的错误。只读、
/// 不修改 `Chart`、不改变既有 Spica 或 system/kind 恒星黄道视图；本函数
/// 为参数化视图（无固定默认恒星/黄经），主程序不自动构建它、不新增 LAP
/// 状态，由调用方或测试显式调用。
[[nodiscard]] std::expected<WesternStarDefinedSiderealChartViewModel, std::string>
make_western_star_defined_sidereal_chart_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    western::FixedStar star,
    double sidereal_longitude_deg);

/// 由星历 provider、本命盘与命名动态 ayanamsa 构建恒星黄道盘视图。
///
/// 以 `named_dynamic_sidereal_chart(provider, chart, ayanamsa)` 换算整盘，
/// 回显 `ayanamsa`、`ayanamsa_deg` 与 TDB ±0.5 天速度，按 `ChartPoint`
/// 顺序生成 12 条 `锚点 本命 X° 恒星 Y°` 文本与 `恒星黄道 · <名称> 定义 ·
/// 黄经偏移 N.NNN° · 12 锚点` 摘要；失败返回带
/// `named dynamic sidereal chart view` 上下文的错误。只读、不修改
/// `Chart`、不改变既有 Spica/通用星定义/system-kind 视图；主程序在
/// `--dynamic-ayanamsa` 启用时构建并写入
/// `WesternViewModel::named_dynamic_sidereal_chart`，并暴露只读 LAP
/// `state.named_dynamic_sidereal_chart` 与 `_list`；不改变界面视觉。
[[nodiscard]] std::expected<WesternNamedDynamicSiderealChartViewModel, std::string>
make_western_named_dynamic_sidereal_chart_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    western::NamedDynamicAyanamsa ayanamsa);

/// 由已建本命盘、自定义 ayanamsa 锚点与平/真种类构建恒星黄道盘视图。
///
/// 以 `sidereal_chart(chart, anchor, kind)` 换算整盘，回显 `anchor`/`kind`，
/// 按 `ChartPoint` 顺序生成 12 条 `锚点 本命 X° 恒星 Y°` 文本与
/// `恒星黄道 · 自定义锚点 JD N.NNN N.NNN° · 真/平 · 黄经偏移 N.NNN° ·
/// 12 锚点` 摘要；失败返回带 `anchored sidereal chart view` 上下文的错误。
/// 不调用星历、不修改 `Chart`、不改变既有 Spica/system-kind/通用恒星定义
/// 视图；本函数为参数化视图，默认不自动构建，由启动参数
/// `--ayanamsa-anchor` 或调用方/测试显式调用。
[[nodiscard]] std::expected<WesternAnchoredSiderealChartViewModel, std::string>
make_western_anchored_sidereal_chart_view_model(
    const western::Chart& chart,
    const qizheng::AyanamsaAnchor& anchor,
    qizheng::AyanamsaKind kind = qizheng::AyanamsaKind::True);

/// 由星历 provider、目标 TDB 与地点构建太阳出没与 24 行星时语义视图。
///
/// 以 `options`（默认 `SolarTimesOptions`：日出/日落高度 -0.8333°）先调用
/// `solar_day_times` 求太阳日，并按日出时刻的 UT1 民用日期确定星期
/// （应用未接入时区/DST），再以该星期调用 `planetary_hours(provider,
/// target_jd_tdb, location, weekday, options)`；太阳日边界与每个行星时的
/// 起止时刻经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本。
/// 极昼/极夜、选项/地点非法、provider 或时间换算失败时返回带
/// `planetary hours view` 上下文的错误。需要 `qizheng_ephemeris`；不修改
/// 领域对象、不改变界面视觉或既有视图字段；不含月相、其他星体升落、
/// 固定恒星升落/偕日或页面。
[[nodiscard]] std::expected<WesternPlanetaryHoursViewModel, std::string>
make_western_planetary_hours_view_model(
    const EphemerisProvider& provider,
    double target_jd_tdb,
    const GeoLocation& location,
    const western::SolarTimesOptions& options = {});

/// 由星历 provider 与 TDB 起止时刻构建月相时刻语义视图。
///
/// 调用 `lunar_phase_times(provider, start_jd_tdb, end_jd_tdb)`，将每个
/// 事件的 TDB 时刻经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1
/// 民用时文本；窗口长度须为正且不超过 400 天，月相与地点、宫头、黄纬或
/// 地球定向无关；计算或时间换算失败时返回带 `lunar phase view` 上下文
/// 的错误。需要 `qizheng_ephemeris`；不修改领域对象、不改变界面视觉或
/// 既有视图字段；不含月相照度、食相、月升落或页面。
[[nodiscard]] std::expected<WesternLunarPhaseViewModel, std::string>
make_western_lunar_phase_view_model(
    const EphemerisProvider& provider,
    double start_jd_tdb,
    double end_jd_tdb);

/// 由星历 provider 与 TDB 时刻构建月相照明语义视图。
///
/// 调用 `western::moon_illumination(provider, jd_tdb)`，将领域结果复制到
/// 视图并生成摘要（`照亮 0.006 · 相位角 170.764° · 亏月或朔望`）与六行
/// 标签/值（视黄经差、相位角、照亮比例、月地距离、日地距离、盈亏）；
/// 计算失败时返回带 `moon illumination view` 上下文的错误。不修改领域
/// 对象、不改变界面视觉；不含月相事件搜索、食相、月升落或页面。
[[nodiscard]] std::expected<WesternMoonIlluminationViewModel, std::string>
make_western_moon_illumination_view_model(
    const EphemerisProvider& provider, double jd_tdb);

/// 由 provider 与 TDB 时刻构建月食语义视图。
///
/// 当前时刻状态取自 `western::lunar_eclipse_state(provider, jd_tdb)`；
/// 窗口 `[jd_tdb − 180, jd_tdb + 180]` 事件取自
/// `western::find_lunar_eclipses(provider, ...)`，最大食时刻经
/// `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 文本；同一窗口事件另经
/// `western::lunar_eclipse_contacts` 求各自接触时刻（`contact_events`/
/// `contact_events_text`）；`summary` 如 `当前 无月食 · 前后 180 天 2 次
/// 月食`；`options` 选择地影模型（默认 `Geometric`；`Danjon`/`Chauvenet`
/// 影响类型、食分、接触时刻与可见性）；需要 `qizheng_ephemeris`；失败返回带
/// `lunar eclipse view` 上下文的错误；不修改领域对象、不改变界面视觉；不含
/// 日食或页面。
[[nodiscard]] std::expected<WesternLunarEclipseViewModel, std::string>
make_western_lunar_eclipse_view_model(
    const EphemerisProvider& provider, double jd_tdb,
    const western::LunarEclipseOptions& options = {});

/// 由 provider、TDB 时刻与地点构建月食语义视图（带地点重载）。
///
/// 在二参重载的全部字段之外，对窗口内每个事件调用
/// `western::lunar_eclipse_visibility(provider, event.maximum_jd_tdb,
/// location)` 并填充 `visibility_events`/`visibility_events_text`（每条
/// `<类型> <最大食 UT1> UT1 · 最大食高度 <1位>° · 本地可见/不可见`）；
/// `options` 同时透传并决定全部字段的地影模型；任一事件失败时返回带
/// `lunar eclipse view` 上下文的错误；不修改领域对象、不改变界面视觉。
[[nodiscard]] std::expected<WesternLunarEclipseViewModel, std::string>
make_western_lunar_eclipse_view_model(
    const EphemerisProvider& provider, double jd_tdb,
    const GeoLocation& location,
    const western::LunarEclipseOptions& options = {});

/// 由 provider 与 TDB 时刻构建日食语义视图。
///
/// 当前时刻状态取自 `western::solar_eclipse_state(provider, jd_tdb)`；
/// 窗口 `[jd_tdb − 180, jd_tdb + 180]` 事件取自
/// `western::find_solar_eclipses(provider, ...)`，最大食时刻经
/// `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 文本；`summary` 如
/// `当前 无日食 · 前后 180 天 2 次日食`；需要 `qizheng_ephemeris`；失败
/// 返回带 `solar eclipse view` 上下文的错误；不修改领域对象、不改变界面
/// 视觉；不含可见性、局部食分、接触时刻或页面。
[[nodiscard]] std::expected<WesternSolarEclipseViewModel, std::string>
make_western_solar_eclipse_view_model(
    const EphemerisProvider& provider, double jd_tdb);

/// 由 provider、TDB 时刻与地点构建日食语义视图（带地点重载）。
///
/// 在二参重载的全部字段之外，对窗口内每个事件调用
/// `western::solar_eclipse_local_circumstances(provider,
/// event.maximum_jd_tdb, location)` 并填充 `local_events`/
/// `local_events_text`（每条 `... · 本地 <类型> <本地最大食 UT1> UT1 ·
/// 食分 · 遮掩率 · 太阳高度 · 本地可见/不可见`，本地无食时为 `... ·
/// 本地 无日食`）；任一事件失败时返回带 `solar eclipse view` 上下文的
/// 错误；不修改领域对象、不改变界面视觉。
[[nodiscard]] std::expected<WesternSolarEclipseViewModel, std::string>
make_western_solar_eclipse_view_model(
    const EphemerisProvider& provider, double jd_tdb,
    const GeoLocation& location);

/// 由星历 provider、TDB 起止时刻与地点构建星体升落与中天语义视图。
///
/// 对 `kBodyOrder` 十曜逐个调用 `rise_set_events(provider, body,
/// start_jd_tdb, end_jd_tdb, location, options)`（太阳、月球与水星至冥王星，
/// 不含地球），并将每个事件的 TDB 时刻经 `ut1_jd_from_tdb`/
/// `civil_from_ut1_jd` 转为 UT1 民用时文本；`options` 默认
/// `RiseSetOptions{}`（按星体采用公开阈值：太阳 -0.8333°、月球含地平视差、
/// 其他星体 -0.5667°）。窗口长度须为正且不超过 32 天；某星体计算或时间
/// 换算失败时返回带 `rise set view` 上下文的错误，不静默跳过。需要
/// `qizheng_ephemeris`；不修改领域对象、不改变界面视觉或既有视图字段；
/// 不含固定恒星升落/偕日、时区/DST、地形/折射或页面。
[[nodiscard]] std::expected<WesternRiseSetViewModel, std::string>
make_western_rise_set_view_model(
    const EphemerisProvider& provider,
    double start_jd_tdb,
    double end_jd_tdb,
    const GeoLocation& location,
    const western::RiseSetOptions& options = {});

/// 由已建本命盘与目标时刻构建法达语义视图。
///
/// 以 `firdaria_periods` 与 `firdaria_at` 求目标时刻所在的法达周期与主
/// 周期表，`options` 默认（`max_level=2`、含节点、Equal、1 轮）与领域
/// API 一致；目标须不早于本命且落在周期表内，选项非法或计算失败时返回
/// 带 `firdaria view` 上下文的错误。不依赖星历 provider、不修改
/// `Chart`、不改变界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternFirdariaViewModel, std::string>
make_western_firdaria_view_model(
    const western::Chart& chart, double target_jd_tdb,
    const western::FirdariaOptions& options = {});

/// 由已建本命盘与目标时刻构建小限语义视图。
///
/// 以默认 `ProfectionOptions`（十二等分、顺行、365.2422 天/年）调用
/// `profection_at` 求目标时刻的年度/月度/日度/时度小限与 12 年表；起点
/// 默认本命上升（或选项显式给出）。目标早于本命、选项非法或缺少有限
/// 上升/起点时返回带 `profection view` 上下文的错误。不依赖星历
/// provider、不修改 `Chart`、不改变界面视觉或既有视图字段；与七政小限
/// 无关。
[[nodiscard]] std::expected<WesternProfectionViewModel, std::string>
make_western_profection_view_model(
    const western::Chart& chart, double target_jd_tdb,
    const western::ProfectionOptions& options = {});

/// 由已建本命盘与目标时刻构建中世纪连续度数小限语义视图。
///
/// 以默认 `MedievalProfectionOptions`（365.2422 天/年、从本命上升起、
/// 顺行）调用 `medieval_profection_at`，返回目标年龄、累计位移、推进
/// 黄经/星座与完成整年处的年主；目标早于本命、选项非法或缺少有限
/// 上升（且无显式起点）时返回带 `medieval profection view` 上下文的错误。
/// 不依赖星历 provider、不修改 `Chart`、不改变界面视觉或既有视图字段；
/// 与整宫小限视图（`WesternProfectionViewModel`）不同体系。
[[nodiscard]] std::expected<WesternMedievalProfectionViewModel, std::string>
make_western_medieval_profection_view_model(
    const western::Chart& chart, double target_jd_tdb,
    const western::MedievalProfectionOptions& options = {});

/// 由已建本命盘与目标时刻构建黄道释放语义视图。
///
/// 调用 `zodiacal_releasing_from_chart(chart, lot, 211.0, options)` 生成
/// 一完整 L1 循环，按左闭右开在 L1..L4 中找到目标时刻命中的最深周期；
/// `lot` 默认福点（可选精神点），`options` 默认 `max_level=2`、
/// `year_days=360`、`loosing_bond=Opposite`。目标早于本命、目标不落在
/// 211 年跨度内、选项非法、起运所需日月/上升/地球定向/地点缺失或计算
/// 失败时返回带 `zodiacal releasing view` 上下文的错误。不依赖星历
/// provider、不修改 `Chart`、不改变界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternZodiacalReleasingViewModel, std::string>
make_western_zodiacal_releasing_view_model(
    const western::Chart& chart, double target_jd_tdb,
    western::LotKind lot = western::LotKind::Fortune,
    const western::ZodiacalReleasingOptions& options = {});

/// 由已建本命盘与目标时刻构建希腊十年语义视图。
///
/// 以固定 75.25 年（903 个月、7 个 L1 主周期的一完整轮）调用
/// `decennials(chart, 75.25, options)`，按左闭右开在 L1..L4 中找到目标
/// 时刻命中的最深周期；`options` 默认 `max_level=2`、`year_days=360`、
/// `start_rule=SectLight`（宗派光体）、`subdivision=Proportional`。目标
/// 早于本命、达到 75.25 年跨度末端、选项非法或计算失败时返回带
/// `decennials view` 上下文的错误。不依赖星历 provider、不修改 `Chart`、
/// 不改变界面视觉或既有视图字段。
[[nodiscard]] std::expected<WesternDecennialsViewModel, std::string>
make_western_decennials_view_model(
    const western::Chart& chart, double target_jd_tdb,
    const western::DecennialsOptions& options = {});

/// 由本命请求、返照体与可选目标时刻构建太阳/太阴返照盘视图模型。
///
/// `target_jd_tdb` 为空时取本命时刻后的下一次返照（太阳约 365.24 天，
/// 太阴约 27.32 天）；可见目标时刻仅决定查找重心，不改变本命盘。
/// 返照时刻由 `western::find_return` 在目标前后 30 天内查找；返回时刻的
/// TT/UT1 由 `tt_jd_from_tdb`/`ut1_jd_from_tdb` 显式换算并写入模型。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_return_view_model(const EphemerisProvider& provider,
                               const western::ChartRequest& natal_request,
                               western::ReturnBody body,
                               std::optional<double> target_jd_tdb);

/// 由本命请求与可选目标时刻构建流年叠盘视图模型。
///
/// `target` 为空时使用本命时刻；流年十曜在目标 TDB 计算，宫位按本命
/// 宫头。另以目标时刻的 TDB/UT1/TT、本命地点与宫制重建流年自身 `Chart`，
/// 保存其上升/中天、十二宫宫头、十曜自身宫位与星体间主要相位；
/// `transit_aspects` 只列流年→本命跨盘相位，流年自身相位另存
/// `transit_own_aspects`。中心仍只画跨盘相位。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_transit_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& natal_request,
    std::optional<WesternTargetMoment> target);

/// 由本命请求与可选目标时刻构建独立天象单盘（mundane chart）视图模型。
///
/// `target` 为空时取星盘时刻（`base_request.jd_tdb/jd_ut1/jd_tt`）；非空时
/// 使用目标时刻的 TDB/UT1/TT。以该时刻、`base_request.location` 与
/// `base_request.options` 构造 `ChartRequest` 并调用
/// `make_western_view_model`，得到该时刻/地点的独立单盘（无本命内圈、
/// 无跨盘相位、无返照或推运）；`title` 为“天象单盘”、`subtitle` 为
/// “天象单盘 · <宫制>”，`location_subtitle`/`footer` 沿用单盘字段。
/// 目标非有限或排盘失败时返回带 `mundane chart view` 上下文的错误；不
/// 调用新领域路径、不修改 `Chart`、不改变界面视觉或既有视图字段；不含
/// 页面、盘种菜单项、推运或返照。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_mundane_chart_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& base_request,
    std::optional<WesternTargetMoment> target);

/// 由本命请求与可选推运目标时刻构建次限推运视图模型。
///
/// `target` 为空时目标取星盘时刻（年龄 0、推运盘等于本命盘）；非空时用
/// `secondary_progression_moment` 求推进 TDB，再显式换算 UT1/TT，以本命
/// 地点与宫制重建推运盘。页面以推运盘为宫位/角度参照，另保存内圈本命
/// 十曜（`progression_natal_bodies`）与推运→本命跨盘相位
/// （`progression_cross_aspects`/`progression_lines`）；跨盘相位复用关系盘
/// 的 10×10 匹配规则，不新增星历调用。`allow_converse=true` 时允许目标
/// 早于本命（逆向次限推运）；默认拒绝。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_progression_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& natal_request,
    std::optional<WesternTargetMoment> target,
    bool allow_converse = false);

/// 由本命请求与可选推运目标时刻构建三限推运（T I）视图模型。
///
/// `target` 为空时目标取星盘时刻（月数 0，推运盘等于本命盘）；非空时用
/// `tertiary_progression_moment` 求推进 TDB，再显式换算 UT1/TT，以本命
/// 地点与宫制重建推运盘。结果沿用推运字段：`progression_rows` 的
/// “月数”行给出 T I 月数，`progression_natal_bodies` 保存内圈本命十曜，
/// `progression_cross_aspects`/`progression_lines` 保存推运→本命跨盘
/// 相位（关系盘 10×10 规则）；`allow_converse=true` 时允许目标早于本命
/// （逆向三限）；默认拒绝。本函数当前只供 LAP 语义状态与测试使用，不
/// 改变已有次限推运页面、盘种或布局。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_tertiary_progression_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& natal_request,
    std::optional<WesternTargetMoment> target,
    bool allow_converse = false);

/// 由本命请求与可选推运目标时刻构建三限推运（T II/minor）视图模型。
///
/// `target` 为空时目标取星盘时刻（年数 0，推运盘等于本命盘）；非空时用
/// `tertiary_ii_progression_moment`（默认 1 朔望月 = 1 回归年，可显式
/// 覆盖月长/年长）求推进 TDB，再显式换算 UT1/TT，以本命地点与宫制重建
/// 推运盘。结果沿用推运字段：`progression_rows` 的“年数”行给出 T II
/// 年数，`progression_natal_bodies` 保存内圈本命十曜，
/// `progression_cross_aspects`/`progression_lines` 保存推运→本命跨盘
/// 相位（关系盘 10×10 规则）；`title` 为“三限推运”、`subtitle` 为
/// “三限推运 T II/minor · <宫制>”；`allow_converse=true` 时允许目标
/// 早于本命（逆向 T II）；默认拒绝。只供 LAP 语义状态与测试使用，不
/// 改变界面视觉、次限推运页面、盘种或 T I 视图。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_tertiary_ii_progression_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& natal_request,
    std::optional<WesternTargetMoment> target,
    bool allow_converse = false);

/// 由本命请求与可选目标时刻构建太阳弧角双轮视图模型。
///
/// `target` 为空时目标取星盘时刻（太阳弧 0）；非空时以其 TDB 作为太阳弧
/// 目标，按次限压缩率求推进 TDB，再由 `western::build_solar_arc_chart`
/// 求太阳弧与方向十曜。视图容器沿用本命 `Chart`（内圈本命、宫位/角度按
/// 本命盘），方向十曜写入 `solar_arc_bodies`（速度显示“—”），
/// `solar_arc_aspects`/`solar_arc_lines` 列出方向→本命相位；目标早于
/// 本命时失败。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_solar_arc_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& natal_request,
    std::optional<WesternTargetMoment> target);

/// 由两张本命盘请求构建组合中点盘视图模型。
///
/// 两盘分别通过 provider 建盘，再用 `western::build_composite_chart`
/// 合成；返回的单轮视图容器沿用第一盘的 request/orientation，但星体、
/// 宫头、角度与相位换成合成结果。合成星体不保留速度/逆行（速度显示
/// “—”）；`composite_rows` 列出两盘 UT1 民用时、地点与合成说明。
/// `options.reference_place` 有值时改用参考地点宫头法，视图标记
/// `composite_reference_place`、填写参考地点文本，并在页头副标题与
/// “说明”行标出该方法；空值保持中点宫头法。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_composite_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& base_request,
    const western::ChartRequest& partner_request,
    const western::CompositeOptions& options = {});

/// 由两张本命盘请求构建戴维森时空盘视图模型。
///
/// 取两侧请求的显式 `jd_ut1` 与 `location` 作为 `DavisonBirth`，调用
/// `build_davison_chart`（时间取 UT1 算术平均、纬度算术平均、经度较短
/// 弧平均；再按 `options.chart_options` 重建真实中点星盘），并以戴维森盘
/// 自身 `request` 复用本命盘视图的排版字段（十曜、宫头、相位、四角等）；
/// `title` 为“戴维森盘”、`subtitle` 标注“戴维森时空盘”与宫制、
/// `davison_rows` 列出两盘 UT1 民用时、地点与中点说明；计算失败时返回
/// 带 `davison` 上下文的错误。不调用除 `build_davison_chart` 外的领域
/// 路径；不修改 `Chart`、既有组合盘/关系盘或页面。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_davison_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& base_request,
    const western::ChartRequest& partner_request,
    const western::DavisonOptions& options = {});

/// 由两张本命盘请求构建两方马盘视图模型。
///
/// 分别建两张本命盘，再以双方显式 `jd_ut1` 与地点调用
/// `build_davison_chart` 得戴维森关系盘；随后对每一方各自调用
/// `build_marks_chart(provider, 本命盘, 关系盘, options)`（本命与关系盘
/// 再做一次戴维森中点），并以马盘自身 `request` 复用本命盘视图的排版
/// 字段。`first` 为第一方马盘（`title` 为“第一方马盘”）、`second` 为
/// 第二方马盘（`title` 为“第二方马盘”），副标题标注“马盘”与宫制；
/// `rows` 固定六行：第一方马盘 UT1 民用时与马盘地点、第二方马盘 UT1
/// 民用时与马盘地点、关系盘 UT1 民用时、双方本命地点与“本命与戴维森
/// 关系盘二次中点”说明。任一建盘或中点
/// 失败时返回带 `marks` 上下文的错误；不修改 `Chart`、既有组合盘/
/// 关系盘/戴维森盘或页面。
[[nodiscard]] std::expected<WesternMarksViewModel, std::string>
make_western_marks_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& base_request,
    const western::ChartRequest& partner_request,
    const western::DavisonOptions& options = {});

/// 由本命盘与迁移地点构建重置盘视图模型。
///
/// 以已建本命盘与 `new_location` 调用 `build_relocation_chart`
/// （保持本命请求的 TDB/UT1/TT 与 `ChartOptions`，仅替换地点并重算
/// 上升/中天、十二宫头与落宫），再以重置盘自身 `request` 复用
/// `make_western_view_model` 的盘面字段；`title` 为“重置盘”、
/// `subtitle` 为“重置盘 · <宫制>”、`location_subtitle` 与页脚反映重置
/// 地点与同一时刻；`relocation_rows` 固定五行：本命地点、重置地点、
/// 上升（`本命 … · 重置 …`）、中天（同）与说明“同出生时刻与宫制 · 仅换
/// 地点”；计算失败时返回带 `relocation` 上下文的错误。不修改传入
/// `Chart` 或既有本命/组合/关系/戴维森/马盘视图。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_relocation_view_model(
    const EphemerisProvider& provider,
    const western::Chart& natal,
    const qizheng::GeoLocation& new_location);

/// 由两张本命盘请求构建关系盘（合盘）视图模型。
///
/// 两盘分别通过 provider 建盘，再用 `western::build_relationship_chart`
/// 生成互落宫位与跨盘相位；内圈沿用第一盘 `Chart` 容器，第二盘十曜写入
/// `relationship_bodies`（宫位为落入第一盘宫头），右侧互落宫位表列出双方
/// 星曜落入对方宫头的宫位，跨盘相位按第一盘→第二盘格式化。标题“关系盘”，
/// 副标题“跨盘关系 · 宫制”；`relationship_rows` 列出两盘 UT1、地点与说明；
/// `relationship_partner_ascendant`/`relationship_partner_midheaven` 与
/// `relationship_partner_houses` 保存第二盘自己的上升/中天与十二宫宫头，
/// 供页面并列展示（第一盘仍为视图的 `ascendant`/`midheaven`/`houses`）。
/// `filter` 只过滤跨盘相位表与连线；互落宫位、两盘宫头和升中不受筛选。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_relationship_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& base_request,
    const western::ChartRequest& partner_request,
    const RelationshipFilter& filter = {});

/// 由两张本命盘请求构建比较盘视图模型。
///
/// 两盘各自调用 `make_western_view_model` 独立计算本命星体、宫位与盘内
/// 相位；不生成跨盘相位、互落宫位或组合中点。`rows` 记录两盘 UT1 民用时、
/// 地点、上升/中天与宫制；页面按两张独立单轮盘并排显示。
[[nodiscard]] std::expected<WesternComparisonViewModel, std::string>
make_western_comparison_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& first_request,
    const western::ChartRequest& second_request);
}  // namespace qizheng::app
