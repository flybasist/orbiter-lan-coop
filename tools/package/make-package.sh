#!/bin/bash
# Builds the plugin archive of the test package (docs/PACKAGE.md). Works on macOS, Linux and in Git Bash.
#
# Usage: tools/package/make-package.sh <OrbiterLanCoop.dll> <output folder>
#
# Result: <output folder>/olc-plugin-<version>.zip - the plugin, its settings template, the test
# scenarios, the licenses and a starting Orbiter.cfg. It is unpacked over the official Orbiter 2026
# (Orbiter-2026-x64.zip), which is not repacked: testers download it themselves or get the original file.
set -euo pipefail

if [ $# -ne 2 ]; then
    echo "Usage: $0 <OrbiterLanCoop.dll> <output folder>" >&2
    exit 1
fi
plugin_dll=$1
out_dir=$2
repo=$(cd "$(dirname "$0")/../.." && pwd)

# The version has one source: kPluginVersion in plugin/config.h.
version=$(sed -n 's/.*kPluginVersion\[\] = "\(.*\)".*/\1/p' "$repo/plugin/config.h")
if ! grep -q "OrbiterLanCoop" "$plugin_dll"; then
    echo "Not the OLC plugin: $plugin_dll" >&2
    exit 1
fi

mkdir -p "$out_dir"
out_dir=$(cd "$out_dir" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

mkdir -p "$work/Modules/Plugin" "$work/Config" "$work/Scenarios/OLC-test"
cp "$plugin_dll" "$work/Modules/Plugin/OrbiterLanCoop.dll"
cp "$repo/plugin/OrbiterLanCoop.cfg" "$work/Config/"
cp "$repo"/tools/scenarios/*.scn "$work/Scenarios/OLC-test/"
cp "$repo/LICENSE" "$work/OLC-LICENSE.txt"
# The plugin links Orbitersdk.lib, which contains Orbiter, Dear ImGui and ImPlot code (MIT): their
# notices must go with the DLL (docs/CREDITS.md).
cp "$repo/tools/package/THIRD-PARTY-NOTICES.txt" "$work/OLC-THIRD-PARTY-NOTICES.txt"

# A starting Orbiter.cfg. Without it the official Orbiter starts with no graphics ("Console mode").
# Vessel collisions are off: on a client they would argue with the host's states, and near vessels the
# core drops time acceleration to x1 (docs/QUICKSTART.md, section 6; docs/ORBITER-INTERNALS.md,
# section 22). Orbiter adds the rest of its settings on exit.
printf '%s\r\n' \
    '; Starting settings of the OLC test package (tools/package/make-package.sh).' \
    'VesselCollision = FALSE' \
    'ACTIVE_MODULES' \
    '  D3D9Client' \
    '  OrbiterLanCoop' \
    'END_MODULES' > "$work/Orbiter.cfg"

archive="$out_dir/olc-plugin-$version.zip"
rm -f "$archive"
(cd "$work" && zip -qrX "$archive" .)
echo "Created $archive"
