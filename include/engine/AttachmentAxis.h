#pragma once
#include "engine/AxisScore.h"
#include "input/SNPInput.h"
#include "input/QuestionnaireInput.h"
#include "db/ResearchDB.h"
#include <optional>

namespace fde {

/**
 * AttachmentAxis  (Axis 2)
 * ─────────────────────────────────────────────────────────────────────────────
 * Estimates genetic contribution to attachment style and family-bonding
 * capacity, drawing on:
 *
 *  SNP loci:
 *    rs53576   – OXTR  (G/G = higher empathy & social bonding)
 *    rs2254298 – OXTR  (A allele = anxious attachment risk)
 *    rs1042615 – AVPR1a (vasopressin V1a receptor)
 *    rs3021529 – AVPR1a (pair-bonding association)
 *
 *  Questionnaire domains:
 *    ECR-R subscales (Anxiety / Avoidance)
 *    Parental bonding instrument proxy items
 *
 *  Research references baked into ResearchDB:
 *    Feldman et al. 2012 (OXTR & parental bonding)
 *    Walum et al. 2008  (AVPR1a & pair-bonding)
 *    h² estimates from Fraley & Roisman 2019 review (~40–45%)
 */
class AttachmentAxis {
public:
    AttachmentAxis(const ResearchDB& db,
                   const std::optional<QuestionnaireInput>& q,
                   const std::optional<SNPInput>& snp);

    AxisScore compute();

private:
    // SNP scoring
    double scoreOXTR_rs53576(const SNPInput& snp) const;
    double scoreOXTR_rs2254298(const SNPInput& snp) const;
    double scoreAVPR1a(const SNPInput& snp) const;

    // Questionnaire scoring
    double scoreECR_R(const QuestionnaireInput& q) const;
    double scorePBI(const QuestionnaireInput& q) const;

    // Combine with heritability weighting
    AxisScore integrate(double q_score, double snp_score, bool has_snp) const;

    const ResearchDB&                    db_;
    const std::optional<QuestionnaireInput>& q_;
    const std::optional<SNPInput>&       snp_;

    // h² from literature (Fraley & Roisman 2019)
    static constexpr double H2_ATTACHMENT = 0.42;
};

} // namespace fde
