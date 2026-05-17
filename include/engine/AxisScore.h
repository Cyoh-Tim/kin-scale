#pragma once
#include <string>
#include <vector>
#include <map>

namespace fde {

// ── Single-axis result ────────────────────────────────────────────────────────
struct AxisScore {
    int    axis_id   = 0;      // 1 / 2 / 3
    double raw       = 0.0;    // 0.0–1.0, raw normalised score
    double weighted  = 0.0;    // raw × axis weight
    double heritability = 0.0; // h² estimate used (0–1)
    bool   snp_informed = false;

    // Sub-scores for individual traits / SNPs
    std::map<std::string, double> subscores;
    std::string label;         // human-readable axis name
    std::string interpretation;
};

// ── Three-axis composite ──────────────────────────────────────────────────────
struct CompositeScore {
    AxisScore axis1;   // Temperament
    AxisScore axis2;   // Attachment
    AxisScore axis3;   // Behavioural-genetics

    double composite   = 0.0;  // final weighted sum (0–1)
    double percentile  = 0.0;  // vs. reference population (0–100)

    // Classification bands
    // 0.00–0.30 : Low genetic contribution
    // 0.30–0.60 : Moderate
    // 0.60–0.80 : High
    // 0.80–1.00 : Very high
    std::string band;
    std::string summary;

    // Metadata
    bool questionnaire_only = true;  // false if SNP data was used
    std::string subject_id;
    std::string computed_at;         // ISO-8601 timestamp
};

} // namespace fde
