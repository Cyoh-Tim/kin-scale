#pragma once
#include <string>
#include <map>

namespace fde {

/**
 * ResearchDB
 * ─────────────────────────────────────────────────────────────────────────────
 * Loads GWAS / twin-study reference data from JSON files in db_path/.
 *
 * Provides:
 *  - Heritability (h²) estimates per trait
 *  - SNP effect sizes (beta) for relevant loci
 *  - Population allele frequencies for Bayesian prior adjustment
 */
struct TraitRecord {
    std::string trait;
    double      h2        = 0.0;   // heritability estimate
    double      h2_se     = 0.0;   // standard error
    std::string reference;         // citation key
};

struct SNPEffect {
    std::string rsid;
    std::string trait;
    char        effect_allele = '.';
    double      beta          = 0.0;
    double      pval          = 1.0;
    double      eaf           = 0.5;  // effect allele frequency
};

class ResearchDB {
public:
    explicit ResearchDB(const std::string& db_path);

    double heritability(const std::string& trait, double fallback = 0.40) const;
    const SNPEffect* snpEffect(const std::string& rsid, const std::string& trait) const;

private:
    void load(const std::string& db_path);

    std::map<std::string, TraitRecord>             traits_;
    std::map<std::string, std::map<std::string, SNPEffect>> snp_effects_; // rsid→trait→effect
};

} // namespace fde
