#!/bin/bash
# THANOS_PLUS_HARDCORE veri hattı: 95 depo → imzalar + .inc tabloları
set -e
cd "$(dirname "$0")/.."
python3 tools/hardcore_extract.py > /tmp/hardcore_extract_report.json
python3 tools/hardcore_gen_inc.py
