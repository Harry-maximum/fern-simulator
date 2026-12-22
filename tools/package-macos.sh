#!/bin/bash
# Build a local bundle. Keep the official editor bundle intact inside Resources.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${GODOT:?Set GODOT to the absolute path of Godot.app/Contents/MacOS/Godot}"
engine="$(cd "$(dirname "$GODOT")/../.." && pwd)"
test -x "$engine/Contents/MacOS/Godot"
make build/fern
bundle="build/澳银观察室.app"
res="$bundle/Contents/Resources"
mkdir -p "$res/client" "$res/build" "$bundle/Contents/MacOS"
ditto "$engine" "$res/Godot.app"
cp client/project.godot client/*.tscn client/*.gd client/*.gdshader "$res/client/"
cp build/fern "$res/build/"
cat >"$bundle/Contents/Info.plist" <<'END'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>FernStudy</string>
<key>CFBundleIdentifier</key><string>org.fernstudy.veitchii.desktop</string>
<key>CFBundleName</key><string>澳银观察室</string>
<key>CFBundleDisplayName</key><string>澳银观察室</string>
<key>CFBundleVersion</key><string>1</string>
<key>CFBundleShortVersionString</key><string>0.1</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
END
cat >"$bundle/Contents/MacOS/FernStudy" <<'END'
#!/bin/bash
set -e
cd "$(dirname "$0")/../Resources"
exec ./Godot.app/Contents/MacOS/Godot --path "$PWD/client" "$@"
END
chmod +x "$bundle/Contents/MacOS/FernStudy"
plutil -lint "$bundle/Contents/Info.plist"
"$bundle/Contents/MacOS/FernStudy" --headless -- --test
