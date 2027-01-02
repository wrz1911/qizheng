#include "qizheng/suyao.hpp"

#include <cstddef>
#include <exception>

#include "tyme/calendar/lunar.h"
#include "tyme/calendar/solar.h"

namespace qizheng {
namespace {

constexpr std::array<std::string_view, kSuyaoMansionCount> kMansionNames{{
    "角", "亢", "氐", "房", "心", "尾", "箕", "斗", "女",
    "虚", "危", "室", "壁", "奎", "娄", "胃", "昴", "毕",
    "觜", "参", "井", "鬼", "柳", "星", "张", "翼", "轸",
}};

/// 农历正月(1)至十二月(12)对应的望宿索引（直接采用原书明文月名与景风注唐历月对照）。
constexpr std::array<int, 13> kWangMansionByMonth{{
    -1,  // 占位，月份从 1 起
    25,  // 正月：翼月，望宿翼
    0,   // 二月：角月，望宿角
    2,   // 三月：氐月，望宿氐
    4,   // 四月：心月，望宿心
    6,   // 五月：箕月，望宿箕
    8,   // 六月：女月，望宿女
    11,  // 七月：室月，望宿室
    14,  // 八月：娄月，望宿娄
    16,  // 九月：昴月，望宿昴
    18,  // 十月：觜月，望宿觜
    21,  // 十一月：鬼月，望宿鬼
    23,  // 十二月：星月，望宿星
}};

int positive_mod(int value, int mod) noexcept {
    const int r = value % mod;
    return r < 0 ? r + mod : r;
}

std::expected<void, std::string>
check_lunar_input(int lunar_month, int lunar_day, bool is_leap_month) {
    if (is_leap_month) {
        return std::unexpected(
            "suyao: 闰月配宿规则在《宿曜经》正文中无统一规定，请显式指定换算后的月日或本命宿");
    }
    if (lunar_month < 1 || lunar_month > 12) {
        return std::unexpected("suyao: 农历月份须在 1..12 之间");
    }
    if (lunar_day < 1 || lunar_day > 30) {
        return std::unexpected("suyao: 农历日期须在 1..30 之间");
    }
    return {};
}

}  // namespace

bool is_valid_suyao_mansion(int mansion_index) noexcept {
    return mansion_index >= 0 && mansion_index < kSuyaoMansionCount;
}

std::string_view suyao_mansion_name(int mansion_index) noexcept {
    if (!is_valid_suyao_mansion(mansion_index)) {
        return {};
    }
    return kMansionNames[static_cast<std::size_t>(mansion_index)];
}

int suyao_mansion_index_from_name(std::string_view name) noexcept {
    for (std::size_t i = 0; i < kMansionNames.size(); ++i) {
        if (kMansionNames[i] == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

std::string_view suyao_relation_name(SuyaoRelation relation) noexcept {
    switch (relation) {
        case SuyaoRelation::Ming: return "命宿";
        case SuyaoRelation::Ye: return "业宿";
        case SuyaoRelation::Tai: return "胎宿";
        case SuyaoRelation::Rong: return "荣宿";
        case SuyaoRelation::Shuai: return "衰宿";
        case SuyaoRelation::An: return "安宿";
        case SuyaoRelation::Wei: return "危宿";
        case SuyaoRelation::Cheng: return "成宿";
        case SuyaoRelation::Huai: return "坏宿";
        case SuyaoRelation::You: return "友宿";
        case SuyaoRelation::Qin: return "亲宿";
    }
    return {};
}

std::expected<SuyaoRelationEntry, std::string>
suyao_relation_between(int ben_ming_mansion, int other_mansion) {
    if (!is_valid_suyao_mansion(ben_ming_mansion) ||
        !is_valid_suyao_mansion(other_mansion)) {
        return std::unexpected("suyao: 本命宿或目标宿索引须在 0..26 之间");
    }
    const int k = positive_mod(other_mansion - ben_ming_mansion, kSuyaoMansionCount);
    SuyaoRelation relation = SuyaoRelation::Ming;
    if (k == 0) {
        relation = SuyaoRelation::Ming;
    } else if (k == 9) {
        relation = SuyaoRelation::Ye;
    } else if (k == 18) {
        relation = SuyaoRelation::Tai;
    } else {
        switch (k % 9) {
            case 1: relation = SuyaoRelation::Rong; break;
            case 2: relation = SuyaoRelation::Shuai; break;
            case 3: relation = SuyaoRelation::An; break;
            case 4: relation = SuyaoRelation::Wei; break;
            case 5: relation = SuyaoRelation::Cheng; break;
            case 6: relation = SuyaoRelation::Huai; break;
            case 7: relation = SuyaoRelation::You; break;
            default: relation = SuyaoRelation::Qin; break;
        }
    }
    return SuyaoRelationEntry{other_mansion, relation, k, k / 9 + 1, k % 9 + 1};
}

std::expected<std::array<SuyaoRelationEntry, 27>, std::string>
suyao_three_nine_table(int ben_ming_mansion) {
    if (!is_valid_suyao_mansion(ben_ming_mansion)) {
        return std::unexpected("suyao: 本命宿索引须在 0..26 之间");
    }
    std::array<SuyaoRelationEntry, 27> table{};
    for (int k = 0; k < kSuyaoMansionCount; ++k) {
        const int target = positive_mod(ben_ming_mansion + k, kSuyaoMansionCount);
        const auto entry = suyao_relation_between(ben_ming_mansion, target);
        if (!entry) {
            return std::unexpected(entry.error());
        }
        table[static_cast<std::size_t>(k)] = *entry;
    }
    return table;
}

std::expected<int, std::string> suyao_wang_mansion(int lunar_month) {
    if (lunar_month < 1 || lunar_month > 12) {
        return std::unexpected("suyao: 农历月份须在 1..12 之间");
    }
    return kWangMansionByMonth[static_cast<std::size_t>(lunar_month)];
}

std::expected<int, std::string>
suyao_lunar_day_mansion(int lunar_month, int lunar_day, bool is_leap_month) {
    const auto ok = check_lunar_input(lunar_month, lunar_day, is_leap_month);
    if (!ok) {
        return std::unexpected(ok.error());
    }
    const int wang = kWangMansionByMonth[static_cast<std::size_t>(lunar_month)];
    return positive_mod(wang + (lunar_day - 15), kSuyaoMansionCount);
}

std::expected<int, std::string>
suyao_lunar_day_mansion_jia13(int lunar_month, int lunar_day, bool is_leap_month) {
    const auto ok = check_lunar_input(lunar_month, lunar_day, is_leap_month);
    if (!ok) {
        return std::unexpected(ok.error());
    }
    // 原书略算法：「先下生日数，又虚加十三讫，即从彼生月望宿，用上位数顺除，数尽则止」。
    // 把望宿本身算作第 1 个数，数到第 N = lunar_day + 13 个为止：
    // 第 1 个是望宿（偏移 0），故前进偏移为 N - 1 = lunar_day + 12 步。
    const int wang = kWangMansionByMonth[static_cast<std::size_t>(lunar_month)];
    const int count_from_wang_as_one = lunar_day + 13;
    return positive_mod(wang + (count_from_wang_as_one - 1), kSuyaoMansionCount);
}

std::expected<int, std::string>
suyao_birth_mansion(int lunar_month, int lunar_day, bool is_leap_month) {
    return suyao_lunar_day_mansion(lunar_month, lunar_day, is_leap_month);
}

std::expected<SuyaoCivilBirth, std::string>
suyao_birth_mansion_from_civil(const CivilDateTime& civil) {
    if (civil.year < 2 || civil.year > 3000 || civil.month < 1 || civil.month > 12 ||
        civil.day < 1 || civil.day > 31) {
        return std::unexpected("suyao: 民用日期无效或年份超出 2..3000 支持范围");
    }
    try {
        // 固定取当日 12:00，仅使用民用年月日做农历历算，不做时区换算。
        const auto solar = tyme::SolarTime::from_ymd_hms(
            civil.year, civil.month, civil.day, 12, 0, 0);
        const auto lunar_day = solar.get_lunar_hour().get_lunar_day();
        const auto lunar_month = lunar_day.get_lunar_month();
        const int month_with_leap = lunar_month.get_month_with_leap();
        SuyaoCivilBirth result;
        result.lunar_month = month_with_leap < 0 ? -month_with_leap : month_with_leap;
        result.lunar_day = lunar_day.get_day();
        result.is_leap_month = month_with_leap < 0;
        if (result.is_leap_month) {
            return std::unexpected(
                "suyao: 出生日期处于农历闰月，《宿曜经》正文未规定闰月统一配宿规则");
        }
        const auto mansion =
            suyao_birth_mansion(result.lunar_month, result.lunar_day, false);
        if (!mansion) {
            return std::unexpected(mansion.error());
        }
        result.mansion_index = *mansion;
        return result;
    } catch (const std::exception& e) {
        return std::unexpected(std::string("suyao: 农历转换失败: ") + e.what());
    } catch (...) {
        return std::unexpected("suyao: 农历转换失败");
    }
}

}  // namespace qizheng
