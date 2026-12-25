cmake_minimum_required(VERSION 4.2)

# MSVC headers and libraries for builds outside a vcvars environment (e.g. Git Bash);
# skipped when vcvars has already set INCLUDE/LIB. Must come before project() so
# the compiler checks see them
if(CMAKE_HOST_WIN32 AND NOT DEFINED ENV{VCToolsInstallDir})
    set(MSVC_TOOLS_DIR "C:/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/VC/Tools/MSVC/14.51.36231")
    set(WINSDK_DIR "C:/Program Files (x86)/Windows Kits/10")
    set(WINSDK_VERSION "10.0.26100.0")

    # pin MSVC so IDEs (e.g. CLion) do not pick their bundled MinGW, which cannot link
    # against the msvc2022_64 Qt kit
    set(CMAKE_C_COMPILER "${MSVC_TOOLS_DIR}/bin/Hostx64/x64/cl.exe" CACHE FILEPATH "")
    set(CMAKE_CXX_COMPILER "${MSVC_TOOLS_DIR}/bin/Hostx64/x64/cl.exe" CACHE FILEPATH "")

    set(CMAKE_RC_COMPILER "${WINSDK_DIR}/bin/${WINSDK_VERSION}/x64/rc.exe" CACHE FILEPATH "")
    set(CMAKE_MT "${WINSDK_DIR}/bin/${WINSDK_VERSION}/x64/mt.exe" CACHE FILEPATH "")

    set(MSVC_INCLUDE_DIRS
            "${MSVC_TOOLS_DIR}/include"
            "${WINSDK_DIR}/Include/${WINSDK_VERSION}/ucrt"
            "${WINSDK_DIR}/Include/${WINSDK_VERSION}/um"
            "${WINSDK_DIR}/Include/${WINSDK_VERSION}/shared"
            "${WINSDK_DIR}/Include/${WINSDK_VERSION}/winrt"
            "${WINSDK_DIR}/Include/${WINSDK_VERSION}/cppwinrt")
    set(MSVC_LIB_DIRS
            "${MSVC_TOOLS_DIR}/lib/x64"
            "${WINSDK_DIR}/Lib/${WINSDK_VERSION}/ucrt/x64"
            "${WINSDK_DIR}/Lib/${WINSDK_VERSION}/um/x64")

    foreach(lang C CXX RC)
        set(CMAKE_${lang}_STANDARD_INCLUDE_DIRECTORIES ${MSVC_INCLUDE_DIRS})
        set(CMAKE_${lang}_STANDARD_LINK_DIRECTORIES ${MSVC_LIB_DIRS})
        list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES
                CMAKE_${lang}_STANDARD_INCLUDE_DIRECTORIES
                CMAKE_${lang}_STANDARD_LINK_DIRECTORIES)
    endforeach()
endif()

project(DataTransformPro VERSION 0.5.0)

if(APPLE)
    add_definitions(-DDTP_OSX=true)
elseif(WIN32)
    # NOMINMAX: <windows.h> (main.cpp, CrashReporter.cpp, perf) otherwise defines min/max
    # macros that break std::min/std::max and std::numeric_limits<T>::max()
    add_definitions(-DDTP_WINDOWS=true -DNOMINMAX)
elseif(UNIX)
    add_definitions(-DDTP_LINUX=true)
endif()

# Repo root, for tests to locate fixture files (e.g. data/) independent of the
# directory the test binary happens to be launched from.
add_definitions(-DREPO_DIR="${CMAKE_SOURCE_DIR}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)   # fail at configure time if not C++20
set(CMAKE_CXX_EXTENSIONS OFF)         # plain /std:c++20, not compiler-specific extensions

# sets for some optimization but keeps debugging info with -g
#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -O2")

if(MSVC)
    # /utf-8: fmt (bundled with spdlog) static_asserts on it under MSVC.
    # /bigobj: Catch2 test TUs and nlohmann_json exceed the default COFF section limit.
    # /Zc:__cplusplus and /permissive- come from the Qt6 targets.
    add_compile_options(/utf-8 /bigobj)
    SET(CMAKE_CXX_FLAGS_RELEASE "/O2 /DNDEBUG" CACHE STRING "C++ compiler flags for Release build" FORCE)

    # off by default on MSVC: the instrumented exe needs clang_rt.asan_dynamic-x86_64.dll
    # (MSVC bin dir) on PATH to start
    option(ENABLE_ASAN "Instrument Debug builds with AddressSanitizer" OFF)
    if(ENABLE_ASAN)
        # /fsanitize=address is incompatible with the default /RTC1 runtime checks
        string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
        set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /fsanitize=address")
    endif()
else()
    #sets flags for high optimization (-O3) and defines NDEBUG (which often disables asserts and debug-specific code).
    SET(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG" CACHE STRING "C++ compiler flags for Release build" FORCE)

    # -fsanitize=thread for threading, but mutually exclusive with address
    # ASan is also incompatible with valgrind (the ASan runtime must load first; valgrind's
    # own instrumentation changes library load order, so the process aborts before main()).
    # Configure with -DENABLE_ASAN=OFF for a plain debug build to run under valgrind, e.g.:
    #   cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=OFF -B build-debug-noasan
    option(ENABLE_ASAN "Instrument Debug builds with AddressSanitizer" ON)
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -fno-omit-frame-pointer -g -O0")
    if(ENABLE_ASAN)
        set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -fsanitize=address")
    endif()
endif()
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Set the UI search path for both targets - DataTransformPro and Regression
set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR}/src/qt ${CMAKE_CURRENT_SOURCE_DIR}/src/app)

include(FetchContent)

# Windows 11 (reports as 10.0, build >= 22000): Qt isn't on a system prefix, so point CMake
# at the installer's location (the msvc2022_64 kit, matching the pinned MSVC compiler above).
# Override with -DDTP_QT_PREFIX=... (or set CMAKE_PREFIX_PATH / Qt6_DIR directly).
if(WIN32 AND CMAKE_HOST_SYSTEM_VERSION VERSION_GREATER_EQUAL "10.0.22000")
    set(DTP_QT_PREFIX "C:/Qt612b/6.12.0/msvc2022_64" CACHE PATH "Qt6 install prefix on Windows")
    list(APPEND CMAKE_PREFIX_PATH "${DTP_QT_PREFIX}")
