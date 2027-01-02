#include "qizheng/stem_roots.hpp"

namespace qizheng {
namespace {

bool valid_stem(HeavenlyStem s) noexcept {
    return static_cast<unsigned>(s) < static_cast<unsigned>(kHeavenlyStemCount);
}

bool valid_branch(EarthlyBranch b) noexcept {
    return static_cast<unsigned>(b) < static_cast<unsigned>(kEarthlyBranchCount);
}

}  // namespace

std::expected<StemRootStatus, std::string>
stem_root_in_branch(HeavenlyStem stem, EarthlyBranch branch) {
    if (!valid_stem(stem)) {
        return std::unexpected("stem roots: 天干枚举非法");
    }
    if (!valid_branch(branch)) {
        return std::unexpected("stem roots: 地支枚举非法");
    }
    WuXing stem_wx = WuXing::Wood;
    if (!heavenly_stem_wuxing(stem, stem_wx)) {
        return std::unexpected("stem roots: 天干五行查询失败");
    }

    StemRootStatus out;
    out.stem = stem;
    out.branch = branch;
    const auto hidden = earthly_branch_hidden_stems(branch);
    if (hidden.empty()) {
        return std::unexpected("stem roots: 藏干查询返回空");
    }
    for (std::size_t i = 0; i < hidden.size(); ++i) {
        WuXing hw = WuXing::Wood;
        if (!heavenly_stem_wuxing(hidden[i], hw)) {
            return std::unexpected("stem roots: 藏干五行查询失败");
        }
        if (hidden[i] == stem) {
            out.exact_stem_root = true;
        }
        if (i == 0 && hw == stem_wx) {
            out.main_qi_root = true;
        }
        if (hw == stem_wx) {
            out.same_wuxing_root = true;
            out.matching_hidden_stems.push_back(hidden[i]);
        }
    }
    return out;
}

std::expected<FourPillarsRootsExposure, std::string>
four_pillars_roots_and_exposure(const FourPillars& pillars) {
    const std::array<Pillar, 4> ps{{
        pillars.year, pillars.month, pillars.day, pillars.hour}};
    for (const auto& p : ps) {
        if (!valid_stem(p.stem) || !valid_branch(p.branch)) {
            return std::unexpected("stem roots: 四柱干支枚举非法");
        }
    }
    const HeavenlyStem dm = pillars.day.stem;
    FourPillarsRootsExposure report;
    report.day_master = dm;

    // 四天干各自的四支通根
    for (std::size_t s = 0; s < 4; ++s) {
        PillarStemRoots& entry = report.stems[s];
        entry.stem = ps[s].stem;
        for (std::size_t b = 0; b < 4; ++b) {
            const auto st = stem_root_in_branch(ps[s].stem, ps[b].branch);
            if (!st) return std::unexpected(st.error());
            entry.in_branches[b] = *st;
            const unsigned bit = (1u << b);
            if (st->exact_stem_root) entry.exact_root_mask |= bit;
            if (st->main_qi_root) entry.main_qi_root_mask |= bit;
            if (st->same_wuxing_root) entry.same_wuxing_root_mask |= bit;
        }
    }

    // 四地支各自的藏干十神与透出
    for (std::size_t b = 0; b < 4; ++b) {
        BranchExposureEntry& entry = report.branches[b];
        entry.slot = static_cast<PillarSlot>(b);
        entry.branch = ps[b].branch;
        const auto main_god = earthly_branch_ten_god(dm, entry.branch);
        const auto hidden_gods = earthly_branch_hidden_ten_gods(dm, entry.branch);
        if (!main_god) return std::unexpected("stem roots: " + main_god.error());
        if (!hidden_gods) return std::unexpected("stem roots: " + hidden_gods.error());
        entry.branch_main_god = *main_god;

        const auto hidden = earthly_branch_hidden_stems(entry.branch);
        if (hidden.size() != hidden_gods->size() || hidden.empty()) {
            return std::unexpected("stem roots: 藏干与藏干十神数量不一致");
        }
        entry.items.reserve(hidden.size());
        const unsigned self_bit = (1u << b);
        for (std::size_t j = 0; j < hidden.size(); ++j) {
            HiddenStemExposureItem item;
            item.stem = hidden[j];
            item.is_main_qi = (j == 0);
            item.ten_god = (*hidden_gods)[j];
            for (std::size_t t = 0; t < 4; ++t) {
                if (ps[t].stem == item.stem) {
                    item.exposed_mask |= (1u << t);
                }
            }
            item.other_pillars_exposed_mask = item.exposed_mask & ~self_bit;
            item.exposed = item.exposed_mask != 0u;
            entry.items.push_back(item);
        }
    }

    return report;
}

}  // namespace qizheng
