# 构建说明（完整源码）

本仓库 `source/` 是完整可编译源码（上游 igawa6/eden-duo-companions 官方 Persona 4 Golden 1.0.0 基础加 1.0.9 简体汉化/适配改动，2026-12-31）。
只收源码，不收编译过程文件、游戏包和日志（`.gitignore` 挡构建产物）。
`source/packages/` 下附带包是 CMake 配置时要读的，附带收录。

## 构建模块（仓库根目录执行）

环境：Android NDK 28.2.13676358、CMake + Ninja、C++20；
`EDEN_SOURCE_ROOT` 指向 Eden Duo 检出（Ubuntu 上为 `/opt/peanuts-work/eden-sdk`）。

```bash
export PATH=/opt/bananative-env/bin:$PATH
cmake -S source/native/modules -B build-native-android -G Ninja \
  -DEDEN_SOURCE_ROOT=/opt/peanuts-work/eden-sdk \
  -DCMAKE_TOOLCHAIN_FILE=/opt/peanuts-work/android-sdk/ndk/28.2.13676358/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 -DANDROID_STL=c++_static \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DEDEN_ACNH_BUILD_DIAGNOSTICS=OFF
cmake --build build-native-android --parallel 4 --target dsmod-p4g
# 产物 build-native-android/010062B01525C000.so
```

打包时 manifest.json 与 package.json 两处模块 sha256 必须同步更新，否则安装报 damaged（见 README 1.0.4）。
默认 canvas 1280x960（4:3），canvas_alt 1240x1080 when:narrow（Thor 8:7 自动）。
