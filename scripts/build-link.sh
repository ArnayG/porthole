#!/bin/bash
# Build an Apple Silicon or Intel Mac app locally for this Mac. No Team required.
set -eu
cd "$(dirname "$0")/.."
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
mkdir -p .build
target="Porthole Link.app"
# Stage outside cloud-synced Desktop folders. Finder tags there can
# interfere with codesign while the bundle is being assembled.
work="$(mktemp -d /private/tmp/PortholeLink.XXXXXX)"
out="$work/$target"
mkdir -p "$out/Contents/MacOS" "$out/Contents/Resources"
cp -X link/Mac-Info.plist "$out/Contents/Info.plist"
cp -X link/Porthole.icns "$out/Contents/Resources/"
xcrun swiftc -parse-as-library -target "$(uname -m)-apple-macosx13.0" \
    -module-cache-path "$PWD/.build/module-cache" -swift-version 5 -O \
    -module-name PortholeLink link/Sources/*.swift -o "$out/Contents/MacOS/PortholeLink"
codesign --force --sign - "$out"
codesign --verify --strict "$out"
if [[ -e "$target" ]]; then
    test "$(plutil -extract CFBundleIdentifier raw "$target/Contents/Info.plist")" = dev.arnay.portholelink
    mv "$target" "$(mktemp -d "$PWD/.build/previous.XXXXXX")/$target"
fi
mv "$out" "$target"
rmdir "$work"
printf 'Ready in %s/%s\n' "$PWD" "$target"
