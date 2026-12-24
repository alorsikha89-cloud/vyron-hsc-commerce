#!/usr/bin/env bash
set -euo pipefail

ROOT="/home/antigravity/vyron"
AND="$ROOT/android"
BUILD="$AND/build"
DIST="$ROOT/dist"
SDK="/opt/android-sdk"
BT="$SDK/build-tools/35.0.0"
PLATFORM="$SDK/platforms/android-35/android.jar"

rm -rf "$BUILD"
mkdir -p "$BUILD/gen" "$BUILD/obj" "$BUILD/dex" "$BUILD/compiled" "$DIST"

echo "[1/6] Compiling resources with aapt2..."
"$BT/aapt2" compile --dir "$AND/res" -o "$BUILD/compiled/"

echo "[2/6] Linking resources & assets..."
"$BT/aapt2" link \
  -I "$PLATFORM" \
  --manifest "$AND/AndroidManifest.xml" \
  --java "$BUILD/gen" \
  -A "$AND/assets" \
  -o "$BUILD/unsigned.apk" \
  "$BUILD"/compiled/*.flat

echo "[3/6] Compiling Java sources (release 8)..."
javac --release 8 -encoding UTF-8 -classpath "$PLATFORM" \
  -d "$BUILD/obj" \
  "$BUILD/gen/com/vyron/study/R.java" \
  "$AND/src/com/vyron/study/MainActivity.java" \
  "$AND/src/com/vyron/study/VyronAlarmReceiver.java" \
  "$AND/src/com/vyron/study/VyronBootReceiver.java"

echo "[4/6] Converting bytecode to DEX with d8..."
"$BT/d8" --lib "$PLATFORM" --min-api 24 --output "$BUILD/dex" \
  "$BUILD"/obj/com/vyron/study/*.class

echo "[5/6] Packaging classes.dex & zipaligning..."
python3 - <<PY
import zipfile
with zipfile.ZipFile("$BUILD/unsigned.apk", "a", compression=zipfile.ZIP_DEFLATED) as zf:
    zf.write("$BUILD/dex/classes.dex", "classes.dex")
PY
"$BT/zipalign" -f -p 4 "$BUILD/unsigned.apk" "$BUILD/aligned.apk"

KEYSTORE="$BUILD/vyron-release.jks"
if [ ! -f "$KEYSTORE" ]; then
  keytool -genkeypair -v -keystore "$KEYSTORE" \
    -alias vyronkey -keyalg RSA -keysize 2048 -validity 10000 \
    -storepass vyron2026 -keypass vyron2026 \
    -dname "CN=Vyron, OU=Study, O=Vyron, L=Dhaka, S=Dhaka, C=BD" >/dev/null 2>&1
fi

echo "[6/6] Signing APK (v1 + v2 + v3) & verifying..."
OUT_APK="$DIST/Vyron-v1.1.apk"
"$BT/apksigner" sign \
  --ks "$KEYSTORE" \
  --ks-key-alias vyronkey \
  --ks-pass pass:vyron2026 \
  --key-pass pass:vyron2026 \
  --v1-signing-enabled true \
  --v2-signing-enabled true \
  --v3-signing-enabled true \
  --out "$OUT_APK" \
  "$BUILD/aligned.apk"

"$BT/apksigner" verify --verbose "$OUT_APK"
"$BT/aapt2" dump badging "$OUT_APK" | head -n 15
ls -lh "$OUT_APK"
sha256sum "$OUT_APK"
