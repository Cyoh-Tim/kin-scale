#include "output/Reporter.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <stdexcept>

namespace fde {

Reporter::Reporter(ReportFormat fmt) : fmt_(fmt) {}

void Reporter::write(const CompositeScore& score, std::ostream& out) const {
    switch (fmt_) {
        case ReportFormat::PlainText: writePlainText(score, out); break;
        case ReportFormat::JSON:      writeJSON(score, out);      break;
        case ReportFormat::CSV:       writeCSV(score, out);       break;
    }
}

void Reporter::writeFile(const CompositeScore& score, const std::string& path) const {
    std::ofstream f(path);
    if (!f) throw std::runtime_error("Cannot write report to: " + path);
    write(score, f);
}

// ─────────────────────────────────────────────────────────────────────────────
// Plain text (terminal-friendly)
// ─────────────────────────────────────────────────────────────────────────────
static std::string bar(double v, int width = 28) {
    int filled = static_cast<int>(std::clamp(v, 0.0, 1.0) * width);
    return std::string(filled, '#') + std::string(width - filled, '-');
}

void Reporter::writePlainText(const CompositeScore& c, std::ostream& out) const {
    out << "\n==============================================\n";
    out << "  FamilyDistanceEngine  -  Analysis Report\n";
    out << "==============================================\n";
    out << "  Subject  : " << (c.subject_id.empty() ? "unknown" : c.subject_id) << "\n";
    out << "  Computed : " << c.computed_at << "\n";
    out << "  Mode     : " << (c.questionnaire_only ? "Questionnaire only" : "Questionnaire + SNP") << "\n\n";

    auto printAxis = [&](const AxisScore& a) {
        out << "  Axis " << a.axis_id << "  " << a.label << "\n";
        out << "    Score : [" << bar(a.raw) << "]  "
            << static_cast<int>(std::round(a.raw * 100)) << "/100\n";
        out << "    h2    : " << std::fixed << std::setprecision(2) << a.heritability << "\n";
        out << "    SNP   : " << (a.snp_informed ? "yes" : "no") << "\n";
        out << "    Note  : " << a.interpretation << "\n";
        if (!a.subscores.empty()) {
            out << "    Subscores:\n";
            for (const auto& [k, v] : a.subscores)
                out << "      " << k << " = " << std::setprecision(3) << v << "\n";
        }
        out << "\n";
    };

    printAxis(c.axis1);
    printAxis(c.axis2);
    printAxis(c.axis3);

    out << "  -- Composite ----------------------------------\n";
    out << "    [" << bar(c.composite) << "]  "
        << static_cast<int>(std::round(c.composite * 100)) << "/100\n";
    out << "    Band       : " << c.band << "\n";
    out << "    Percentile : " << static_cast<int>(std::round(c.percentile)) << "th\n\n";
    out << "  " << c.summary << "\n";
    out << "==============================================\n\n";
}

// ─────────────────────────────────────────────────────────────────────────────
// JSON
// ─────────────────────────────────────────────────────────────────────────────
static nlohmann::json axisJson(const AxisScore& a) {
    return {
        {"axis_id",       a.axis_id},
        {"label",         a.label},
        {"raw",           a.raw},
        {"weighted",      a.weighted},
        {"heritability",  a.heritability},
        {"snp_informed",  a.snp_informed},
        {"interpretation",a.interpretation},
        {"subscores",     a.subscores}
    };
}

void Reporter::writeJSON(const CompositeScore& c, std::ostream& out) const {
    nlohmann::json j = {
        {"subject_id",         c.subject_id},
        {"computed_at",        c.computed_at},
        {"composite",          c.composite},
        {"percentile",         c.percentile},
        {"band",               c.band},
        {"summary",            c.summary},
        {"questionnaire_only", c.questionnaire_only},
        {"axis1",              axisJson(c.axis1)},
        {"axis2",              axisJson(c.axis2)},
        {"axis3",              axisJson(c.axis3)}
    };
    out << j.dump(2) << "\n";
}

// ─────────────────────────────────────────────────────────────────────────────
// CSV  (one row per axis + a composite row)
// ─────────────────────────────────────────────────────────────────────────────
void Reporter::writeCSV(const CompositeScore& c, std::ostream& out) const {
    out << "subject_id,computed_at,type,label,raw,weighted,heritability,snp_informed,interpretation\n";

    auto row = [&](const AxisScore& a) {
        out << c.subject_id << ","
            << c.computed_at << ","
            << "axis,"
            << a.label << ","
            << a.raw << ","
            << a.weighted << ","
            << a.heritability << ","
            << (a.snp_informed ? "1" : "0") << ","
            << "\"" << a.interpretation << "\"\n";
    };

    row(c.axis1);
    row(c.axis2);
    row(c.axis3);

    out << c.subject_id << ","
        << c.computed_at << ","
        << "composite,"
        << "Composite," 
        << c.composite << ","
        << c.composite << ","
        << "," << "," 
        << "\"" << c.summary << "\"\n";
}

} // namespace fde