elseif(CMAKE_HOST_LINUX)
    # Qt Online Installer kit in the home folder; the distro's Qt is older than 6.11
    set(DTP_QT_PREFIX "$ENV{HOME}/Qt/6.12.0/gcc_64" CACHE PATH "Qt6 install prefix on Linux")
    list(APPEND CMAKE_PREFIX_PATH "${DTP_QT_PREFIX}")
endif()

find_package(Qt6 6.11...<6.13 COMPONENTS
        Core
        Gui
        Widgets
        Test
        REQUIRED)

# Windows has no system nlohmann_json, so fetch it; the release tarball avoids cloning the full repo.
if(WIN32)
    FetchContent_Declare(
            nlohmann_json
            URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    )
    FetchContent_MakeAvailable(nlohmann_json)
else()
    find_package(nlohmann_json 3.11.3 REQUIRED)
endif()

# spdlog is used header-only from the system include path (Homebrew on macOS). Windows has no
# such path, so fetch it and expose its headers the same way; EXCLUDE_FROM_ALL skips building
# the compiled library target.
if(WIN32)
    FetchContent_Declare(
            spdlog
            URL https://github.com/gabime/spdlog/archive/refs/tags/v1.15.3.tar.gz
            EXCLUDE_FROM_ALL
    )
    FetchContent_MakeAvailable(spdlog)
    include_directories(${spdlog_SOURCE_DIR}/include)
endif()

# Boost.CRC (math/Hash.cpp) is used header-only from the system include path (Homebrew on
# macOS). On Windows it comes from vcpkg (vcpkg install boost-crc:x64-windows); link_libraries
# adds its include dir to every target defined below.
if(WIN32)
    set(DTP_VCPKG_PREFIX "C:/Users/smerz/tool/vcpkg/installed/x64-windows" CACHE PATH "vcpkg installed tree on Windows")
    list(APPEND CMAKE_PREFIX_PATH "${DTP_VCPKG_PREFIX}")
    find_package(boost_crc REQUIRED CONFIG)
    link_libraries(Boost::crc)
endif()

FetchContent_Declare(
        cpptrace
        GIT_REPOSITORY https://github.com/jeremy-rifkin/cpptrace.git
        GIT_TAG v1.0.4 # <HASH or TAG>
)
FetchContent_MakeAvailable(cpptrace)

FetchContent_Declare(
        plugin_api
        GIT_REPOSITORY git@github.com:DataTransformPro/plugin-api.git
        GIT_TAG 0.31
)
FetchContent_MakeAvailable(plugin_api)

message(STATUS "Using Qt version: ${Qt6_VERSION_MAJOR}.${Qt6_VERSION_MINOR}.${Qt6_VERSION_PATCH}")

# Define Qt resource file
set(IMAGE_QRC "${CMAKE_CURRENT_SOURCE_DIR}/image/image.qrc")

# Add your Qt resource to the build
qt6_add_resources(IMAGE_QRC_SRCS ${IMAGE_QRC})  # Use qt6_add_resources if using Qt6

# this is necessary
include_directories(${CMAKE_SOURCE_DIR}/src
        "include")

