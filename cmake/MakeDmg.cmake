# Disk image builder invoked by the 'dmg' cmake target (macOS only).
#
# Required -D arguments: APP_EXE, VERSION, ARCH, REPO_DIR, OUT_DIR, MACDEPLOYQT, QT_PLUGINS_DIR,
#                        IDENTITY ('-' = ad-hoc)
# Optional -D arguments: BUILD_TYPE      rejected if Debug (ASan)
#                        NOTARY_PROFILE  notarytool keychain profile; notarizes and staples the image
#
# Assembles ${OUT_DIR}/dmg/DataTransformPro.app from the executable and plugins/, bundles Qt with
# macdeployqt, signs everything, then writes ${OUT_DIR}/DataTransformPro-<version>-macos-<arch>.dmg
# and its checksum in <image>.sha256.

foreach(var APP_EXE VERSION ARCH REPO_DIR OUT_DIR MACDEPLOYQT QT_PLUGINS_DIR IDENTITY)
    if("${${var}}" STREQUAL "")
        message(FATAL_ERROR "MakeDmg.cmake: -D${var}=... is required")
    endif()
endforeach()
if(NOT EXISTS "${MACDEPLOYQT}")
    message(FATAL_ERROR "MakeDmg.cmake: macdeployqt not found - it is part of the Qt installation")
endif()
if(BUILD_TYPE STREQUAL "Debug" OR BUILD_TYPE STREQUAL "")
    message(FATAL_ERROR "MakeDmg.cmake: configure with -DCMAKE_BUILD_TYPE=Release (Debug builds use ASan)")
endif()
if(NOTARY_PROFILE AND IDENTITY STREQUAL "-")
    message(FATAL_ERROR "MakeDmg.cmake: notarization needs a Developer ID in DTP_CODESIGN_IDENTITY")
endif()

set(STAGE "${OUT_DIR}/dmg")
set(APP "${STAGE}/DataTransformPro.app")
set(CONTENTS "${APP}/Contents")
set(DMG "${OUT_DIR}/DataTransformPro-${VERSION}-macos-${ARCH}.dmg")

file(REMOVE_RECURSE "${STAGE}")
file(MAKE_DIRECTORY "${CONTENTS}/MacOS/plugins" "${CONTENTS}/Resources")
file(COPY "${APP_EXE}" DESTINATION "${CONTENTS}/MacOS")
file(COPY "${REPO_DIR}/LICENSE" "${REPO_DIR}/COPYING" "${REPO_DIR}/library_license" DESTINATION "${CONTENTS}/Resources")
file(COPY "${REPO_DIR}/image/DataTransformPro.icns" DESTINATION "${CONTENTS}/Resources")

# PluginLibrary looks in <exe dir>/plugins
file(GLOB PLUGINS "${REPO_DIR}/plugins/*.dylib")
if(NOT PLUGINS)
    message(WARNING "MakeDmg.cmake: no plugins in ${REPO_DIR}/plugins - the disk image will have no reports or density chart")
endif()
set(DEPLOY_ARGS)
foreach(plugin IN LISTS PLUGINS)
    file(COPY "${plugin}" DESTINATION "${CONTENTS}/MacOS/plugins")
    get_filename_component(name "${plugin}" NAME)
    list(APPEND DEPLOY_ARGS "-executable=${CONTENTS}/MacOS/plugins/${name}")
endforeach()

# Only the Qt plugins the app uses. macdeployqt's own choice is every installed plugin, which with
# Homebrew pulls in unrelated modules (QtPdf, QtQuick, QtVirtualKeyboard). Add image formats here if
# the app starts to use something other than PNG.
foreach(plugin IN ITEMS platforms/libqcocoa.dylib styles/libqmacstyle.dylib)
    get_filename_component(dir "${plugin}" DIRECTORY)
    file(COPY "${QT_PLUGINS_DIR}/${plugin}" DESTINATION "${CONTENTS}/PlugIns/${dir}" FOLLOW_SYMLINK_CHAIN)
    list(APPEND DEPLOY_ARGS "-executable=${CONTENTS}/PlugIns/${plugin}")
endforeach()
file(WRITE "${CONTENTS}/Resources/qt.conf" "[Paths]\nPlugins = PlugIns\n")

