#include "engine/BehavGenAxis.h"
#include <cmath>
#include <algorithm>

namespace fde {

BehavGenAxis::BehavGenAxis(
        const ResearchDB& db,
        const std::optional<QuestionnaireInput>& q,
        const std::optional<SNPInput>& snp,
        double env_correction)
    : db_(db), q_(q), snp_(snp), env_correction_(env_correction) {}

// ─────────────────────────────────────────────────────────────────────────────
// SLC6A4  rs4795541  (proxy for 5-HTTLPR S/L polymorphism)
//   LL (CC) → high serotonin reuptake efficiency → lower anxiety baseline → 0.80
//   SL (CG) → intermediate                                                → 0.55
//   SS (GG) → lower efficiency → higher stress reactivity → 0.25
// (Caspi et al. 2003; Karg et al. 2011 meta-analysis)
// ─────────────────────────────────────────────────────────────────────────────
double BehavGenAxis::scoreSERT(const SNPInput& snp) const {
    auto rec = snp.find("rs4795541");
    if (!rec) return 0.5;
    std::string gt = SNPInput::genotypeString(*rec);
    if (gt == "CC") return 0.80;
    if (gt == "CG" || gt == "GC") return 0.55;
    return 0.25;  // GG
}

// ─────────────────────────────────────────────────────────────────────────────
// Questionnaire: general family-cohesion proxy items
// Expected keys: "fam_cohesion_N" (1–5 Likert, higher = closer)
// ─────────────────────────────────────────────────────────────────────────────
double BehavGenAxis::scoreQuestionnaire() const {
    if (!q_) return 0.5;
    double sum = 0.0; int n = 0;
    for (const auto& [k, v] : q_->items()) {
        if (k.rfind("fam_cohesion_", 0) == 0) { sum += v; ++n; }
    }
    if (n == 0) return 0.5;
    return (sum / n - 1.0) / 4.0;  // 1–5 → 0–1
}

// ─────────────────────────────────────────────────────────────────────────────
// ACE correction:
//   Observed phenotypic score contains A + C + E variance.
//   We scale out the c² (shared environment) component so the returned
//   score reflects additive genetic variance only:
//     genetic_proportion = h² / (h² + c²)
//     corrected = raw × genetic_proportion × (1 - env_correction_floor)
// ─────────────────────────────────────────────────────────────────────────────
double BehavGenAxis::applyACE_correction(double raw_score) const {
    double genetic_proportion = H2_FAMILY_COHESION
                              / (H2_FAMILY_COHESION + C2_SHARED_ENV);
    double corrected = raw_score * genetic_proportion * (1.0 - env_correction_);
    return std::clamp(corrected, 0.0, 1.0);
}

// ─────────────────────────────────────────────────────────────────────────────
// Entry point
// ─────────────────────────────────────────────────────────────────────────────
AxisScore BehavGenAxis::compute() {
    bool has_snp = snp_.has_value();
    bool has_q   = q_.has_value();

    double q_score   = has_q   ? scoreQuestionnaire() : 0.5;
    double snp_score = has_snp ? scoreSERT(*snp_)      : 0.5;

    // Blend: SNP and questionnaire equally weighted here;
    // then apply ACE correction to isolate genetic variance.
    double blended = has_snp
        ? (0.55 * snp_score + 0.45 * q_score)
        : q_score;

    double corrected = applyACE_correction(blended);

    AxisScore out;
    out.axis_id      = 3;
    out.label        = "Behavioural-genetics composite";
    out.heritability = H2_FAMILY_COHESION;
    out.snp_informed = has_snp;
    out.raw          = corrected;

    // Subscores
    if (has_snp) out.subscores["sert_rs4795541"]  = scoreSERT(*snp_);
    if (has_q)   out.subscores["fam_cohesion_q"]  = q_score;
    out.subscores["ace_correction_applied"] = 1.0 - env_correction_;

    if (out.raw >= 0.55)
        out.interpretation = "Substantial additive genetic signal in family-cohesion behaviour";
    else if (out.raw >= 0.30)
        out.interpretation = "Moderate genetic component after environmental correction";
    else
        out.interpretation = "Genetic signal attenuated; shared environment dominates";

    return out;
}

} // namespace fde
