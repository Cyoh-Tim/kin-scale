#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <optional>
#include <cstdint>

namespace fde {

// ── Single variant record ─────────────────────────────────────────────────────
struct SNPRecord {
    std::string rsid;       // e.g. "rs53576"
    std::string chrom;      // "1" .. "22", "X", "Y", "MT"
    uint32_t    pos  = 0;
    char        ref  = '.';
    char        alt  = '.';
    char        gt1  = '.'; // allele 1 (phased or unphased)
    char        gt2  = '.'; // allele 2
    float       qual = 0.f;
    std::string filter;     // "PASS" or reason
    bool        phased = false;
};

// ── File format detector ──────────────────────────────────────────────────────
enum class SNPFormat { VCF, Format23andMe, AncestryDNA, Unknown };

// ── Input loader ──────────────────────────────────────────────────────────────
class SNPInput {
public:
    explicit SNPInput(const std::string& path);

    // Format detection (reads first ~10 lines)
    static SNPFormat detectFormat(const std::string& path);

    // Accessors
    const std::vector<SNPRecord>& records() const { return records_; }
    size_t count() const { return records_.size(); }
    SNPFormat format() const { return format_; }

    // Lookup by rsID (O(1) after build)
    std::optional<SNPRecord> find(const std::string& rsid) const;

    // Subset relevant to FDE analysis (OXTR, AVPR1a, COMT, DRD4, SERT loci)
    std::vector<SNPRecord> relevantSNPs() const;

    // Genotype helpers
    static bool isHomozygous(const SNPRecord& r);
    static bool isHeterozygous(const SNPRecord& r);
    static std::string genotypeString(const SNPRecord& r); // e.g. "AA", "AG"

private:
    void parseVCF(const std::string& path);
    void parse23andMe(const std::string& path);
    void parseAncestryDNA(const std::string& path);
    void buildIndex();

    std::vector<SNPRecord>                      records_;
    std::unordered_map<std::string, size_t>     index_;   // rsid → records_ idx
    SNPFormat                                   format_ = SNPFormat::Unknown;
};

} // namespace fde