# macdeployqt needs an Info.plist to find the executable; the minimum macOS version is added below
set(PLIST "${CONTENTS}/Info.plist")
file(WRITE "${PLIST}" "<?xml version=\"1.0\" encoding=\"UTF-8\"?>
<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">
<plist version=\"1.0\">
<dict>
    <key>CFBundleExecutable</key><string>DataTransformPro</string>
    <key>CFBundleIconFile</key><string>DataTransformPro</string>
    <key>CFBundleIdentifier</key><string>com.epistatic.DataTransformPro</string>
    <key>CFBundleName</key><string>DataTransformPro</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleInfoDictionaryVersion</key><string>6.0</string>
    <key>CFBundleShortVersionString</key><string>${VERSION}</string>
    <key>CFBundleVersion</key><string>${VERSION}</string>
    <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
")

message(STATUS "Bundling Qt")
execute_process(COMMAND "${MACDEPLOYQT}" "${APP}" -no-plugins -no-codesign -verbose=1 ${DEPLOY_ARGS} COMMAND_ERROR_IS_FATAL ANY)

# every Mach-O file in the bundle: check that nothing still points at the build machine's
# libraries, and find the newest macOS version that any of them needs
file(GLOB_RECURSE CANDIDATES LIST_DIRECTORIES false "${CONTENTS}/MacOS/*" "${CONTENTS}/PlugIns/*.dylib" "${CONTENTS}/Frameworks/*")
set(BINARIES)
set(MIN_MACOS "11.0")
foreach(file IN LISTS CANDIDATES)
    if(IS_SYMLINK "${file}")
        continue()
    endif()
    execute_process(COMMAND otool -l "${file}" OUTPUT_VARIABLE load_commands ERROR_QUIET)
    if(NOT load_commands MATCHES "minos ([0-9.]+)")
        continue()
    endif()
    if(CMAKE_MATCH_1 VERSION_GREATER MIN_MACOS)
        set(MIN_MACOS "${CMAKE_MATCH_1}")
    endif()
    list(APPEND BINARIES "${file}")
    execute_process(COMMAND otool -L "${file}" OUTPUT_VARIABLE libs COMMAND_ERROR_IS_FATAL ANY)
    # a library also lists its own install name, which is not a dependency
    execute_process(COMMAND otool -D "${file}" OUTPUT_VARIABLE id COMMAND_ERROR_IS_FATAL ANY)
    if(id MATCHES "\n([^\n]+)")
        string(REPLACE "\t${CMAKE_MATCH_1} " "" libs "${libs}")
    endif()
    if(libs MATCHES "\n[ \t]+(/(opt|usr/local|Users)/[^ ]+)")
        message(FATAL_ERROR "MakeDmg.cmake: ${file} still needs ${CMAKE_MATCH_1}")
    endif()
endforeach()
execute_process(COMMAND plutil -insert LSMinimumSystemVersion -string "${MIN_MACOS}" "${PLIST}" COMMAND_ERROR_IS_FATAL ANY)

# sign from the inside out: libraries and plugins, then frameworks, then the app. A real identity
# also gets the hardened runtime and a timestamp, which notarization requires.
message(STATUS "Signing with identity '${IDENTITY}'")
set(SIGN codesign --force --sign "${IDENTITY}")
if(NOT IDENTITY STREQUAL "-")
    list(APPEND SIGN --options runtime --timestamp)
endif()
list(REMOVE_ITEM BINARIES "${CONTENTS}/MacOS/DataTransformPro")
list(FILTER BINARIES EXCLUDE REGEX "\\.framework/")
file(GLOB FRAMEWORKS "${CONTENTS}/Frameworks/*.framework")
execute_process(COMMAND ${SIGN} ${BINARIES} ${FRAMEWORKS} COMMAND_ERROR_IS_FATAL ANY)
# lets the hardened runtime load user plugins that another developer signed
execute_process(COMMAND ${SIGN} --entitlements "${REPO_DIR}/cmake/DataTransformPro.entitlements" "${APP}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND codesign --verify --deep --strict "${APP}" COMMAND_ERROR_IS_FATAL ANY)

message(STATUS "Writing ${DMG}")
file(CREATE_LINK /Applications "${STAGE}/Applications" SYMBOLIC)
execute_process(COMMAND hdiutil create -volname "DataTransformPro ${VERSION}" -srcfolder "${STAGE}"
                        -fs HFS+ -format UDZO -ov -quiet "${DMG}"
                COMMAND_ERROR_IS_FATAL ANY)

if(NOT IDENTITY STREQUAL "-")
    execute_process(COMMAND codesign --sign "${IDENTITY}" --timestamp "${DMG}" COMMAND_ERROR_IS_FATAL ANY)
endif()
if(NOTARY_PROFILE)
    message(STATUS "Notarizing (this waits for Apple)")
    execute_process(COMMAND xcrun notarytool submit "${DMG}" --keychain-profile "${NOTARY_PROFILE}" --wait
                    OUTPUT_VARIABLE notary_output ECHO_OUTPUT_VARIABLE COMMAND_ERROR_IS_FATAL ANY)
    if(NOT notary_output MATCHES "status: Accepted")
        message(FATAL_ERROR "MakeDmg.cmake: Apple did not accept the image. For the reasons, run: "
                            "xcrun notarytool log <id> --keychain-profile ${NOTARY_PROFILE}")
    endif()
    execute_process(COMMAND xcrun stapler staple "${DMG}" COMMAND_ERROR_IS_FATAL ANY)
    # the check that Gatekeeper does when a user opens the downloaded image
    execute_process(COMMAND spctl --assess --type open --context context:primary-signature --verbose "${DMG}" COMMAND_ERROR_IS_FATAL ANY)
endif()

# last, because signing and stapling change the image. Same format as shasum, for 'shasum -a 256 -c'
file(SHA256 "${DMG}" checksum)
get_filename_component(dmg_name "${DMG}" NAME)
file(WRITE "${DMG}.sha256" "${checksum}  ${dmg_name}\n")

message(STATUS "Created ${DMG} (${ARCH}, macOS ${MIN_MACOS} or later)")
