#pragma once
#include "engine/AxisScore.h"
#include <string>
#include <ostream>

namespace fde {

enum class ReportFormat { PlainText, JSON, CSV };

/**
 * Reporter
 * ─────────────────────────────────────────────────────────────────────────────
 * Serialises a CompositeScore to plain text, JSON, or CSV.
 * All output goes to a std::ostream so callers can target stdout, a file,
 * or a std::ostringstream for in-process use.
 */
class Reporter {
public:
    explicit Reporter(ReportFormat fmt = ReportFormat::PlainText);

    void write(const CompositeScore& score, std::ostream& out) const;

    // Convenience: write to file path
    void writeFile(const CompositeScore& score, const std::string& path) const;

private:
    void writePlainText(const CompositeScore& score, std::ostream& out) const;
    void writeJSON(const CompositeScore& score, std::ostream& out) const;
    void writeCSV(const CompositeScore& score, std::ostream& out) const;

    ReportFormat fmt_;
};

} // namespace fde
