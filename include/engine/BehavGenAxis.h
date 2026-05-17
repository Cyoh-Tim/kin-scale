#pragma once
#include "engine/AxisScore.h"
#include "input/SNPInput.h"
#include "input/QuestionnaireInput.h"
#include "db/ResearchDB.h"
#include <optional>

namespace fde {

/**
 * BehavGenAxis  (Axis 3)
 * ─────────────────────────────────────────────────────────────────────────────
 * Behavioural-genetics composite axis.
 *
 * Draws on:
 *   - Trait-specific h² estimates from ResearchDB (twin/GWAS literature)
 *   - SLC6A4 (5-HTTLPR, rs4795541): serotonin transporter → anxiety & attachment
 *   - Environmental correction: shared-environment (c²) variance removed
 *     so the score reflects only additive genetic (A) components from ACE.
 *
 * Environmental noise floor:
 *   Family-distance phenotype has substantial c² (~20–25%) from shared
 *   environment. The engine subtracts this to isolate the genetic signal.
 *
 * References:
 *   Burt 2009      – family cohesion h² (35%)
 *   Caspi et al. 2003 – 5-HTTLPR & stress-reactive behaviour
 *   Polderman et al. 2015 – meta-analysis of twin heritabilities
 */
class BehavGenAxis {
public:
    BehavGenAxis(const ResearchDB& db,
                 const std::optional<QuestionnaireInput>& q,
                 const std::optional<SNPInput>& snp,
                 double env_correction = 0.10);

    AxisScore compute();

private:
    double scoreSERT(const SNPInput& snp) const;
    double scoreQuestionnaire() const;
    double applyACE_correction(double raw_score) const;

    const ResearchDB&                    db_;
    const std::optional<QuestionnaireInput>& q_;
    const std::optional<SNPInput>&       snp_;
    double env_correction_;

    // h² from Burt 2009 for family cohesion
    static constexpr double H2_FAMILY_COHESION = 0.35;
    // Shared-environment estimate (c²) to subtract
    static constexpr double C2_SHARED_ENV      = 0.22;
};

} // namespace fde
