# Windows installer builder invoked by the 'msi' cmake target (Windows only).
#
# Required -D arguments: APP_EXE, VERSION, REPO_DIR, OUT_DIR, WINDEPLOYQT, PLUGIN_DIR,
#                        VC_REDIST_DIR   folder with the Visual C++ runtime DLLs (msvcp140.dll, ...)
# Optional -D arguments: BUILD_TYPE      rejected if Debug
#                        WIX_DIR         folder with candle.exe, light.exe and heat.exe (WiX 3.14);
#                                        if empty, WiX is downloaded into ${OUT_DIR}/wix
#
# Assembles ${OUT_DIR}/msi from the executable, Qt, the Visual C++ runtime and the plugins, then writes
# ${OUT_DIR}/DataTransformPro-<version>-windows-x64.msi and its checksum in <installer>.sha256.

foreach(var APP_EXE VERSION REPO_DIR OUT_DIR WINDEPLOYQT PLUGIN_DIR VC_REDIST_DIR)
    if("${${var}}" STREQUAL "")
        message(FATAL_ERROR "MakeMsi.cmake: -D${var}=... is required")
    endif()
endforeach()
if(BUILD_TYPE STREQUAL "Debug" OR BUILD_TYPE STREQUAL "")
    message(FATAL_ERROR "MakeMsi.cmake: configure with -DCMAKE_BUILD_TYPE=Release (the debug runtime cannot be distributed)")
endif()

set(STAGE "${OUT_DIR}/msi")
set(APP "${STAGE}/app")
set(MSI "${OUT_DIR}/DataTransformPro-${VERSION}-windows-x64.msi")

file(REMOVE_RECURSE "${STAGE}")
file(MAKE_DIRECTORY "${APP}/plugins")

# PluginLibrary looks in <exe dir>/plugins. A release Qt refuses debug plugins, and those need DLLs that
# are not in the installer.
file(GLOB PLUGINS "${PLUGIN_DIR}/*.dll")
if(NOT PLUGINS)
    message(FATAL_ERROR "MakeMsi.cmake: no plugin DLLs in ${PLUGIN_DIR} - set -DDTP_PLUGIN_DIR=<folder>")
endif()
foreach(plugin IN LISTS PLUGINS)
    file(STRINGS "${plugin}" debug_qt REGEX "Qt6Cored\\.dll" LIMIT_COUNT 1)
    if(debug_qt)
        message(FATAL_ERROR "MakeMsi.cmake: ${plugin} is a debug build. Build the plugins with "
                            "'build_plugins.bat Release' in the plugin repository, then configure with "
                            "-DDTP_PLUGIN_DIR=<plugin repository>/pluginLibrary")
    endif()
    file(COPY "${plugin}" DESTINATION "${APP}/plugins")
endforeach()

# Only the Qt plugins the app uses, as in MakeDmg.cmake: platforms and styles. Add image formats here if
# the app starts to use something other than PNG.
message(STATUS "Bundling Qt")
file(COPY "${APP_EXE}" DESTINATION "${APP}")
file(GLOB STAGED_PLUGINS "${APP}/plugins/*.dll")
execute_process(COMMAND "${WINDEPLOYQT}" --release --verbose 1 --no-translations --no-compiler-runtime
                        --no-system-d3d-compiler --no-opengl-sw
                        --skip-plugin-types generic,iconengines,imageformats,networkinformation,tls
                        --dir "${APP}" "${APP}/DataTransformPro.exe" ${STAGED_PLUGINS}
                COMMAND_ERROR_IS_FATAL ANY)

# next to the executable, so that users do not have to install the Visual C++ runtime
file(GLOB VC_RUNTIME "${VC_REDIST_DIR}/msvcp140*.dll" "${VC_REDIST_DIR}/vcruntime140*.dll")
if(NOT VC_RUNTIME)
    message(FATAL_ERROR "MakeMsi.cmake: no Visual C++ runtime in ${VC_REDIST_DIR} - set -DDTP_VC_REDIST_DIR=<folder>")
endif()
file(COPY ${VC_RUNTIME} "${REPO_DIR}/LICENSE" "${REPO_DIR}/COPYING" "${REPO_DIR}/library_license" DESTINATION "${APP}")

# makes the app write its logs to the user's folder, see logDirectory() in src/io/Directory.cpp
file(WRITE "${APP}/installed.marker" "This file tells DataTransformPro that it was installed. Do not delete it.\n")

# DataTransformPro.wxs lists the executable itself, for the shortcut; heat lists all other files
file(RENAME "${APP}/DataTransformPro.exe" "${STAGE}/DataTransformPro.exe")

# the installer shows the license as RTF
file(READ "${REPO_DIR}/LICENSE" license)
string(REGEX REPLACE "([\\\\{}])" "\\\\\\1" license "${license}")
string(REPLACE "\n" "\\line\n" license "${license}")
file(WRITE "${STAGE}/license.rtf" "{\\rtf1\\ansi\\deff0{\\fonttbl{\\f0\\fmodern Consolas;}}\\f0\\fs14\n${license}}\n")

if(NOT WIX_DIR)
    set(WIX_DIR "${OUT_DIR}/wix")
    if(NOT EXISTS "${WIX_DIR}/candle.exe")
        message(STATUS "Downloading WiX 3.14.1 to ${WIX_DIR}")
        file(DOWNLOAD https://github.com/wixtoolset/wix3/releases/download/wix3141rtm/wix314-binaries.zip "${OUT_DIR}/wix314.zip"
             EXPECTED_HASH SHA256=6ac824e1642d6f7277d0ed7ea09411a508f6116ba6fae0aa5f2c7daa2ff43d31)
        file(ARCHIVE_EXTRACT INPUT "${OUT_DIR}/wix314.zip" DESTINATION "${WIX_DIR}")
    endif()
endif()

message(STATUS "Writing ${MSI}")
execute_process(COMMAND "${WIX_DIR}/heat.exe" dir "${APP}" -nologo -cg AppFiles -dr INSTALLDIR -var var.AppDir
                        -srd -sreg -scom -ag -out "${STAGE}/AppFiles.wxs"
                COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${WIX_DIR}/candle.exe" -nologo -arch x64 -dVersion=${VERSION} "-dRepoDir=${REPO_DIR}"
                        "-dAppDir=${APP}" "-dAppExe=${STAGE}/DataTransformPro.exe" "-dLicenseRtf=${STAGE}/license.rtf"
                        -out "${STAGE}/" "${REPO_DIR}/cmake/DataTransformPro.wxs" "${STAGE}/AppFiles.wxs"
                COMMAND_ERROR_IS_FATAL ANY)
# ICE61 only warns that MajorUpgrade accepts the same version, which is intended
execute_process(COMMAND "${WIX_DIR}/light.exe" -nologo -ext WixUIExtension -cultures:en-us -sice:ICE61 -spdb
                        -out "${MSI}" "${STAGE}/DataTransformPro.wixobj" "${STAGE}/AppFiles.wixobj"
                COMMAND_ERROR_IS_FATAL ANY)

# same format as sha256sum
file(SHA256 "${MSI}" checksum)
get_filename_component(msi_name "${MSI}" NAME)
file(WRITE "${MSI}.sha256" "${checksum}  ${msi_name}\n")

message(STATUS "Created ${MSI}")
