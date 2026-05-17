#include "engine/FamilyDistanceEngine.h"
#include "engine/TemperamentAxis.h"
#include "engine/AttachmentAxis.h"
#include "engine/BehavGenAxis.h"
#include <stdexcept>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <algorithm>

namespace fde {

// ─────────────────────────────────────────────────────────────────────────────
// Factory
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<FamilyDistanceEngine>
FamilyDistanceEngine::create(const std::string& db_path) {
    auto eng = std::unique_ptr<FamilyDistanceEngine>(new FamilyDistanceEngine());
    eng->db_ = std::make_unique<ResearchDB>(db_path);
    return eng;
}

// ─────────────────────────────────────────────────────────────────────────────
// Loaders
// ─────────────────────────────────────────────────────────────────────────────
void FamilyDistanceEngine::loadQuestionnaire(const std::string& path) {
    questionnaire_.emplace(path);
}

void FamilyDistanceEngine::loadSNP(const std::string& path) {
    snp_.emplace(path);
}

void FamilyDistanceEngine::setConfig(const Config& cfg) {
    config_ = cfg;
}

// ─────────────────────────────────────────────────────────────────────────────
// Per-axis helpers
// ─────────────────────────────────────────────────────────────────────────────
AxisScore FamilyDistanceEngine::computeTemperamentAxis() {
    TemperamentAxis ax(*db_, questionnaire_, snp_);
    auto score = ax.compute();
    score.weighted = score.raw * config_.axis1_weight;
    return score;
}

AxisScore FamilyDistanceEngine::computeAttachmentAxis() {
    AttachmentAxis ax(*db_, questionnaire_, snp_);
    auto score = ax.compute();
    score.weighted = score.raw * config_.axis2_weight;
    return score;
}

AxisScore FamilyDistanceEngine::computeBehavGenAxis() {
    BehavGenAxis ax(*db_, questionnaire_, snp_, config_.env_correction);
    auto score = ax.compute();
    score.weighted = score.raw * config_.axis3_weight;
    return score;
}

// ─────────────────────────────────────────────────────────────────────────────
// Public single-axis entry
// ─────────────────────────────────────────────────────────────────────────────
AxisScore FamilyDistanceEngine::computeAxis(int axis_id) {
    if (!db_) throw std::runtime_error("ResearchDB not loaded");
    switch (axis_id) {
        case 1: return computeTemperamentAxis();
        case 2: return computeAttachmentAxis();
        case 3: return computeBehavGenAxis();
        default: throw std::invalid_argument("axis_id must be 1, 2, or 3");
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Band classification
// ─────────────────────────────────────────────────────────────────────────────
static std::string classifyBand(double composite) {
    if (composite >= 0.80) return "Very high";
    if (composite >= 0.60) return "High";
    if (composite >= 0.30) return "Moderate";
    return "Low";
}

// Rough percentile approximation based on normal distribution assumption
// (population mean ~0.45, sd ~0.15 from simulated reference data)
static double approxPercentile(double composite) {
    constexpr double POP_MEAN = 0.45;
    constexpr double POP_SD   = 0.15;
    double z = (composite - POP_MEAN) / POP_SD;
    // Approximation of standard normal CDF (Abramowitz & Stegun)
    double t = 1.0 / (1.0 + 0.2316419 * std::abs(z));
    double poly = t * (0.319381530 + t * (-0.356563782
                + t * (1.781477937 + t * (-1.821255978 + t * 1.330274429))));
    double cdf = 1.0 - (1.0 / std::sqrt(2.0 * M_PI))
                       * std::exp(-0.5 * z * z) * poly;
    if (z < 0) cdf = 1.0 - cdf;
    return std::clamp(cdf * 100.0, 0.0, 100.0);
}

// ISO-8601 timestamp
static std::string nowISO() {
    auto now = std::chrono::system_clock::now();
    auto t   = std::chrono::system_clock::to_time_t(now);
    std::ostringstream ss;
    ss << std::put_time(std::gmtime(&t), "%Y-%m-%dT%H:%M:%SZ");
    return ss.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// Main compute
// ─────────────────────────────────────────────────────────────────────────────
CompositeScore FamilyDistanceEngine::compute() {
    if (!db_) throw std::runtime_error("ResearchDB not loaded");
    if (!questionnaire_ && !snp_)
        throw std::runtime_error("No input loaded. Call loadQuestionnaire() and/or loadSNP()");

    CompositeScore result;
    result.axis1 = computeTemperamentAxis();
    result.axis2 = computeAttachmentAxis();
    result.axis3 = computeBehavGenAxis();

    // Normalise weights (in case user set non-unit-sum config)
    double total_w = config_.axis1_weight + config_.axis2_weight + config_.axis3_weight;
    result.composite = (result.axis1.weighted + result.axis2.weighted + result.axis3.weighted)
                     / total_w;
    result.composite  = std::clamp(result.composite, 0.0, 1.0);
    result.percentile = approxPercentile(result.composite);
    result.band       = classifyBand(result.composite);

    result.questionnaire_only = !snp_.has_value();
    result.computed_at        = nowISO();

    if (questionnaire_)
        result.subject_id = questionnaire_->subjectId();

    // Build plain-language summary
    std::ostringstream ss;
    ss << "Composite genetic contribution to family-distance: "
       << result.band << " (" << std::round(result.composite * 100) << "/100). ";
    ss << "Strongest axis: ";
    if (result.axis1.raw >= result.axis2.raw && result.axis1.raw >= result.axis3.raw)
        ss << "Temperament (Axis 1).";
    else if (result.axis2.raw >= result.axis3.raw)
        ss << "Attachment genetics (Axis 2).";
    else
        ss << "Behavioural-genetics composite (Axis 3).";
    result.summary = ss.str();

    return result;
}

} // namespace fde
