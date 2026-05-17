#include "input/QuestionnaireInput.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>

namespace fde {

QuestionnaireInput::QuestionnaireInput(const std::string& path) {
    // Detect format by extension
    auto ext = path.substr(path.find_last_of('.') + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    if (ext == "json")       loadJSON(path);
    else if (ext == "csv")   loadCSV(path);
    else throw std::runtime_error("Unsupported questionnaire format: " + ext);
}

void QuestionnaireInput::loadJSON(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Cannot open questionnaire: " + path);
    nlohmann::json j;
    f >> j;

    if (j.contains("subject_id")) subject_id_ = j["subject_id"].get<std::string>();
    if (j.contains("items")) {
        for (auto& [key, val] : j["items"].items())
            items_[key] = val.get<double>();
    }
}

void QuestionnaireInput::loadCSV(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Cannot open questionnaire: " + path);
    std::string line;
    bool first = true;
    while (std::getline(f, line)) {
        if (first) { first = false; continue; }  // skip header
        auto comma = line.find(',');
        if (comma == std::string::npos) continue;
        std::string key = line.substr(0, comma);
        double val = std::stod(line.substr(comma + 1));
        items_[key] = val;
    }
}

double QuestionnaireInput::get(const std::string& key, double defaultVal) const {
    auto it = items_.find(key);
    return (it != items_.end()) ? it->second : defaultVal;
}

} // namespace fde
