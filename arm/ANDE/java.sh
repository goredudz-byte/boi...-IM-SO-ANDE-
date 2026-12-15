#!/bin/bash
set -eu
deps=$1
jar=$2
bt=$3
mkdir -p bytecode
java -jar "$deps/ecj.jar" -1.8 -proc:none -bootclasspath "$jar:$bt/core-lambda-stubs.jar" -classpath "$deps/api.jar:$deps/aidl.jar:$deps/shared.jar:$deps/provider.jar" -d bytecode AndeApp.java DisplayService.java HybridCursor.java TapSeries.java
"$bt/d8" --lib "$jar" --min-api 26 --output . bytecode/org/ande/desktop/*.class "$deps"/{api,aidl,provider,shared}.jar
unzip -p "${ALPINE_ROOT:-root}/usr/share/scrcpy/scrcpy-server" classes.dex >classes2.dex