set(PROJECT_SOURCES
        # externals
        src/ext/kdepp/kde.h
        # my code
        src/app/DataTransformPro.ui
        src/app/DataTransformPro.h
        src/app/DataTransformPro.cpp
        src/system/CrashHelper.cpp
        src/system/CrashHelper.h
        src/system/CrashReporter.cpp
        src/system/CrashReporter.h
        src/core/Global.h
        src/core/Id.h
        src/core/Id.cpp
        src/core/PubSub.cpp
        src/core/PubSub.h
        src/core/Message.cpp
        src/core/Message.h
        src/model/Theme.h
        src/model/Theme.cpp
        src/core/ISubscriber.h
        src/core/CellPosition.h
        src/core/CellPosition.cpp
        src/core/ContainerHelper.h
        src/io/Directory.h
        src/math/Math.h
        src/math/Color.h
        src/math/Math.cpp
        src/math/VectorAlgorithm.h
        src/math/MeanAlgorithm.h
        src/math/MeanAlgorithm.cpp
        src/math/DateAlgorithm.h
        src/math/DateAlgorithm.cpp
        src/math/KernelDensityAlgorithm.cpp
        src/math/KernelDensityAlgorithm.h
        src/model/dataframe/ColumnStatistics.h
        src/model/dataframe/ColumnStatistics.cpp
        src/model/dataframe/DataFrame.h
        src/model/dataframe/DataFrame.cpp
        src/model/dataframe/Row.cpp
        src/model/dataframe/Row.h
        src/model/dataframe/Conversion.h
        src/model/dataframe/Conversion.cpp
        src/model/dataframe/Tokenizer.cpp
        src/model/dataframe/Tokenizer.h
        src/controller/FileController.cpp
        src/controller/FileController.h
        src/controller/GroupController.cpp
        src/controller/GroupController.h
        src/controller/ReportController.cpp
        src/controller/ReportController.h
        src/controller/DelimiterAnalyzer.cpp
        src/controller/DelimiterAnalyzer.h
        src/model/Workspace.cpp
        src/model/Workspace.h
        src/model/dataframe/DataFrameMessage.cpp
        src/model/dataframe/DataFrameMessage.h
        src/qt/FilterTable.cpp
        src/qt/FilterTable.h
        src/qt/DataFrameTab.cpp
        src/qt/DataFrameTab.h
        src/qt/DataFrameTab.ui
        src/qt/model/DataFrameQtModel.cpp
        src/qt/model/DataFrameQtModel.h
        src/model/LoadException.h
        src/model/ApplicationConfiguration.cpp
        src/model/ApplicationConfiguration.h
        src/qt/tree/WorkspaceNode.h
        src/qt/tree/WorkspaceTreeItem.cpp
        src/qt/tree/WorkspaceTreeItem.h
        src/qt/tab/TabUtil.h
        src/qt/tab/TabUtil.cpp
        src/model/WorkspaceMessage.cpp
        src/model/WorkspaceMessage.h
        src/qt/model/DataFrameQtSortModel.cpp
        src/qt/model/DataFrameQtSortModel.h
        src/worker/DataFrameDataThread.cpp
        src/worker/DataFrameDataThread.h
        src/model/dataframe/DataFrameLoader.cpp
        src/model/dataframe/DataFrameLoader.h
        src/qt/model/QtLoadException.cpp
        src/qt/model/QtLoadException.h
        src/qt/stats/Summary.cpp
        src/qt/stats/PropertyTable.cpp
        src/qt/stats/PropertyTable.h
        src/math/Rand.h
        src/math/Rand.cpp
        src/math/MinAlgorithm.cpp
        src/math/MinAlgorithm.h
        src/math/MaxAlgorithm.cpp
        src/math/MaxAlgorithm.h
        src/math/MedianAlgorithm.cpp
        src/math/MedianAlgorithm.h
        src/qt/QtUtil.h
        src/qt/QtUtil.cpp
        src/math/CountedItem.h
        src/math/SumAlgorithm.cpp
        src/math/SumAlgorithm.h
        src/math/MathException.h
        src/math/KdePoint.h
        src/worker/StatisticsThread.cpp
        src/worker/StatisticsThread.h
        src/worker/ReportGenerator.cpp
        src/worker/ReportGenerator.h
        src/worker/ColumnStatisticsCalculator.cpp
        src/worker/ColumnStatisticsCalculator.h
        src/qt/DataframeStatsCache.cpp
        src/qt/DataframeStatsCache.h
        src/qt/model/TableUI.cpp
        src/qt/model/TableUI.h
        src/math/Hash.h
        src/math/Hash.cpp
        src/qt/NumericStatisticsMessage.cpp
        src/qt/NumericStatisticsMessage.h
        src/qt/StringStatisticsMessage.cpp
        src/qt/StringStatisticsMessage.h
        src/model/dataframe/DataFrameMetadata.cpp
        src/model/dataframe/DataFrameMetadata.h
        src/model/dataframe/ColumnTypeAtomVisitor.cpp
        src/model/dataframe/ColumnTypeAtomVisitor.h
        src/model/dataframe/Column.h
        src/model/dataframe/Column.cpp
        src/model/SaveException.h
        src/math/CategoryAlgorithm.cpp
        src/math/CategoryAlgorithm.h
        src/math/StringAlgorithm.cpp
        src/math/StringAlgorithm.h
        src/qt/KernelDataMessage.cpp
        src/qt/KernelDataMessage.h
        src/qt/tree/TreeHelper.h
        src/qt/tree/TreeHelper.cpp
        src/io/Directory.cpp
        src/qt/FieldDelimiterDialog.cpp
        src/qt/FieldDelimiterDialog.h
        src/qt/FieldDelimiterDialog.ui
        src/qt/model/FilterQtModel.cpp
        src/qt/model/FilterQtModel.h
        src/model/FileGroup.cpp
        src/model/FileGroup.h
        src/qt/FilterTableDelegate.h
        src/qt/FilterTableDelegate.cpp
        src/qt/tree/WorkspaceTree.cpp
        src/qt/tree/WorkspaceTree.h
        src/model/convert/ColumnConverter.cpp
        src/model/convert/ColumnConverter.h
        src/model/convert/DateColumnConverter.cpp
        src/model/convert/DateColumnConverter.h
        src/model/convert/InputMapping.cpp
        src/model/convert/InputMapping.h
        src/model/convert/InputConversion.cpp
        src/model/convert/InputConversion.h
        src/core/StrUtil.h
        src/core/StrUtil.cpp
        src/core/DateParser.cpp
        src/core/DateParser.h
        src/qt/FieldAnalyzerDialog.cpp
        src/qt/FieldAnalyzerDialog.h
        src/qt/FieldAnalyzerDialog.ui
        src/model/convert/BooleanColumnConverter.cpp
        src/model/convert/BooleanColumnConverter.h
        src/model/convert/ConvertValue.h
        src/model/convert/IntegerColumnConverter.cpp
        src/model/convert/IntegerColumnConverter.h
        src/model/convert/RealColumnConverter.cpp
        src/model/convert/RealColumnConverter.h
        src/model/convert/StringColumnConverter.cpp
        src/model/convert/StringColumnConverter.h
        src/model/dataframe/Category.cpp
        src/model/dataframe/Category.h
        src/model/convert/CategoryColumnConverter.cpp
        src/model/convert/CategoryColumnConverter.h
        src/model/convert/NAColumnConverter.cpp
        src/model/convert/NAColumnConverter.h
        src/math/ColumnAlgorithm.h
        src/qt/CategoryStatisticsMessage.cpp
        src/qt/CategoryStatisticsMessage.h
        src/qt/DateStatisticsMessage.cpp
        src/qt/DateStatisticsMessage.h
        src/model/UserPreference.cpp
        src/model/UserPreference.h
        src/qt/PreferenceDialog.cpp
        src/qt/PreferenceDialog.h
        src/qt/PreferenceDialog.ui
        src/model/UserPreferenceList.cpp
        src/model/UserPreferenceList.h
        src/model/SingleReport.cpp
        src/model/SingleReport.h
        src/model/SampleFileReport.cpp
        src/model/SampleFileReport.h
        src/core/Preference.h
        src/model/dataframe/FastParser.h
        src/model/dataframe/FastParser.cpp
        src/model/dataframe/CsvWriter.cpp
        src/model/dataframe/CsvWriter.h
        src/model/dataframe/MemoryMap.cpp
        src/model/dataframe/MemoryMap.h
        src/qt/model/MemoryMapModel.cpp
        src/qt/model/MemoryMapModel.h
        src/qt/widget/ComboHelper.h
        src/qt/widget/ComboHelper.cpp
        src/qt/widget/DialogHelper.h
        src/qt/widget/DialogHelper.cpp
        src/qt/widget/FieldIcon.h
        src/qt/widget/FieldIcon.cpp
        src/plugin/PluginLibrary.cpp
        src/plugin/PluginLibrary.h
        src/plugin/PluginEntry.cpp
        src/plugin/PluginEntry.h
        src/qt/PluginDialog.cpp
        src/qt/PluginDialog.h
        src/qt/PluginDialog.ui
        src/qt/ThemeDialog.cpp
        src/qt/ThemeDialog.h
        src/qt/ThemeDialog.ui
        src/model/PreferenceUpdatedMessage.cpp
        src/model/PreferenceUpdatedMessage.h
        src/default/DefaultTheme.h
        src/default/DefaultTheme.cpp
        src/default/DefaultConfiguration.h
        src/default/DefaultConfiguration.cpp
        src/model/ThemeUpdatedMessage.cpp
        src/model/ThemeUpdatedMessage.h
        src/default/DefaultPreference.cpp
        src/default/DefaultPreference.h
        src/qt/ErrorDialog.h
        src/qt/ErrorDialog.cpp
        src/math/KernelDensityEstimator.cpp
        src/math/KernelDensityEstimator.h
        src/qt/ChoosePluginDialog.cpp
        src/qt/ChoosePluginDialog.h
        src/qt/ChoosePluginDialog.ui
        src/model/ReportCreatedMessage.cpp
        src/model/ReportCreatedMessage.h
        src/model/ReportMessage.cpp
        src/model/ReportMessage.h
        src/model/ScriptMessage.cpp
        src/model/ScriptMessage.h
        src/model/RenameMessage.cpp
        src/model/RenameMessage.h
        src/qt/RenameDialog.cpp
        src/qt/RenameDialog.h
        src/qt/RenameDialog.ui
        src/model/Script.cpp
        src/model/Script.h
        src/qt/algorithm/QtHash.h
        src/qt/algorithm/QtHash.cpp
        src/model/convert/NAColumnConverter.cpp
        src/model/convert/NAColumnConverter.h
        src/model/Report.h
        src/model/Report.cpp
        src/controller/ScriptController.cpp
        src/controller/ScriptController.h
        src/qt/LogDialog.cpp
        src/qt/LogDialog.h
        src/qt/LogDialog.ui
        src/model/transform/Transform.cpp
        src/model/transform/Transform.h
        src/model/transform/FunctionStep.cpp
        src/model/transform/FunctionStep.h
        src/model/transform/DataFrameSpec.cpp
        src/model/transform/DataFrameSpec.h
        src/model/transform/FieldSpec.cpp
        src/model/transform/FieldSpec.h
        src/model/transform/ReorderStep.cpp
        src/model/transform/ReorderStep.h
        src/model/transform/InOutStep.cpp
        src/model/transform/InOutStep.h
        src/model/transform/InStep.cpp
        src/model/transform/InStep.h
        src/model/transform/OutStep.cpp
        src/model/transform/OutStep.h
        src/model/transform/MapStep.cpp
        src/model/transform/MapStep.h
        src/model/transform/TransformResult.cpp
        src/model/transform/TransformResult.h
        src/model/transform/TransformException.cpp
        src/model/transform/TransformException.h
        src/model/transform/NumericFunction.h
        src/model/transform/StringFunction.cpp
        src/model/transform/CellFunction.cpp
        src/qt/TransformBuildTab.cpp
        src/qt/TransformBuildTab.h
        src/qt/TransformBuildTab.ui
        src/qt/model/TransformQtModel.cpp
        src/qt/model/TransformQtModel.h
        src/qt/MapStepDialog.cpp
        src/qt/MapStepDialog.h
        src/qt/MapStepDialog.ui
        src/qt/FunctionDialog.cpp
        src/qt/FunctionDialog.h
        src/qt/FunctionDialog.ui
        src/qt/transform/AddFormulaWidget.cpp
        src/qt/transform/AddFormulaWidget.h
        src/qt/transform/AddFormulaWidget.ui
        src/qt/transform/AppendWidget.cpp
        src/qt/transform/AppendWidget.h
        src/qt/transform/AppendWidget.ui
        src/qt/transform/FunctionNames.h
        src/qt/transform/UnaryFunctionWidget.cpp
        src/qt/transform/UnaryFunctionWidget.h
        src/qt/transform/UnaryFunctionWidget.ui
        src/qt/transform/ConcatWidget.cpp
        src/qt/transform/ConcatWidget.h
        src/qt/transform/ConcatWidget.ui
        src/qt/transform/ReplaceWidget.cpp
        src/qt/transform/ReplaceWidget.h
        src/qt/transform/ReplaceWidget.ui
        src/qt/transform/SubstringWidget.cpp
        src/qt/transform/SubstringWidget.h
        src/qt/transform/SubstringWidget.ui
        src/qt/transform/TransformWidget.cpp
        src/qt/transform/TransformWidget.h
        src/model/arithmetic/FormulaToken.h
        src/model/arithmetic/NumberToken.cpp
        src/model/arithmetic/NumberToken.h
        src/model/arithmetic/Operator.h
        src/model/arithmetic/FieldToken.cpp
        src/model/arithmetic/FieldToken.h
        src/model/arithmetic/OperatorToken.cpp
        src/model/arithmetic/OperatorToken.h
        src/model/arithmetic/FormulaExpression.cpp
        src/model/arithmetic/FormulaExpression.h
        src/qt/ReorderStepDialog.cpp
        src/qt/ReorderStepDialog.h
        src/qt/ReorderStepDialog.ui
        src/model/transform/RunHistory.cpp
        src/model/transform/RunHistory.h
        src/model/transform/SingleRun.cpp
        src/model/transform/SingleRun.h
        src/model/transform/TransformStep.cpp
        src/model/transform/TransformStep.h
        src/model/transform/StartStep.cpp
        src/model/transform/StartStep.h
        src/model/transform/Pipeline.cpp
        src/model/transform/Pipeline.h
        src/model/transform/VariableStep.cpp
        src/model/transform/VariableStep.h
        src/model/transform/ExecutionState.cpp
        src/model/transform/ExecutionState.h
        src/qt/VariableStepDialog.cpp
        src/qt/VariableStepDialog.h
        src/qt/VariableStepDialog.ui
)

