#!/usr/bin/env bash
set -euo pipefail
project_dir=$(cd "$(dirname "$0")/.." && pwd)
sdk_prefix=${DALI_SDK_PREFIX:-"$HOME/dali-env/opt"}
export PKG_CONFIG_PATH="$sdk_prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export LD_LIBRARY_PATH="${TEAM_LANGUAGE_RUNTIME_PATH:+$TEAM_LANGUAGE_RUNTIME_PATH:}$sdk_prefix/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
build_dir=${TEAM_POC_BUILD_DIR:-"$project_dir/build-multi-language"}
font_config=$(python3 "$project_dir/tools/simulator/prepare-fontconfig.py" "$build_dir")
export FONTCONFIG_FILE="$font_config"
cmake -S "$project_dir" -B "$build_dir" -DTEAM_POC_SIMULATOR=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build "$build_dir" -j "${TEAM_POC_JOBS:-4}"
exec "$build_dir/team-simulator" "$@"
