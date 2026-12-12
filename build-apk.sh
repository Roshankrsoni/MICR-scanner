#!/usr/bin/env bash
set -eu
SDK=${ANDROID_HOME:-$HOME/Library/Android/sdk}
BT=$SDK/build-tools/36.0.0
JAR=$SDK/platforms/android-36/android.jar
NDK=$SDK/ndk/27.1.12297006/toolchains/llvm/prebuilt
mkdir -p build/{classes,dex}
for abi in arm64-v8a armeabi-v7a x86_64; do
 target=$abi
 case $abi in arm64-v8a) target=aarch64;; armeabi-v7a) target=armv7a;; esac
 mkdir -p build/lib/$abi
 "$NDK"/*/bin/${target}-linux-android$([ "$target" = armv7a ] && echo eabi || true)28-clang++ -std=c++17 -O3 -shared -fPIC -static-libstdc++ -Wl,-z,max-page-size=16384 -s cpp/android.cpp -o build/lib/$abi/libopenmicr.so
done
javac --release 11 -classpath "$JAR" -d build/classes demo/*.java android/src/main/java/org/openmicr/Engine.java
"$BT/d8" --min-api 28 --lib "$JAR" --output build/dex build/classes/org/openmicr/*.class
"$BT/aapt2" link -A demo/assets --manifest demo/AndroidManifest.xml -I "$JAR" -o build/base.apk
(cd build && zip -q -0 base.apk lib/*/*.so && zip -q -j base.apk dex/classes.dex)
"$BT/zipalign" -f -P 16 4 build/base.apk build/aligned.apk
if [ ! -f build/debug.keystore ];then
 keytool -genkeypair -keystore build/debug.keystore -alias androiddebugkey -storepass android -keypass android -keyalg RSA -validity 3650 -dname "CN=OpenMICR Test"
fi
"$BT/apksigner" sign --ks build/debug.keystore --ks-pass pass:android --out OpenMICR.apk build/aligned.apk
"$BT/apksigner" verify --verbose OpenMICR.apk
"$BT/aapt" dump badging OpenMICR.apk | grep -E 'package:|sdkVersion|native-code|launchable-activity|permission'