add_executable(PreferenceFileGenerator
        src/core/Preference.h
        src/core/DateParser.cpp
        src/core/DateParser.h
        src/io/Directory.cpp
        src/io/Directory.h
        src/default/DefaultPreference.cpp
        src/default/DefaultPreference.h
        src/default/DefaultTheme.cpp
        src/default/DefaultTheme.h
        src/model/UserPreference.cpp
        src/model/UserPreference.h
        src/model/UserPreferenceList.cpp
        src/model/UserPreferenceList.h
        src/model/Theme.h
        src/model/Theme.cpp
        tool/CreateDefaultConfigFiles.cpp
)

# Windows can't execute the .sh directly, so run it through Git's bash (not WSL's
# System32\bash.exe, which sees a different filesystem)
set(CHECK_INCLUDE_GUARD_COMMAND ${CMAKE_SOURCE_DIR}/script/cleanup/check_include_guard.sh)
if(CMAKE_HOST_WIN32)
    find_program(GIT_BASH bash PATHS "C:/Program Files/Git/bin" NO_DEFAULT_PATH REQUIRED)
    list(PREPEND CHECK_INCLUDE_GUARD_COMMAND ${GIT_BASH})
endif()

add_custom_target(check_include_guards
        COMMAND ${CHECK_INCLUDE_GUARD_COMMAND}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Checking that all C++ headers under src/ use DTP_ prefixed include guards"
        VERBATIM
)

