#!/bin/zsh
# Build into a fresh folder. Installation and Dock changes are separate.
set -euo pipefail
if (( $# != 1 )); then
    echo "Usage: $0 output-directory" >&2
    exit 2
fi
here=${0:A:h}
out=${1:A}
app="$out/Play Yonderwood.app"
mkdir -p "$out"
mkdir "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources" "$out/Play.iconset"
xcrun swift "$here/Icon.swift" "$out/Play.iconset"
iconutil -c icns "$out/Play.iconset" -o "$app/Contents/Resources/Play.icns"
xcrun swiftc -parse-as-library -O "$here/Play.swift" -o "$app/Contents/MacOS/Play"
python3 - "$app/Contents/Info.plist" <<'PY'
import plistlib
import sys

with open(sys.argv[1], 'wb') as stream:
    plistlib.dump({
        'CFBundleExecutable': 'Play',
        'CFBundleName': 'Play Yonderwood',
        'CFBundleDisplayName': 'Play Yonderwood',
        'CFBundleIdentifier': 'local.yonderwood.play',
        'CFBundlePackageType': 'APPL',
        'CFBundleIconFile': 'Play.icns',
        'CFBundleShortVersionString': '1.0',
        'CFBundleVersion': '1',
        'LSUIElement': True,
        'NSHighResolutionCapable': True,
    }, stream)
PY
plutil -lint "$app/Contents/Info.plist"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"
