#!/usr/bin/env bash
# FamilyDistanceEngine — 빌드 스크립트
# 사용법: bash build.sh
set -e
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "==> [1/2] CMake 구성 (첫 실행 시 nlohmann/json, doctest 다운로드)..."
cmake -B build \
      -DCMAKE_BUILD_TYPE=Release \
      -DBUILD_TESTS=ON \
      -DBUILD_CLI=ON

echo ""
echo "==> [2/2] 빌드..."
cmake --build build --parallel

echo ""
echo "=============================================="
echo "  빌드 완료!"
echo ""
echo "  실행 예시 (텍스트 리포트):"
echo "    ./build/fde_cli \\"
echo "      --db data/gwas_ref \\"
echo "      --questionnaire data/questionnaire/sample_subject.json \\"
echo "      --snp data/questionnaire/sample_subject.vcf"
echo ""
echo "  JSON으로 저장:"
echo "    ./build/fde_cli \\"
echo "      --db data/gwas_ref \\"
echo "      --questionnaire data/questionnaire/sample_subject.json \\"
echo "      --format json --output result.json"
echo ""
echo "  테스트:"
echo "    cd build && ctest --output-on-failure"
echo "=============================================="