# version shown by Help -> Version. Set on the one file that uses it, so a version change does not rebuild everything
set_source_files_properties(src/app/DataTransformPro.cpp PROPERTIES
        COMPILE_DEFINITIONS "DTP_VERSION=\"${PROJECT_VERSION}\"")

add_executable(DataTransformPro
        src/main.cpp
        ${PROJECT_SOURCES}
        src/model/transform/StringFunction.h
        src/model/transform/CellFunction.h
        src/model/transform/StartStep.cpp
        src/model/transform/StartStep.h
)

add_dependencies(DataTransformPro check_include_guards)

target_link_libraries(DataTransformPro
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        nlohmann_json::nlohmann_json)

target_link_libraries(PreferenceFileGenerator
        Qt::Core
        Qt::Gui
        nlohmann_json::nlohmann_json)


add_executable(RunFieldAnalyzerDialog
        test/dialog/runFieldAnalyzerDialog.cpp
        test/dialog/DialogRunnerHelper.h
        ${PROJECT_SOURCES}
)

add_executable(RunPreferenceDialog
        test/dialog/runPreferenceDialog.cpp
        test/dialog/DialogRunnerHelper.h
        ${PROJECT_SOURCES}
)

add_executable(RunPluginDialog
        test/dialog/runPluginDialog.cpp
        test/dialog/DialogRunnerHelper.h
        ${PROJECT_SOURCES}
)

add_executable(RunChoosePluginDialog
        test/dialog/runChoosePluginDialog.cpp
        test/dialog/DialogRunnerHelper.h
        ${PROJECT_SOURCES}
)

add_executable(RunRenameDialog
        test/dialog/runRenameDialog.cpp
        test/dialog/DialogRunnerHelper.h
        ${PROJECT_SOURCES}
)

add_executable(RunTransformBuildTabDialog
        test/dialog/runTransformBuildTabDialog.cpp
        test/dialog/DialogRunnerHelper.h
        ${PROJECT_SOURCES}
)

add_executable(RunMapStepDialog
        test/dialog/runMapStepDialog.cpp
        test/dialog/DialogRunnerHelper.h
        ${PROJECT_SOURCES}
)

add_executable(RunReorderStepDialog
        test/dialog/runReorderStepDialog.cpp
        test/dialog/DialogRunnerHelper.h
        ${PROJECT_SOURCES}
)

add_executable(RunVariableStepDialog
        test/dialog/runVariableStepDialog.cpp
        test/dialog/DialogRunnerHelper.h
        ${PROJECT_SOURCES}
)

add_executable(RunFunctionDialog
        test/dialog/runFunctionDialog.cpp
        test/dialog/DialogRunnerHelper.h
        ${PROJECT_SOURCES}
)

add_executable(Regression
        ${PROJECT_SOURCES}
        test/regression/helper/TestResultCollector.h
        test/regression/QtTestRunner.cpp
        test/regression/helper/DataCreator.h
        test/regression/helper/DataCreator.cpp
        test/regression/helper/DataFrameTabHelper.h
        test/regression/helper/DataFrameTabHelper.cpp
        test/regression/helper/SampleData.h
        test/regression/helper/TestDataSet.h
        test/regression/helper/SampleData.cpp
        test/regression/helper/TableHelper.h
        test/regression/helper/TableHelper.cpp
        test/regression/helper/FieldHelper.h
        test/regression/helper/FieldHelper.cpp
        test/regression/helper/TreeHelper.h
        test/regression/helper/TreeHelper.cpp
        test/regression/component/TestRowFilter.cpp
        test/regression/component/TestRowFilter.h
        test/regression/component/TestDataFrameTab.cpp
        test/regression/component/TestDataFrameTab.h
        test/regression/app/TestTree.cpp
        test/regression/app/TestTree.h
        test/regression/common/FullApplicationTest.cpp
        test/regression/common/FullApplicationTest.h
        test/regression/AppTests.h
        test/regression/AppTests.cpp
        test/regression/ComponentTests.h
        test/regression/ComponentTests.cpp
)


target_link_libraries(Regression
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt6::Test
        nlohmann_json::nlohmann_json)

target_link_libraries(RunFieldAnalyzerDialog
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        nlohmann_json::nlohmann_json)

target_link_libraries(RunPreferenceDialog
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        nlohmann_json::nlohmann_json)

target_link_libraries(RunPluginDialog
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        nlohmann_json::nlohmann_json)

target_link_libraries(RunChoosePluginDialog
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        nlohmann_json::nlohmann_json)

target_link_libraries(RunRenameDialog
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        nlohmann_json::nlohmann_json)

target_link_libraries(RunTransformBuildTabDialog
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        nlohmann_json::nlohmann_json)

target_link_libraries(RunMapStepDialog
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        nlohmann_json::nlohmann_json)

target_link_libraries(RunReorderStepDialog
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        nlohmann_json::nlohmann_json)

target_link_libraries(RunVariableStepDialog
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        nlohmann_json::nlohmann_json)

target_link_libraries(RunFunctionDialog
        cpptrace::cpptrace
        plugin_api
        Qt::Core
        Qt::Gui
        Qt::Widgets
        nlohmann_json::nlohmann_json)

# Add the resource to your target (replace <your_target> with your actual executable/library name)
target_sources(DataTransformPro PRIVATE ${IMAGE_QRC_SRCS})

target_sources(Regression PRIVATE ${IMAGE_QRC_SRCS})

target_sources(RunFieldAnalyzerDialog PRIVATE ${IMAGE_QRC_SRCS})

target_sources(RunPreferenceDialog PRIVATE ${IMAGE_QRC_SRCS})

target_sources(RunPluginDialog PRIVATE ${IMAGE_QRC_SRCS})

target_sources(RunChoosePluginDialog PRIVATE ${IMAGE_QRC_SRCS})

target_sources(RunRenameDialog PRIVATE ${IMAGE_QRC_SRCS})

target_sources(RunTransformBuildTabDialog PRIVATE ${IMAGE_QRC_SRCS})

target_sources(RunMapStepDialog PRIVATE ${IMAGE_QRC_SRCS})

target_sources(RunReorderStepDialog PRIVATE ${IMAGE_QRC_SRCS})

