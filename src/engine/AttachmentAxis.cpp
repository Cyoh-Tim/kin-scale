#include "engine/AttachmentAxis.h"
#include <cmath>
#include <algorithm>

namespace fde {

AttachmentAxis::AttachmentAxis(
        const ResearchDB& db,
        const std::optional<QuestionnaireInput>& q,
        const std::optional<SNPInput>& snp)
    : db_(db), q_(q), snp_(snp) {}

// ─────────────────────────────────────────────────────────────────────────────
// OXTR rs53576
//   GG → strongest social bonding (score: 1.0)
//   AG → intermediate           (score: 0.6)
//   AA → reduced bonding signal  (score: 0.2)
// (Based on Feldman et al. 2012; Rodrigues et al. 2009)
// ─────────────────────────────────────────────────────────────────────────────
double AttachmentAxis::scoreOXTR_rs53576(const SNPInput& snp) const {
    auto rec = snp.find("rs53576");
    if (!rec) return 0.5;  // missing → neutral prior

    std::string gt = SNPInput::genotypeString(*rec);
    if (gt == "GG") return 1.0;
    if (gt == "AG" || gt == "GA") return 0.6;
    return 0.2;  // AA
}

// ─────────────────────────────────────────────────────────────────────────────
// OXTR rs2254298
//   GG → lower anxious attachment risk (score: 0.9)
//   AG → moderate                      (score: 0.55)
//   AA → higher anxious attachment     (score: 0.2)
// (Based on Jacob et al. 2007; Costa et al. 2009)
// ─────────────────────────────────────────────────────────────────────────────
double AttachmentAxis::scoreOXTR_rs2254298(const SNPInput& snp) const {
    auto rec = snp.find("rs2254298");
    if (!rec) return 0.5;

    std::string gt = SNPInput::genotypeString(*rec);
    if (gt == "GG") return 0.9;
    if (gt == "AG" || gt == "GA") return 0.55;
    return 0.2;  // AA
}

// ─────────────────────────────────────────────────────────────────────────────
// AVPR1a composite (rs1042615 + rs3021529)
//   Literature: longer RS3 repeat alleles → more bonding behavior
//   Simplified: score each SNP independently, average.
// (Based on Walum et al. 2008; Hammock & Young 2005)
// ─────────────────────────────────────────────────────────────────────────────
double AttachmentAxis::scoreAVPR1a(const SNPInput& snp) const {
    double total = 0.0;
    int    n     = 0;

    auto score_snp = [&](const std::string& rsid, char favorable_allele) {
        auto rec = snp.find(rsid);
        if (!rec) return;
        int count = (rec->gt1 == favorable_allele ? 1 : 0)
                  + (rec->gt2 == favorable_allele ? 1 : 0);
        total += count / 2.0;  // 0.0, 0.5, or 1.0
        ++n;
    };

    score_snp("rs1042615", 'A');  // A allele association (pair bonding)
    score_snp("rs3021529", 'G');  // G allele association

    return (n == 0) ? 0.5 : (total / n);
}

// ─────────────────────────────────────────────────────────────────────────────
// Questionnaire: ECR-R (Experiences in Close Relationships – Revised)
//   Expects items keyed as "ecr_anxiety_N" and "ecr_avoidance_N"
//   Likert 1–7; lower anxiety + lower avoidance → higher bonding capacity
// ─────────────────────────────────────────────────────────────────────────────
double AttachmentAxis::scoreECR_R(const QuestionnaireInput& q) const {
    double anxiety_sum  = 0.0, avoid_sum  = 0.0;
    int    anxiety_n    = 0,   avoid_n    = 0;

    for (const auto& [key, val] : q.items()) {
        if (key.rfind("ecr_anxiety_", 0) == 0) {
            anxiety_sum += val;
            ++anxiety_n;
        } else if (key.rfind("ecr_avoidance_", 0) == 0) {
            avoid_sum += val;
            ++avoid_n;
        }
    }

    // Normalise to 0–1 (Likert 1–7 → invert so high = secure)
    auto norm_inv = [](double sum, int n) -> double {
        if (n == 0) return 0.5;
        double mean = sum / n;
        return 1.0 - ((mean - 1.0) / 6.0);   // 1→1.0, 7→0.0
    };

    double secure_anxiety  = norm_inv(anxiety_sum, anxiety_n);
    double secure_avoidance = norm_inv(avoid_sum,  avoid_n);

    return 0.55 * secure_anxiety + 0.45 * secure_avoidance;
}

// ─────────────────────────────────────────────────────────────────────────────
// Questionnaire: Parental Bonding Instrument proxy
//   Items keyed "pbi_care_N" (1–4 Likert) and "pbi_overprotect_N"
// ─────────────────────────────────────────────────────────────────────────────
double AttachmentAxis::scorePBI(const QuestionnaireInput& q) const {
    double care_sum = 0.0;
    int    care_n   = 0;

    for (const auto& [key, val] : q.items()) {
        if (key.rfind("pbi_care_", 0) == 0) {
            care_sum += val;
            ++care_n;
        }
    }

    if (care_n == 0) return 0.5;
    double mean = care_sum / care_n;
    return (mean - 1.0) / 3.0;   // 1–4 → 0–1
}

// ─────────────────────────────────────────────────────────────────────────────
// Integration:  composite = h² × snp_score + (1 - h²) × q_score
//              If no SNP, rely on questionnaire alone with uncertainty note.
// ─────────────────────────────────────────────────────────────────────────────
AxisScore AttachmentAxis::integrate(double q_score, double snp_score, bool has_snp) const {
    AxisScore out;
    out.axis_id      = 2;
    out.label        = "Attachment genetic basis";
    out.heritability = H2_ATTACHMENT;
    out.snp_informed = has_snp;

    if (has_snp) {
        out.raw = H2_ATTACHMENT * snp_score + (1.0 - H2_ATTACHMENT) * q_score;
    } else {
        // Questionnaire-only: scale down by h² (can only estimate phenotypic)
        out.raw = q_score * H2_ATTACHMENT / 0.42;  // normalised against max h²
        out.raw = std::clamp(out.raw, 0.0, 1.0);
    }

    // Interpretation bands
    if (out.raw >= 0.70)
        out.interpretation = "Strong genetic basis for secure attachment";
    else if (out.raw >= 0.45)
        out.interpretation = "Moderate genetic disposition toward attachment";
    else
        out.interpretation = "Lower genetic predisposition; environment likely dominant";

    return out;
}

// ─────────────────────────────────────────────────────────────────────────────
// Entry point
// ─────────────────────────────────────────────────────────────────────────────
AxisScore AttachmentAxis::compute() {
    double q_score   = 0.5;
    double snp_score = 0.5;
    bool   has_snp   = snp_.has_value();
    bool   has_q     = q_.has_value();

    if (has_q) {
        double ecr  = scoreECR_R(*q_);
        double pbi  = scorePBI(*q_);
        q_score = 0.65 * ecr + 0.35 * pbi;
    }

    if (has_snp) {
        double oxtr1  = scoreOXTR_rs53576(*snp_);
        double oxtr2  = scoreOXTR_rs2254298(*snp_);
        double avpr1a = scoreAVPR1a(*snp_);

        snp_score = 0.40 * oxtr1 + 0.35 * oxtr2 + 0.25 * avpr1a;

        // Store per-locus subscores for reporting
    }

    AxisScore result = integrate(q_score, snp_score, has_snp);

    // Subscores for report
    if (has_snp) {
        result.subscores["oxtr_rs53576"]   = scoreOXTR_rs53576(*snp_);
        result.subscores["oxtr_rs2254298"] = scoreOXTR_rs2254298(*snp_);
        result.subscores["avpr1a"]         = scoreAVPR1a(*snp_);
    }
    if (has_q) {
        result.subscores["ecr_r"]          = scoreECR_R(*q_);
        result.subscores["pbi_care"]       = scorePBI(*q_);
    }

    return result;
}

} // namespace fde
