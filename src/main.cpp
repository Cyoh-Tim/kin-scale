#include "engine/FamilyDistanceEngine.h"
#include "output/Reporter.h"
#include <iostream>
#include <string>
#include <map>

static std::map<std::string, std::string> parseArgs(int argc, char* argv[]) {
    std::map<std::string, std::string> args;
    for (int i = 1; i < argc; ++i) {
        std::string key = argv[i];
        if (key.rfind("--", 0) == 0 && i + 1 < argc)
            args[key.substr(2)] = argv[++i];
        else if (key == "--help")
            args["help"] = "1";
    }
    return args;
}

static void printHelp() {
    std::cout <<
R"(FamilyDistanceEngine CLI  v0.1.0
Usage:
  fde_cli --db <gwas_dir> [--questionnaire <file>] [--snp <file>]
          [--output <file>] [--format json|csv|text]
          [--axis1-weight 0.35] [--axis2-weight 0.35] [--axis3-weight 0.30]

Options:
  --db              GWAS reference JSON directory          [required]
  --questionnaire   JSON or CSV questionnaire file         [optional]
  --snp             VCF / 23andMe / AncestryDNA SNP file  [optional]
  --output          Output file path (default: stdout)
  --format          Output format: text(default), json, csv
  --axis1-weight    Temperament axis weight    (default: 0.35)
  --axis2-weight    Attachment axis weight     (default: 0.35)
  --axis3-weight    Behav-gen axis weight      (default: 0.30)
  --help            Show this help

At least one of --questionnaire or --snp is required.
)" << "\n";
}

int main(int argc, char* argv[]) {
    auto args = parseArgs(argc, argv);

    if (args.count("help") || argc == 1) { printHelp(); return 0; }
    if (!args.count("db")) {
        std::cerr << "Error: --db is required.\n"; return 1;
    }
    if (!args.count("questionnaire") && !args.count("snp")) {
        std::cerr << "Error: at least one of --questionnaire or --snp is required.\n"; return 1;
    }

    try {
        auto eng = fde::FamilyDistanceEngine::create(args["db"]);

        fde::FamilyDistanceEngine::Config cfg;
        if (args.count("axis1-weight")) cfg.axis1_weight = std::stod(args["axis1-weight"]);
        if (args.count("axis2-weight")) cfg.axis2_weight = std::stod(args["axis2-weight"]);
        if (args.count("axis3-weight")) cfg.axis3_weight = std::stod(args["axis3-weight"]);
        eng->setConfig(cfg);

        if (args.count("questionnaire")) eng->loadQuestionnaire(args["questionnaire"]);
        if (args.count("snp"))           eng->loadSNP(args["snp"]);

        auto result = eng->compute();

        // Determine format
        fde::ReportFormat fmt = fde::ReportFormat::PlainText;
        if (args.count("format")) {
            if (args["format"] == "json") fmt = fde::ReportFormat::JSON;
            else if (args["format"] == "csv") fmt = fde::ReportFormat::CSV;
        }

        fde::Reporter reporter(fmt);

        if (args.count("output"))
            reporter.writeFile(result, args["output"]);
        else
            reporter.write(result, std::cout);

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