target_sources(RunVariableStepDialog PRIVATE ${IMAGE_QRC_SRCS})

target_sources(RunFunctionDialog PRIVATE ${IMAGE_QRC_SRCS})

# TESTING
FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.7.1 # or the latest version
)

FetchContent_MakeAvailable(Catch2)

add_executable(UnitTests
        ${PROJECT_SOURCES}
        #test/main.cpp
        test/core/IdTest.cpp
        test/model/dataframe/DataFrameTest.cpp
        test/model/dataframe/ColumnStatisticsTest.cpp
        test/model/dataframe/RowTest.cpp
        test/model/dataframe/ColumnTest.cpp
        test/model/dataframe/ConversionTest.cpp
        test/model/dataframe/TokenizerTest.cpp
        test/model/WorkspaceTest.cpp
        test/model/ScriptMessageTest.cpp
        test/model/ReportMessageTest.cpp
        test/model/RenameMessageTest.cpp
        test/qt/RenameDialogTest.cpp
        test/qt/LogDialogTest.cpp
        test/qt/widget/ComboHelperTest.cpp
        test/qt/transform/AddFormulaWidgetTest.cpp
        test/model/ScriptTest.cpp
        test/model/transform/FieldSpecTest.cpp
        test/model/transform/DataFrameSpecTest.cpp
        test/model/transform/NumericFunctionTest.cpp
        test/model/transform/StringFunctionTest.cpp
        test/model/transform/CellFunctionTest.cpp
        test/model/transform/OutStepTest.cpp
        test/model/transform/StartStepTest.cpp
        test/model/transform/PipelineTest.cpp
        test/model/transform/VariableStepTest.cpp
        test/model/transform/ReorderStepTest.cpp
        test/model/transform/MapStepTest.cpp
        test/model/transform/TransformTest.cpp
        test/model/transform/SingleRunTest.cpp
        test/model/transform/RunHistoryTest.cpp
        test/model/arithmetic/FormulaTokenTest.cpp
        test/model/arithmetic/FormulaExpressionTest.cpp
        test/core/pubsub/TextMessage.cpp
        test/core/pubsub/TextMessage.h
        test/core/pubsub/NumberMessage.cpp
        test/core/pubsub/NumberMessage.h
        test/core/PubSubTest.cpp
        test/core/pubsub/ClassSubscriber.cpp
        test/core/pubsub/ClassSubscriber.h
        test/io/DirectoryTest.cpp
        test/system/CrashReporterTest.cpp
        test/model/ApplicationConfigurationTest.cpp
        test/model/dataframe/DataFrameDataThreadTest.cpp
        test/model/dataframe/DataFrameLoaderTest.cpp
        test/model/dataframe/DataFrameMessageTest.cpp
        test/core/StrUtilTest.cpp
        test/core/ContainerHelperTest.cpp
        test/model/dataframe/TestSubscriber.cpp
        test/model/dataframe/TestSubscriber.h
        test/core/CellPositionTest.cpp
        test/qt/stats/SummaryTest.cpp
        test/qt/NumberFormatTest.cpp
        test/qt/algorithm/QtHashTest.cpp
        test/math/KDETests.cpp
        test/math/KernelDensityAlgorithmTest.cpp
        test/math/HashTest.cpp
        test/model/dataframe/ColumnTypeAtomVisitorTest.cpp
        test/math/VectorAlgorithmTest.cpp
        test/math/EdgeAlgorithmTest.cpp
        test/math/DateAlgorithmTest.cpp
        test/math/StringAlgorithmTest.cpp
        test/math/SingleAlgorithmTest.cpp
        test/controller/DelimiterAnalyzerTest.cpp
        test/controller/FileControllerTest.cpp
        test/controller/GroupControllerTest.cpp
        test/controller/ReportControllerTest.cpp
        test/controller/ScriptControllerTest.cpp
        test/model/FileGroupTest.cpp
        test/model/convert/DateColumnConverterTest.cpp
        test/model/convert/InputMappingTest.cpp
        test/model/dataframe/DataFrameMetadataTest.cpp
        test/core/DateParserTest.cpp
        test/model/convert/InputConversionTest.cpp
        test/model/convert/BooleanColumnConverterTest.cpp
        test/model/convert/NAColumnConverterTest.cpp
        test/model/convert/NumericColumnConverterTest.cpp
        test/model/dataframe/CategoryTest.cpp
        test/model/convert/CategoryColumnConverterTest.cpp
        test/math/CategoryAlgorithmTest.cpp
        test/math/MathFunctionTest.cpp
        test/math/ColorTest.cpp
        test/math/RandTest.cpp
        test/math/CountedItemTest.cpp
        test/model/UserPreferenceTest.cpp
        test/model/UserPreferenceListTest.cpp
        test/model/SingleReportTest.cpp
        test/model/ReportTest.cpp
        test/worker/StatisticsThreadTest.cpp
        test/worker/ReportGeneratorTest.cpp
        test/worker/ColumnStatisticsCalculatorTest.cpp
        test/helper/PreferenceHelper.cpp
        test/helper/PreferenceHelper.h
        test/qt/model/MemoryMapModelTest.cpp
        test/qt/model/TransformQtModelTest.cpp
        test/model/dataframe/MemoryMapTest.cpp
        test/model/dataframe/CsvQuotingTest.cpp
        test/model/dataframe/CsvWriterTest.cpp
        test/plugin/PluginLibraryTest.cpp
        test/helper/ApplicationHelper.cpp
        test/helper/SamplePluginHelper.h
        test/helper/TempCleanupListener.cpp
        test/plugin/PluginEntryTest.cpp
        test/qt/KernelDataMessageTest.cpp
        test/qt/StatisticsMessageTest.cpp
        test/qt/DataframeStatsCacheTest.cpp
        test/qt/tree/WorkspaceTreeTest.cpp
        test/qt/tree/WorkspaceTreeItemTest.cpp
        test/qt/tree/TreeHelperTest.cpp
        test/qt/tab/TabUtilTest.cpp
        test/qt/FilterTableTest.cpp
        test/qt/DataFrameTabTest.cpp
        test/qt/model/QtLoadExceptionTest.cpp
        test/math/MathExceptionTest.cpp
        test/model/SaveExceptionTest.cpp
        test/model/LoadExceptionTest.cpp
        test/model/WorkspaceMessageTest.cpp
        test/model/PreferenceUpdatedMessageTest.cpp
        test/model/ThemeUpdatedMessageTest.cpp
        test/default/DefaultThemeTest.cpp
        test/model/ThemeTest.cpp
        test/model/convert/StringColumnConverterTest.cpp
)

