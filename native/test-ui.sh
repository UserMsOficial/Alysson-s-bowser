#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
for suite in native/test*.cjs; do
  echo "$suite"
  timeout 75 node "$suite"
done
