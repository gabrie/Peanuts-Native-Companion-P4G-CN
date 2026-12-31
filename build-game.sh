#!/bin/bash
export PATH=/opt/bananative-env/bin:/opt/dotnet:/opt/peanuts-work/android-sdk/platform-tools:$PATH
export ANDROID_HOME=/opt/peanuts-work/android-sdk ANDROID_SDK_ROOT=/opt/peanuts-work/android-sdk
export JAVA_HOME=/usr/lib/jvm/java-21-openjdk-amd64
export PEANUTS_PYTHON=/opt/bananative-env/bin/python
cd /opt/peanuts-work/peanuts-duo-fullscreen
D="/home/gabrie/Downloads/P4G"
scripts/peanuts-build.sh "$D/Persona 4 Golden [010062B01525C000][v0].nsp" "$D/[UPD][v1.0.2]Persona 4 Golden [010062B01525C800][131072].nsz" --nup /opt/peanuts-work/p4g-src/game/ --update 131072
echo BUILD_EXIT=$?
