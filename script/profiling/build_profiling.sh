#!/bin/sh

# configures the build-profile/ directory (only needed once, or again if CMakeLists.txt changes).
cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo -B build-profile

# builds the app binary (build-profile/DataTransformPro); rerun this alone after future code changes.
cmake --build build-profile --target DataTransformPro -- -j4