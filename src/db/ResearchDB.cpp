#include "db/ResearchDB.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>
#include <stdexcept>

namespace fde {

ResearchDB::ResearchDB(const std::string& db_path) {
    load(db_path);
}

void ResearchDB::load(const std::string& db_path) {
    namespace fs = std::filesystem;

    // Load all .json files found in db_path
    for (auto& entry : fs::directory_iterator(db_path)) {
        if (entry.path().extension() != ".json") continue;

        std::ifstream f(entry.path());
        if (!f) continue;
        nlohmann::json j;
        f >> j;

        if (j.contains("traits")) {
            for (auto& t : j["traits"]) {
                TraitRecord rec;
                rec.trait     = t.value("trait",     "");
                rec.h2        = t.value("h2",        0.0);
                rec.h2_se     = t.value("h2_se",     0.0);
                rec.reference = t.value("reference", "");
                traits_[rec.trait] = rec;
            }
        }

        if (j.contains("snp_effects")) {
            for (auto& s : j["snp_effects"]) {
                SNPEffect eff;
                eff.rsid           = s.value("rsid",          "");
                eff.trait          = s.value("trait",         "");
                std::string ea     = s.value("effect_allele", ".");
                eff.effect_allele  = ea.empty() ? '.' : ea[0];
                eff.beta           = s.value("beta",          0.0);
                eff.pval           = s.value("pval",          1.0);
                eff.eaf            = s.value("eaf",           0.5);
                snp_effects_[eff.rsid][eff.trait] = eff;
            }
        }
    }
}

double ResearchDB::heritability(const std::string& trait, double fallback) const {
    auto it = traits_.find(trait);
    return (it != traits_.end()) ? it->second.h2 : fallback;
}

const SNPEffect* ResearchDB::snpEffect(const std::string& rsid,
                                        const std::string& trait) const {
    auto outer = snp_effects_.find(rsid);
    if (outer == snp_effects_.end()) return nullptr;
    auto inner = outer->second.find(trait);
    if (inner == outer->second.end()) return nullptr;
    return &inner->second;
}

} // namespace fde
