# FamilyDistanceEngine

C++ research engine that estimates the genetic contribution to psychological family-distance.

As children grow into adults, the emotional gap between them and their family is not just a cultural or personal problem. Behavioral genetics and evolutionary psychology suggest that heritable traits play a measurable role. This engine tries to quantify that.

## How It Works

Three axes are combined into a single composite score:

- **Axis 1 — Temperament Heritability:** Big5 personality traits (Neuroticism, Agreeableness, Extraversion) with SNP support for COMT rs4680 and DRD4 rs1800955
- **Axis 2 — Attachment Genetic Basis:** Oxytocin receptor gene (OXTR rs53576, rs2254298) and vasopressin receptor (AVPR1a), combined with ECR-R questionnaire
- **Axis 3 — Behavioural-Genetics Composite:** h²-weighted score from twin/GWAS literature, with ACE model correction to isolate additive genetic variance from shared environment

Input can be questionnaire-only or questionnaire + SNP file. Both modes are supported.

## Architecture

```
Input Layer
  ├── QuestionnaireInput   JSON / CSV questionnaire (ECR-R, Big5, PBI items)
  ├── SNPInput             VCF 4.x / 23andMe / AncestryDNA raw file
  └── ResearchDB           GWAS & twin-study h² reference data

Engine Core  (FamilyDistanceEngine)
  ├── TemperamentAxis      Axis 1
  ├── AttachmentAxis       Axis 2
  ├── BehavGenAxis         Axis 3
  └── CompositeScore       weighted integration + percentile estimate

Output Layer
  ├── Reporter             plain text / JSON / CSV
  └── fde_cli              command-line interface
```

## Build

Requires cmake 3.28+, g++ or clang with C++20 support, and internet access for first build (fetches nlohmann/json and doctest via FetchContent).

```bash
bash build.sh
```

## Usage

```bash
# questionnaire + SNP
./build/fde_cli \
  --db data/gwas_ref \
  --questionnaire data/questionnaire/sample_subject.json \
  --snp data/questionnaire/sample_subject.vcf

# questionnaire only
./build/fde_cli \
  --db data/gwas_ref \
  --questionnaire data/questionnaire/sample_subject.json

# save as JSON
./build/fde_cli \
  --db data/gwas_ref \
  --questionnaire data/questionnaire/sample_subject.json \
  --format json \
  --output result.json
```

## Score Interpretation

| Composite | Band | Meaning |
|-----------|------|---------|
| 0.00–0.30 | Low | Environmental factors dominant |
| 0.30–0.60 | Moderate | Mixed genetic and environmental |
| 0.60–0.80 | High | Notable heritable component |
| 0.80–1.00 | Very high | Strong genetic signal |

These scores reflect population-level heritability estimates from the literature, not deterministic predictions for individuals. Always interpret in context. Not for clinical use.

## Key References

| Reference | Contribution |
|-----------|-------------|
| Fraley & Roisman 2019 (Annual Review of Dev. Psych.) | h² for attachment styles (~40–45%) |
| Vukasovic & Bratko 2015 (Psych. Bulletin) | Big5 heritability meta-analysis |
| Feldman et al. 2012 (Neuropsychopharmacology) | OXTR rs53576 and parental bonding |
| Walum et al. 2008 (PNAS) | AVPR1a and pair-bonding in humans |
| Burt 2009 (Psych. Bulletin) | Family cohesion heritability (h²≈35%) |

## Roadmap

- [ ] Time-series tracking (multiple sessions per subject)
- [ ] R / Python bindings
- [ ] Visualisation output (radar chart data)
- [ ] Polygenic score (PGS) integration for broader SNP coverage
