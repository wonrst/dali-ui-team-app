#!/bin/bash
set -euo pipefail
project_dir=$(cd "$(dirname "$0")/.." && pwd)
# Use an explicit local TV SDK snapshot, never the host SDK or a rolling repository.
: "${TEAM_TV_INPUTS:?Set TEAM_TV_INPUTS to the validated TV build-inputs directory}"
inputs=$(realpath "$TEAM_TV_INPUTS")
build_root=${TEAM_GBS_ROOT:-$project_dir/artifacts/gbs-multi-language-armv7l}
for file in gbs.conf tizen_10.1.conf; do
  test -f "$inputs/$file" || { echo "Missing TV build input: $inputs/$file" >&2; exit 1; }
done
repositories=(-R "$inputs")
for repo in compat-repo cached-repo adaptor-build-inputs appfw-dependencies tv-ui; do
  test -d "$inputs/$repo" || { echo "Missing TV repository: $inputs/$repo" >&2; exit 1; }
  repositories+=(-R "$inputs/$repo")
done
if [[ -n ${TEAM_SDK_REPO:-} ]]; then
  test -d "$TEAM_SDK_REPO" || { echo "Missing multi-language SDK repository: $TEAM_SDK_REPO" >&2; exit 1; }
  repositories+=(-R "$(realpath "$TEAM_SDK_REPO")")
fi
for repo in "${TEAM_BASE_REPO:-}" "${TEAM_PLATFORM_REPO:-}"; do
  [[ -z "$repo" ]] || repositories+=(-R "$repo")
done
cd "$project_dir"
exec gbs --conf "$inputs/gbs.conf" build -A armv7l -P tizen_10.1 \
  -B "$build_root" -D "$inputs/tizen_10.1.conf" --skip-conf-repos "${repositories[@]}" \
  --threads "${TEAM_JOBS:-4}" --define "jobs ${TEAM_JOBS:-4}" \
  --no-patch-export --overwrite --include-all --packaging-dir packaging \
  --spec dali-ui-team-app.spec --binary-list dali-ui-team-app
