#!/bin/bash
set -euo pipefail

if [[ $# -ne 3 ]]; then
  echo "Usage: $0 <Intel.app> <AppleSilicon.app> <output.app>" >&2
  exit 2
fi

INTEL_APP="$1"
ARM_APP="$2"
OUT_APP="$3"

[[ -d "$INTEL_APP" && -d "$ARM_APP" ]] || {
  echo "Both input .app bundles must exist." >&2
  exit 1
}

rm -rf "$OUT_APP"
mkdir -p "$(dirname "$OUT_APP")"
ditto "$ARM_APP" "$OUT_APP"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
merged=0

while IFS= read -r -d '' intel_file; do
  [[ "$(file -b "$intel_file")" == *"Mach-O"* ]] || continue

  rel="${intel_file#"$INTEL_APP"/}"
  arm_file="$ARM_APP/$rel"
  out_file="$OUT_APP/$rel"

  [[ -f "$arm_file" && "$(file -b "$arm_file")" == *"Mach-O"* ]] || {
    echo "Missing Apple Silicon Mach-O counterpart for $rel" >&2
    exit 1
  }

  # Thin each input first: Qt frameworks can themselves already be universal.
  lipo -thin x86_64 "$intel_file" -output "$tmp/intel-slice"
  lipo -thin arm64 "$arm_file" -output "$tmp/arm-slice"
  lipo -create "$tmp/intel-slice" "$tmp/arm-slice" -output "$out_file"
  lipo -verify_arch x86_64 arm64 "$out_file"
  merged=$((merged + 1))
done < <(find "$INTEL_APP/Contents" -type f -print0)

if [[ "$merged" -eq 0 ]]; then
  echo "No Mach-O binaries found in Intel application bundle." >&2
  exit 1
fi

# Fail if the output contains an architecture-only binary that was not merged.
while IFS= read -r -d '' binary; do
  [[ "$(file -b "$binary")" == *"Mach-O"* ]] || continue
  lipo -verify_arch x86_64 arm64 "$binary" >/dev/null || {
    echo "Output contains a non-universal binary: $binary" >&2
    exit 1
  }
done < <(find "$OUT_APP/Contents" -type f -print0)

# Ad-hoc signing is not Developer ID signing or Apple notarization.
codesign --force --deep --sign - "$OUT_APP"
echo "Merged and verified $merged universal Mach-O binaries in $OUT_APP"