add_executable(ThreadRunner
        src/io/Directory.cpp
        src/io/Directory.h
        test/concurrency/Worker.cpp
        test/concurrency/Worker.h
        test/concurrency/main.cpp
        test/concurrency/ThreadController.cpp
        test/concurrency/ThreadController.h
        test/concurrency/MainWindow.cpp
        test/concurrency/MainWindow.h
)

target_link_libraries(ThreadRunner
        cpptrace::cpptrace
        Qt::Core
        Qt::Gui
        Qt::Widgets
)

target_link_libraries(UnitTests PRIVATE
        cpptrace::cpptrace
        Catch2::Catch2WithMain
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt6::Test
        nlohmann_json::nlohmann_json
        plugin_api
)

target_include_directories(UnitTests PRIVATE ${CMAKE_SOURCE_DIR}/test)

# WorkspaceTree tests compare node icons with the :/image resources
target_sources(UnitTests PRIVATE ${IMAGE_QRC_SRCS})

# Enable testing and add the oldtest to CTest
enable_testing()
include(Catch)
# Windows: test discovery runs UnitTests.exe after the build, which needs the Qt DLLs on PATH
# (otherwise it exits with 0xc0000135 STATUS_DLL_NOT_FOUND)
if(WIN32)
    catch_discover_tests(UnitTests DL_PATHS "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_BINS}")
else()
    catch_discover_tests(UnitTests)
endif()

# Windows: copy the Qt DLLs and platform plugin next to each executable so it also starts when run
# directly (e.g. from CLion) without Qt's bin dir on PATH
if(WIN32)
    # the executables share a build dir, so parallel deploys would write the same DLLs; a size-1
    # Ninja pool serializes their link (+ POST_BUILD) steps to avoid Windows sharing violations
    set_property(GLOBAL APPEND PROPERTY JOB_POOLS qt_deploy=1)
    foreach(qt_consumer IN ITEMS DataTransformPro UnitTests Regression ThreadRunner RunFieldAnalyzerDialog
            RunPreferenceDialog RunPluginDialog RunChoosePluginDialog RunRenameDialog RunTransformBuildTabDialog
            RunMapStepDialog RunReorderStepDialog RunVariableStepDialog RunFunctionDialog)
        add_custom_command(TARGET ${qt_consumer} POST_BUILD
                COMMAND "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_BINS}/windeployqt.exe"
                        --no-translations --no-compiler-runtime --no-system-d3d-compiler --no-opengl-sw
                        $<TARGET_FILE:${qt_consumer}>
                COMMENT "Deploying Qt runtime next to ${qt_consumer}"
                VERBATIM
        )
        set_property(TARGET ${qt_consumer} PROPERTY JOB_POOL_LINK qt_deploy)
    endforeach()
endif()

# Dummy plugins built into test/samplePlugins/ for PluginLibrary tests and dialog harnesses.
# macOS only for now (the tests and harness look for .dylib files)
if(APPLE)
    add_subdirectory(test/samplePlugins/src)
    add_dependencies(UnitTests SamplePlugins)
    add_dependencies(RunPluginDialog SamplePlugins)
    add_dependencies(RunChoosePluginDialog SamplePlugins)
endif()

# DataTransformPro (via PluginLoader), UnitTests (via PluginLibraryTest) and Regression
# resolve plugins relative to QCoreApplication::applicationDirPath(), i.e.
# next to the built executable - so copy the source plugins/ dir there.
# A custom target (always out of date) rather than POST_BUILD, so a rebuilt
# plugin dropped into plugins/ is picked up even when the consumer doesn't relink.
# $<TARGET_FILE_DIR:...> (rather than CMAKE_BINARY_DIR) keeps this correct under
# multi-config generators that nest a Debug/Release subdirectory.
foreach(plugin_consumer IN ITEMS DataTransformPro UnitTests Regression)
    add_custom_target(${plugin_consumer}_copy_plugins ALL
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                    ${CMAKE_SOURCE_DIR}/plugins
                    $<TARGET_FILE_DIR:${plugin_consumer}>/plugins
            COMMENT "Copying plugins/ next to ${plugin_consumer}"
    )
    add_dependencies(${plugin_consumer} ${plugin_consumer}_copy_plugins)
endforeach()
# both executables live in the same build dir, so the copies share a destination; serialize
# them, since parallel copies onto the same files fail on Windows (sharing violation)
add_dependencies(UnitTests_copy_plugins DataTransformPro_copy_plugins)

# ---------------------------------------------------------------------------
# Code coverage  (do NOT use CMAKE_BUILD_TYPE=Debug — inherits -fsanitize=address
#                 which is incompatible with --coverage; use RelWithDebInfo)
# Usage: script/test_coverage/run_coverage.sh   OR
#        cmake -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=RelWithDebInfo .. && cmake --build . --target coverage
# ---------------------------------------------------------------------------
option(ENABLE_COVERAGE "Instrument UnitTests with gcov/lcov coverage" OFF)

# Comma-separated list of source files (relative to CMAKE_SOURCE_DIR) to exclude from the
# coverage report, e.g. "app/DataTransformPro.cpp,worker/ReportGenerator.h". Comma (not
# semicolon) so the value survives as a single COMMAND argument below — CMake treats ';' as a
# list separator and splits on it when building the custom target's command line. Set by
# script/test_coverage/run_coverage.sh; can also be overridden directly via -DCOVERAGE_EXCLUDE_FILES=...
set(COVERAGE_EXCLUDE_FILES "" CACHE STRING "Source files to exclude from coverage report")

if(ENABLE_COVERAGE)
    target_compile_options(UnitTests PRIVATE -fprofile-instr-generate -fcoverage-mapping)
    target_link_options(UnitTests PRIVATE -fprofile-instr-generate)

    add_custom_target(coverage
        COMMENT "Running tests and generating HTML coverage report"
        COMMAND ${CMAKE_COMMAND}
                -DTEST_EXE=$<TARGET_FILE:UnitTests>
                -DBUILD_DIR=${CMAKE_BINARY_DIR}
                -DSRC_DIR=${CMAKE_SOURCE_DIR}
                -DCTEST_EXE=${CMAKE_CTEST_COMMAND}
                -DEXCLUDE_FILES=${COVERAGE_EXCLUDE_FILES}
                -P ${CMAKE_SOURCE_DIR}/cmake/RunCoverage.cmake
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        DEPENDS UnitTests
    )
