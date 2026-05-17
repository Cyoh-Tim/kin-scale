#include "engine/TemperamentAxis.h"
#include <cmath>
#include <algorithm>

namespace fde {

TemperamentAxis::TemperamentAxis(
        const ResearchDB& db,
        const std::optional<QuestionnaireInput>& q,
        const std::optional<SNPInput>& snp)
    : db_(db), q_(q), snp_(snp) {}

// ─────────────────────────────────────────────────────────────────────────────
// Big5 questionnaire scoring
// Items expected: big5_neuroticism_N, big5_agreeableness_N, big5_extraversion_N
// Likert 1–5 (higher = higher trait level)
// For family-distance: high agreeableness → closeness (good)
//                      high neuroticism   → distance  (bad)
// ─────────────────────────────────────────────────────────────────────────────
double TemperamentAxis::scoreBig5_questionnaire() const {
    if (!q_) return 0.5;

    auto mean_domain = [&](const std::string& prefix, int max_scale) -> double {
        double sum = 0.0; int n = 0;
        for (const auto& [k, v] : q_->items()) {
            if (k.rfind(prefix, 0) == 0) { sum += v; ++n; }
        }
        if (n == 0) return 0.5;
        return (sum / n - 1.0) / (max_scale - 1.0);  // → 0–1
    };

    double neurot  = mean_domain("big5_neuroticism_",       5);
    double agree   = mean_domain("big5_agreeableness_",     5);
    double extrav  = mean_domain("big5_extraversion_",      5);

    // Family-closeness composite:
    //   agreeableness & extraversion → positive; neuroticism → negative
    double score = 0.45 * agree + 0.30 * extrav + 0.25 * (1.0 - neurot);
    return std::clamp(score, 0.0, 1.0);
}

// ─────────────────────────────────────────────────────────────────────────────
// COMT rs4680  Val158Met
//   Val/Val (GG) → higher dopamine catabolism → lower stress resilience → 0.3
//   Val/Met (GA) → intermediate                                         → 0.6
//   Met/Met (AA) → lower catabolism → better stress regulation          → 0.9
// ─────────────────────────────────────────────────────────────────────────────
double TemperamentAxis::scoreCOMT(const SNPInput& snp) const {
    auto rec = snp.find("rs4680");
    if (!rec) return 0.5;
    std::string gt = SNPInput::genotypeString(*rec);
    if (gt == "AA") return 0.9;
    if (gt == "GA" || gt == "AG") return 0.6;
    return 0.3;  // GG
}

// ─────────────────────────────────────────────────────────────────────────────
// DRD4 rs1800955  –521C/T promoter
//   CC → lower D4 expression → less novelty-seeking → more family engagement → 0.75
//   CT → intermediate                                                         → 0.55
//   TT → higher novelty-seeking → potential detachment                        → 0.35
// ─────────────────────────────────────────────────────────────────────────────
double TemperamentAxis::scoreDRD4(const SNPInput& snp) const {
    auto rec = snp.find("rs1800955");
    if (!rec) return 0.5;
    std::string gt = SNPInput::genotypeString(*rec);
    if (gt == "CC") return 0.75;
    if (gt == "CT" || gt == "TC") return 0.55;
    return 0.35;  // TT
}

// ─────────────────────────────────────────────────────────────────────────────
// Entry point
// ─────────────────────────────────────────────────────────────────────────────
AxisScore TemperamentAxis::compute() {
    bool has_q   = q_.has_value();
    bool has_snp = snp_.has_value();

    double q_score   = has_q   ? scoreBig5_questionnaire() : 0.5;
    double snp_score = 0.5;

    if (has_snp) {
        double comt = scoreCOMT(*snp_);
        double drd4 = scoreDRD4(*snp_);
        snp_score = 0.60 * comt + 0.40 * drd4;
    }

    AxisScore out;
    out.axis_id      = 1;
    out.label        = "Temperament heritability";
    out.heritability = H2_TEMPERAMENT;
    out.snp_informed = has_snp;

    if (has_snp)
        out.raw = H2_TEMPERAMENT * snp_score + (1.0 - H2_TEMPERAMENT) * q_score;
    else
        out.raw = std::clamp(q_score * H2_TEMPERAMENT / 0.46, 0.0, 1.0);

    // Subscores
    if (has_q)   out.subscores["big5_composite"] = scoreBig5_questionnaire();
    if (has_snp) {
        out.subscores["comt_rs4680"]    = scoreCOMT(*snp_);
        out.subscores["drd4_rs1800955"] = scoreDRD4(*snp_);
    }

    if (out.raw >= 0.68)
        out.interpretation = "Strong heritable temperament basis for family closeness";
    else if (out.raw >= 0.42)
        out.interpretation = "Moderate genetic temperament contribution";
    else
        out.interpretation = "Lower heritable temperament signal; environment likely dominant";

    return out;
}

} // namespace fde
