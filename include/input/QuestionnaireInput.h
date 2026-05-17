#pragma once
#include <string>
#include <map>

namespace fde {

/**
 * QuestionnaireInput
 * ─────────────────────────────────────────────────────────────────────────────
 * Loads JSON or CSV questionnaire files.
 *
 * JSON schema:
 * {
 *   "subject_id": "S001",
 *   "items": {
 *     "ecr_anxiety_1": 4,
 *     "ecr_avoidance_1": 2,
 *     "big5_neuroticism_1": 5,
 *     "pbi_care_1": 3,
 *     ...
 *   }
 * }
 *
 * CSV schema (two columns):  key,value
 */
class QuestionnaireInput {
public:
    explicit QuestionnaireInput(const std::string& path);

    const std::map<std::string, double>& items() const { return items_; }
    const std::string& subjectId() const { return subject_id_; }

    // Get a single item; returns defaultVal if missing
    double get(const std::string& key, double defaultVal = 0.5) const;

private:
    void loadJSON(const std::string& path);
    void loadCSV(const std::string& path);

    std::map<std::string, double> items_;
    std::string subject_id_;
};

} // namespace fde
