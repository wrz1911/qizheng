#include "qizheng/dayun.hpp"

#include <cmath>
#include <string>

namespace qizheng {

std::string_view dayun_direction_name(DaYunDirection direction) noexcept {
    switch (direction) {
        case DaYunDirection::Forward:
            return "顺行";
        case DaYunDirection::Reverse:
            return "逆行";
    }
    return {};
}

std::string_view dayun_gender_name(DaYunGender gender) noexcept {
    switch (gender) {
        case DaYunGender::Male:
            return "男";
        case DaYunGender::Female:
            return "女";
    }
    return {};
}

std::expected<DaYunChart, std::string>
dayun(const EphemerisProvider& provider, double jd_birth_tdb,
      HeavenlyStem year_stem, Pillar month_pillar, DaYunGender gender,
      std::size_t step_count, double year_days) {
    const auto fail = [](const std::string& detail) {
        return std::unexpected("dayun: " + detail);
    };
    if (!std::isfinite(jd_birth_tdb)) {
        return fail("jd_birth_tdb must be finite");
    }
    if (heavenly_stem_name(year_stem).empty()) {
        return fail("invalid year stem");
    }
    if (gender != DaYunGender::Male && gender != DaYunGender::Female) {
        return fail("invalid gender");
    }
    if (step_count > 36) {
        return fail("step_count must not exceed 36");
    }
    if (!std::isfinite(year_days) || year_days <= 0.0) {
        return fail("year_days must be finite and greater than zero");
    }
    const auto m_cycle =
        sixty_cycle_index(month_pillar.stem, month_pillar.branch);
    if (!m_cycle) {
        return fail("month_pillar must be a valid sexagenary pillar: " +
                    m_cycle.error());
    }

    const auto interval = solar_term_interval_at(provider, jd_birth_tdb);
    if (!interval) {
        return fail(interval.error());
    }

    const bool yang_stem =
        (static_cast<int>(year_stem) % 2) == 0;
    const bool is_male = (gender == DaYunGender::Male);
    // 阳男阴女顺行、阴男阳女逆行。
    const bool forward = (yang_stem == is_male);
    const SolarTermMoment anchor =
        forward ? interval->next_jie : interval->previous_jie;

    double interval_days =
        forward ? (anchor.jd_tdb - jd_birth_tdb)
                : (jd_birth_tdb - anchor.jd_tdb);
    if (interval_days < 0.0 && interval_days > -1e-9) {
        interval_days = 0.0;
    }
    if (interval_days < 0.0) {
        return fail("negative distance to anchor jie");
    }

    const double fold_total_days = interval_days * 120.0;
    // 大儒略日相减（~2.45e6）会带来约 1e-11 天的浮点抵消误差；加 1e-9 折算日
    // 微容差（时间等效约 0.7 微秒）消除整折算日边界的向下取整抖动。
    const long long whole_fold_days = static_cast<long long>(
        std::floor(fold_total_days + 1e-9));
    const int y_whole = static_cast<int>(whole_fold_days / 360);
    const long long rem_days = whole_fold_days % 360;
    const int m_part = static_cast<int>(rem_days / 30);
    const int d_part = static_cast<int>(rem_days % 30);
    const double frac_days = fold_total_days - static_cast<double>(whole_fold_days);

    DaYunChart out;
    out.gender = gender;
    out.year_stem = year_stem;
    out.month_pillar = month_pillar;
    out.direction = forward ? DaYunDirection::Forward : DaYunDirection::Reverse;
    out.jd_birth_tdb = jd_birth_tdb;
    out.anchor_jie = anchor;
    out.interval_days = interval_days;
    out.folded_years = interval_days / 3.0;
    out.folded_years_whole = y_whole;
    out.folded_months = m_part;
    out.folded_days = d_part;
    out.folded_fractional_days = frac_days < 0.0 ? 0.0 : frac_days;
    out.year_days = year_days;
    out.steps.reserve(step_count);

    double prev_end_jd = jd_birth_tdb + out.folded_years * year_days;
    const int m_idx = static_cast<int>(*m_cycle);
    for (std::size_t k = 1; k <= step_count; ++k) {
        const int signed_step = static_cast<int>(k) * (forward ? 1 : -1);
        const int cycle_index = ((m_idx + signed_step) % 60 + 60) % 60;
        DaYunStep step;
        step.index = static_cast<int>(k);
        step.pillar = Pillar{
            static_cast<HeavenlyStem>(cycle_index % 10),
            static_cast<EarthlyBranch>(cycle_index % 12)};
        step.start_age_years = out.folded_years + 10.0 * static_cast<double>(k - 1);
        step.end_age_years = out.folded_years + 10.0 * static_cast<double>(k);
        step.start_jd_tdb = k == 1 ? prev_end_jd : prev_end_jd;
        step.end_jd_tdb = jd_birth_tdb + step.end_age_years * year_days;
        prev_end_jd = step.end_jd_tdb;
        if (!std::isfinite(step.start_jd_tdb) || !std::isfinite(step.end_jd_tdb)) {
            return fail("non-finite mapped TDB date for step");
        }
        out.steps.push_back(step);
    }
    return out;
}

}  // namespace qizheng
