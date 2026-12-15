#!/bin/bash
set -eu
# Always use this build's startup logic, even for a cached 0.1/0.2 root.
python3 -c 'import json,pathlib; print("static char ande_session[] = "+json.dumps(pathlib.Path("session").read_text())+";")' >session.h
ndk=${ANDROID_NDK_HOME:-../android-ndk-r27c}
bt=${BUILD_TOOLS:-../android-15}
jar=${ANDROID_JAR:-../android-35/android.jar}
export ANDROID_NDK_HOME="$ndk"
bash keys.sh aarch64 ../../aarch64 "${ALPINE_ROOT:-root}"
python3 pack_v5.py
python3 pack_modes.py
bash ../../native/build.sh aarch64 ../../aarch64 "${ALPINE_ROOT:-root}"
python3 pack_full.py aarch64
python3 pack_repo.py aarch64
bash java.sh ../../deps "$jar" "$bt"
glue=$ndk/sources/android/native_app_glue
"$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang" -Wall -O2 -fPIC -shared -I"$glue" ande.c pixels.S "$glue/android_native_app_glue.c" -landroid -llog -lz -Wl,-z,max-page-size=16384 -o lib/arm64-v8a/libande.so
"$bt/aapt" package -f --no-crunch -S res -M AndroidManifest.xml -I "$jar" -F raw.apk
zip -0q raw.apk assets/desktop.gz assets/x11.gz assets/keys.gz assets/repo.gz assets/fix.gz assets/modes.gz assets/upstream.gz classes.dex classes2.dex
zip -q raw.apk lib/arm64-v8a/libande.so
"$bt/zipalign" -f 4 raw.apk aligned.apk
rm -f raw.apk
if [ ! -f debug.p12 ];then keytool -genkeypair -alias ande -keystore debug.p12 -storepass android -keypass android -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=ANDE Local Test";fi
"$bt/apksigner" sign --ks debug.p12 --ks-pass pass:android --out ../ANDE-0.6.9-arm64.apk aligned.apk
"$bt/apksigner" verify --verbose ../ANDE-0.6.9-arm64.apk