endif()

# ---------------------------------------------------------------------------
# Load performance  (do NOT use CMAKE_BUILD_TYPE=Debug — ASan distorts time and memory;
#                    use build-profile, RelWithDebInfo — see perf_combined.md)
# Usage: cmake -DENABLE_PERF_TESTS=ON -B build-profile && cmake --build build-profile --target perf_report
#        -> performance/<os>_load_perf_report.html  (<os> = osx | windows | linux)
# ---------------------------------------------------------------------------
option(ENABLE_PERF_TESTS "Build the load benchmark and the perf_report target" OFF)
option(DTP_PERF_LARGE "Also generate and benchmark the 2/5/10 GB files (needs ~18 GB disk)" ON)
option(DTP_PERF_CLEANUP "Delete generated files >= 1 GB after perf_report finishes (regenerated next run)" ON)
option(DTP_PERF_PURGE "Run 'sudo -n purge' before each file so first runs are cold (macOS, passwordless sudo)" OFF)
set(DTP_PERF_DATA_DIR "${CMAKE_BINARY_DIR}/perf-data" CACHE PATH "Generated perf CSVs - point outside the build dir to survive clean builds")
# committed to git - compare its git history to track performance over time
set(DTP_PERF_REPORT_DIR "${CMAKE_SOURCE_DIR}/performance" CACHE PATH "Where perf_report writes <os>_load_perf_report.html")
# one report per platform, so results from different OSes don't overwrite each other
if(APPLE)
    set(DTP_PERF_OS "osx")
elseif(WIN32)
    set(DTP_PERF_OS "windows")
else()
    set(DTP_PERF_OS "linux")
endif()
set(DTP_PERF_REPORT_NAME "${DTP_PERF_OS}_load_perf_report.html")

if(ENABLE_PERF_TESTS)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR CMAKE_CXX_FLAGS MATCHES "-fsanitize")
        message(WARNING "ENABLE_PERF_TESTS with a Debug/sanitizer build: timings and memory will not be representative. Use build-profile (RelWithDebInfo).")
    endif()

    add_executable(LoadBenchmark
            ${PROJECT_SOURCES}
            test/perf/LoadBenchmark.cpp
            test/perf/MemoryProbe.cpp
            test/perf/MemoryProbe.h
            test/perf/PerfCommon.h
            test/helper/PreferenceHelper.cpp
            test/helper/PreferenceHelper.h
    )
    target_sources(LoadBenchmark PRIVATE ${IMAGE_QRC_SRCS})
    target_include_directories(LoadBenchmark PRIVATE ${CMAKE_SOURCE_DIR}/test)
    target_compile_definitions(LoadBenchmark PRIVATE DTP_PERF_BUILD_TYPE="${CMAKE_BUILD_TYPE}")
    target_link_libraries(LoadBenchmark
            cpptrace::cpptrace
            plugin_api
            Qt::Core
            Qt::Gui
            Qt::Widgets
            nlohmann_json::nlohmann_json)
    if(WIN32)
        target_link_libraries(LoadBenchmark psapi)
    endif()

    # Qt::Core only for the ColumnType header's includes - the generator itself is plain C++
    add_executable(PerfDataGenerator
            test/perf/PerfDataGenerator.cpp
            test/perf/PerfCommon.h
    )
    target_link_libraries(PerfDataGenerator Qt::Core nlohmann_json::nlohmann_json)

    add_executable(PerfReport
            test/perf/PerfReport.cpp
            test/perf/PerfCommon.h
    )
    target_link_libraries(PerfReport nlohmann_json::nlohmann_json)

    set(PERF_GENERATOR_ARGS --out-dir ${DTP_PERF_DATA_DIR})
    if(DTP_PERF_LARGE)
        list(APPEND PERF_GENERATOR_ARGS --large)
    endif()
    # always runs; the generator skips files whose sidecar stamp is current, so this is cheap after
    # the first run - an add_custom_command OUTPUT would regenerate GBs whenever the generator relinks
    add_custom_target(perf_data
            COMMAND $<TARGET_FILE:PerfDataGenerator> ${PERF_GENERATOR_ARGS}
            DEPENDS PerfDataGenerator
            COMMENT "Generating load performance data in ${DTP_PERF_DATA_DIR}"
            VERBATIM
    )

    set(PERF_EVICT OFF)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        set(PERF_EVICT ON)
    endif()
    add_custom_target(perf_report
            COMMAND ${CMAKE_COMMAND}
                    -DBENCH_EXE=$<TARGET_FILE:LoadBenchmark>
                    -DREPORT_EXE=$<TARGET_FILE:PerfReport>
                    -DDATA_DIR=${DTP_PERF_DATA_DIR}
                    -DREPO_DIR=${CMAKE_SOURCE_DIR}
                    -DOUT_DIR=${CMAKE_BINARY_DIR}/perf-report
                    -DREPORT_DIR=${DTP_PERF_REPORT_DIR}
                    -DREPORT_NAME=${DTP_PERF_REPORT_NAME}
                    -DPURGE=${DTP_PERF_PURGE}
                    -DEVICT=${PERF_EVICT}
                    -DCLEANUP=${DTP_PERF_CLEANUP}
                    -P ${CMAKE_SOURCE_DIR}/cmake/RunPerf.cmake
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
            DEPENDS LoadBenchmark PerfReport perf_data
            COMMENT "Running load performance benchmark and writing HTML report"
            VERBATIM
    )

    # only runs with: ctest -C Perf -L perf  (CONFIGURATIONS keeps it out of a plain ctest run)
    add_test(NAME LoadPerformance
            COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target perf_report
            CONFIGURATIONS Perf)
    set_tests_properties(LoadPerformance PROPERTIES LABELS perf TIMEOUT 14400)
endif()

#if(APPLE)
#    set_target_properties(DataTransformPro PROPERTIES
#            MACOSX_BUNDLE TRUE
#            MACOSX_BUNDLE_GUI_IDENTIFIER "com.epistatic.DataTransformPro"
#            MACOSX_BUNDLE_BUNDLE_NAME "DataTransformPro"
#            MACOSX_BUNDLE_BUNDLE_VERSION "1.0"
#            MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0"
#    )
add_executable(KDE
        src/math/KernelDensityEstimator.cpp
        test/main_kde.cpp

)
