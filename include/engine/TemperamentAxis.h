#pragma once
#include "engine/AxisScore.h"
#include "input/SNPInput.h"
#include "input/QuestionnaireInput.h"
#include "db/ResearchDB.h"
#include <optional>

namespace fde {

/**
 * TemperamentAxis  (Axis 1)
 * ─────────────────────────────────────────────────────────────────────────────
 * Estimates the heritable contribution of temperament/personality to
 * family-distance behaviour.
 *
 * Traits scored:
 *   Neuroticism      h²≈0.48  (emotional reactivity, stress sensitivity)
 *   Agreeableness    h²≈0.40  (prosocial tendency, family warmth)
 *   Extraversion     h²≈0.54  (social engagement drive)
 *
 * SNP loci used:
 *   rs4680  (COMT Val158Met) – dopamine catabolism → stress reactivity
 *   rs1800955 (DRD4 –521C/T) – D4 receptor → novelty seeking / family engagement
 *
 * References:
 *   Vukasovic & Bratko 2015 – Big5 heritability meta-analysis
 *   Stein et al. 2006       – COMT & neuroticism
 */
class TemperamentAxis {
public:
    TemperamentAxis(const ResearchDB& db,
                    const std::optional<QuestionnaireInput>& q,
                    const std::optional<SNPInput>& snp);

    AxisScore compute();

private:
    double scoreBig5_questionnaire() const;
    double scoreCOMT(const SNPInput& snp) const;
    double scoreDRD4(const SNPInput& snp) const;

    const ResearchDB&                    db_;
    const std::optional<QuestionnaireInput>& q_;
    const std::optional<SNPInput>&       snp_;

    static constexpr double H2_TEMPERAMENT = 0.46; // average across Big5 traits
};

} // namespace fde
