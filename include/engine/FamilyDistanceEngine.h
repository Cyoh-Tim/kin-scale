#pragma once
#include <string>
#include <vector>
#include <optional>
#include <memory>
#include "engine/AxisScore.h"
#include "engine/CompositeScore.h"
#include "input/QuestionnaireInput.h"
#include "input/SNPInput.h"
#include "db/ResearchDB.h"

namespace fde {

/**
 * FamilyDistanceEngine
 * ─────────────────────────────────────────────────────────────────────────────
 * 3-axis integrated scorer for genetic contributions to family-distance.
 *
 *  Axis 1 – Temperament heritability  (Big5 / EAS / EATQ)
 *  Axis 2 – Attachment genetic basis  (OXTR / AVPR1a polymorphisms)
 *  Axis 3 – Behavioural-genetics h²   (twin/GWAS weighted composite)
 *
 * Typical usage:
 *   auto eng = fde::FamilyDistanceEngine::create("data/gwas_ref");
 *   eng->loadQuestionnaire("data/subject_q.json");
 *   eng->loadSNP("data/subject.vcf");          // optional
 *   auto report = eng->compute();
 */
class FamilyDistanceEngine {
public:
    // ── Factory ──────────────────────────────────────────────────────────────
    static std::unique_ptr<FamilyDistanceEngine>
        create(const std::string& db_path = "data/gwas_ref");

    // ── Data loading ─────────────────────────────────────────────────────────

    /// Load questionnaire responses (JSON or CSV)
    void loadQuestionnaire(const std::string& path);

    /// Load SNP file (VCF 4.x / 23andMe raw / AncestryDNA raw)
    /// Optional – questionnaire-only mode is supported.
    void loadSNP(const std::string& path);

    // ── Computation ──────────────────────────────────────────────────────────

    /// Run all three axes and produce a CompositeScore.
    CompositeScore compute();

    /// Run a single axis independently.
    AxisScore computeAxis(int axis_id);    // 1, 2, or 3

    // ── Configuration ────────────────────────────────────────────────────────

    struct Config {
        double axis1_weight = 0.35;   // temperament
        double axis2_weight = 0.35;   // attachment
        double axis3_weight = 0.30;   // behavioural-genetics
        bool   use_snp_boost = true;  // SNP data amplifies questionnaire signal
        double env_correction = 0.10; // environmental noise floor correction
    };

    void setConfig(const Config& cfg);
    const Config& getConfig() const { return config_; }

private:
    FamilyDistanceEngine() = default;

    AxisScore computeTemperamentAxis();   // Axis 1
    AxisScore computeAttachmentAxis();    // Axis 2
    AxisScore computeBehavGenAxis();      // Axis 3

    Config config_;
    std::unique_ptr<ResearchDB>        db_;
    std::optional<QuestionnaireInput>  questionnaire_;
    std::optional<SNPInput>            snp_;
};

} // namespace fde
