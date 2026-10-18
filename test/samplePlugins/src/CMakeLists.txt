# Dummy plugins for testing PluginLibrary and the plugin dialogs (macOS only).
# Each add_sample_plugin() call builds one .dylib into test/samplePlugins/ from the shared
# Sample*Plugin sources, with its identity (name/description/version/license) injected as
# compile definitions and its Q_PLUGIN_METADATA json generated into the target's binary dir.
#
# Note: the dylibs inherit this build's flags, so ones built by build-debug (ASan) only load
# into ASan-instrumented hosts. Rebuild from the matching build dir when switching.

set(SAMPLE_PLUGIN_OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)

set(SAMPLE_IID_PLUGIN "\"org.epistatic.PluginInterface/${DTP_PLUGIN_VERSION}\"")
set(SAMPLE_IID_WIDGET "\"org.epistatic.WidgetPluginInterface/${DTP_PLUGIN_VERSION}\"")
set(SAMPLE_IID_KDE "\"org.epistatic.KernelDensityPluginInterface/${DTP_PLUGIN_VERSION}\"")
set(SAMPLE_IID_REPORT "\"org.epistatic.ReportPluginInterface/${DTP_PLUGIN_VERSION}\"")
set(SAMPLE_IID_SCRIPT "\"org.epistatic.ScriptPluginInterface/${DTP_PLUGIN_VERSION}\"")

set(SAMPLE_PLUGIN_TARGETS "")

# kind: REPORT | SCRIPT | WIDGET | KDE. KEY_INTERFACE overrides the metadata KeyInterface (to build a
# plugin PluginLibrary must reject). LICENSE is an api::LicenseStatus enumerator name.
function(add_sample_plugin target)
    cmake_parse_arguments(ARG "" "KIND;NAME;DESCRIPTION;VERSION;LICENSE;KEY_INTERFACE" "" ${ARGN})

    if(ARG_KIND STREQUAL "REPORT")
        set(sources SampleReportPlugin.cpp SampleReportPlugin.h)
        set(key ${SAMPLE_IID_REPORT})
        set(implemented "${SAMPLE_IID_REPORT},\n    ${SAMPLE_IID_PLUGIN}")
    elseif(ARG_KIND STREQUAL "SCRIPT")
        set(sources SampleScriptPlugin.cpp SampleScriptPlugin.h)
        set(key ${SAMPLE_IID_SCRIPT})
        set(implemented "${SAMPLE_IID_SCRIPT},\n    ${SAMPLE_IID_PLUGIN}")
    elseif(ARG_KIND STREQUAL "WIDGET")
        set(sources SampleWidgetPlugin.cpp SampleWidgetPlugin.h)
        set(key ${SAMPLE_IID_WIDGET})
        set(implemented "${SAMPLE_IID_WIDGET},\n    ${SAMPLE_IID_PLUGIN}")
    elseif(ARG_KIND STREQUAL "KDE")
        set(sources SampleKernelDensityPlugin.cpp SampleKernelDensityPlugin.h)
        set(key ${SAMPLE_IID_KDE})
        set(implemented "${SAMPLE_IID_KDE},\n    ${SAMPLE_IID_WIDGET},\n    ${SAMPLE_IID_PLUGIN}")
    else()
        message(FATAL_ERROR "add_sample_plugin(${target}): unknown KIND '${ARG_KIND}'")
    endif()
    if(ARG_KEY_INTERFACE)
        set(key "\"${ARG_KEY_INTERFACE}\"")
    endif()

    if(NOT ARG_VERSION MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)$")
        message(FATAL_ERROR "add_sample_plugin(${target}): VERSION must be major.minor.patch, got '${ARG_VERSION}'")
    endif()

    add_library(${target} SHARED ${sources} SamplePluginInfo.h SamplePlugin.json.in)

    # configure_file substitutes @VAR@ from these function-scope variables
    set(SAMPLE_PLUGIN_TARGET ${target})
    string(REPLACE "\"" "" SAMPLE_PLUGIN_KEY_INTERFACE ${key})
    set(SAMPLE_PLUGIN_IMPLEMENTED_INTERFACES "${implemented}")
    set(json_dir ${CMAKE_CURRENT_BINARY_DIR}/${target})
    configure_file(SamplePlugin.json.in ${json_dir}/SamplePlugin.json @ONLY)
    target_include_directories(${target} PRIVATE ${json_dir})

    target_compile_definitions(${target} PRIVATE
            SAMPLE_PLUGIN_NAME="${ARG_NAME}"
            SAMPLE_PLUGIN_DESCRIPTION="${ARG_DESCRIPTION}"
            SAMPLE_PLUGIN_VERSION_MAJOR=${CMAKE_MATCH_1}
            SAMPLE_PLUGIN_VERSION_MINOR=${CMAKE_MATCH_2}
            SAMPLE_PLUGIN_VERSION_PATCH=${CMAKE_MATCH_3}
            SAMPLE_PLUGIN_LICENSE=${ARG_LICENSE})

    target_link_libraries(${target} PRIVATE Qt::Core Qt::Gui Qt::Widgets plugin_api)

    # PREFIX "" -> sample_report_alpha.dylib, matching the real plugins' naming
    set_target_properties(${target} PROPERTIES
            PREFIX ""
            LIBRARY_OUTPUT_DIRECTORY ${SAMPLE_PLUGIN_OUTPUT_DIR})

    set(SAMPLE_PLUGIN_TARGETS ${SAMPLE_PLUGIN_TARGETS} ${target} PARENT_SCOPE)
endfunction()

add_sample_plugin(sample_report_alpha KIND REPORT VERSION 1.0.0 LICENSE Valid
        NAME "Sample Report Alpha" DESCRIPTION "Sample report plugin with a valid license")
add_sample_plugin(sample_report_beta KIND REPORT VERSION 2.3.1 LICENSE Expired
        NAME "Sample Report Beta" DESCRIPTION "Sample report plugin with an expired license")
add_sample_plugin(sample_report_gamma KIND REPORT VERSION 0.9.12 LICENSE Unlicensed
        NAME "Sample Report Gamma" DESCRIPTION "Sample report plugin with no license activated")
add_sample_plugin(sample_script KIND SCRIPT VERSION 1.1.0 LICENSE Valid
        NAME "Sample Script" DESCRIPTION "Sample script plugin that lists the dataframe's columns")
add_sample_plugin(sample_widget KIND WIDGET VERSION 1.2.0 LICENSE Valid
        NAME "Sample Widget" DESCRIPTION "Sample widget plugin that creates a QLabel")
add_sample_plugin(sample_kernel_density KIND KDE VERSION 3.0.0 LICENSE Invalid
        NAME "Sample Kernel Density" DESCRIPTION "Sample kernel density plugin with an invalid license")
# KeyInterface names an interface the host doesn't know, so PluginLibrary::load() must skip it
add_sample_plugin(sample_unknown_interface KIND REPORT VERSION 1.0.0 LICENSE Valid
        KEY_INTERFACE "org.epistatic.UnknownInterface/${DTP_PLUGIN_VERSION}"
        NAME "Sample Unknown Interface" DESCRIPTION "Sample plugin whose key interface is not recognised")

add_custom_target(SamplePlugins DEPENDS ${SAMPLE_PLUGIN_TARGETS})
