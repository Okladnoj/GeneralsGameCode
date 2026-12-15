# The version info of the game executables, shared by the Zero Hour and Generals targets.
# The platform profile names the adapter of GenOnlineVersionInfo, the way the executable carries it:
#   VersionResource  - the file version resource of a PE executable;
#   InfoPlistSection - an Info.plist in the __TEXT,__info_plist section of a Mach-O executable;
#   Null             - no version info.
# The version is the release (YYYY.M.P). The commit is in the product string and in GitCommit.
# The values are read when CMake configures, so a new commit needs a configure to show up. The git index is a configure dependency.

find_package(Git QUIET)

function(_genonline_git_output out)
    set(_value "")
    if(GIT_FOUND)
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" ${ARGN}
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            RESULT_VARIABLE _exit_code
            OUTPUT_VARIABLE _output
            ERROR_QUIET
            OUTPUT_STRIP_TRAILING_WHITESPACE)
        if(_exit_code EQUAL 0)
            set(_value "${_output}")
        endif()
    endif()
    set(${out} "${_value}" PARENT_SCOPE)
endfunction()

# Escapes a value for an RC string.
function(_genonline_rc_string out value)
    string(REPLACE "\\" "\\\\" _escaped "${value}")
    string(REPLACE "\"" "\"\"" _escaped "${_escaped}")
    set(${out} "${_escaped}" PARENT_SCOPE)
endfunction()

# Escapes a value for a plist string.
function(_genonline_plist_string out value)
    string(REPLACE "&" "&amp;" _escaped "${value}")
    string(REPLACE "<" "&lt;" _escaped "${_escaped}")
    string(REPLACE ">" "&gt;" _escaped "${_escaped}")
    set(${out} "${_escaped}" PARENT_SCOPE)
endfunction()

# Sets the version values of the HEAD commit in the calling scope:
# _year, _month, _patch, _compat, _kind, _suffix, _product, _tag, _sha, _date and _status.
macro(_genonline_version_values)
    _genonline_git_output(_tag describe --tags --match "v[0-9]*" HEAD)
    _genonline_git_output(_sha rev-parse HEAD)
    _genonline_git_output(_short rev-parse --short HEAD)
    _genonline_git_output(_date show -s --format=%ci HEAD)
    _genonline_git_output(_status status --porcelain --untracked-files=no)

    # The same rule as GenOnlineRealtime::CompatibilityVersion: the release tag vYYYY.M.P, else the year and month of the commit.
    set(_year 0)
    set(_month 0)
    set(_patch 0)
    if(_tag MATCHES "^v([0-9][0-9][0-9][0-9])\\.([0-9]+)\\.([0-9]+)(-.*)?$" AND CMAKE_MATCH_2 GREATER_EQUAL 1 AND CMAKE_MATCH_2 LESS_EQUAL 12)
        set(_year ${CMAKE_MATCH_1})
        set(_month ${CMAKE_MATCH_2})
        set(_patch ${CMAKE_MATCH_3})
    elseif(_date MATCHES "^([0-9][0-9][0-9][0-9])-([0-9][0-9])")
        set(_year ${CMAKE_MATCH_1})
        math(EXPR _month "${CMAKE_MATCH_2}")
    endif()
    set(_compat "${_year}.${_month}.${_patch}")

    # The channel of the build, with the names of the environments: a tag of exactly vYYYY.M.P is live, vYYYY.M.P-rc.N is test, anything else is dev.
    set(_kind "dev")
    set(_suffix "-dev")
    if(_tag MATCHES "^v[0-9][0-9][0-9][0-9]\.[0-9]+\.[0-9]+$")
        set(_kind "live")
        set(_suffix "")
    elseif(_tag MATCHES "^v[0-9][0-9][0-9][0-9]\.[0-9]+\.[0-9]+-rc\.([0-9]+)$")
        set(_kind "test")
        set(_suffix "-rc.${CMAKE_MATCH_1}")
    endif()

    set(_product "${_compat}${_suffix}")
    if(NOT _short STREQUAL "")
        set(_product "${_compat}${_suffix}+${_short}")
    endif()
endmacro()

function(_genonline_version_info_Null target game description)
endfunction()

function(_genonline_version_info_VersionResource target game description)
    _genonline_version_values()

    set(_flags "0x0L")
    set(_flag_list "")
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        list(APPEND _flag_list "VS_FF_DEBUG")
    endif()
    if(NOT _kind STREQUAL "live")
        list(APPEND _flag_list "VS_FF_PRERELEASE")
    endif()
    set(_private_line "")
    if(NOT _status STREQUAL "")
        list(APPEND _flag_list "VS_FF_PRIVATEBUILD")
        set(_private_line "VALUE \"PrivateBuild\", \"Built from a working tree with uncommitted changes\\0\"")
    endif()
    if(_flag_list)
        list(JOIN _flag_list " | " _flags)
    endif()

    set(GENONLINE_FV_MAJOR ${_year})
    set(GENONLINE_FV_MINOR ${_month})
    set(GENONLINE_FV_PATCH ${_patch})
    set(GENONLINE_FILE_FLAGS "${_flags}")
    set(GENONLINE_PRIVATE_BUILD_LINE "${_private_line}")
    _genonline_rc_string(GENONLINE_DESCRIPTION "${description}")
    _genonline_rc_string(GENONLINE_FILE_VERSION "${_product}")
    _genonline_rc_string(GENONLINE_PRODUCT_VERSION "${_product}")
    _genonline_rc_string(GENONLINE_INTERNAL_NAME "genonline_${game}")
    _genonline_rc_string(GENONLINE_ORIGINAL_NAME "genonline_${game}.exe")
    _genonline_rc_string(GENONLINE_COMPAT "${_compat}")
    _genonline_rc_string(GENONLINE_CHANNEL "${_kind}")
    _genonline_rc_string(GENONLINE_TAG "${_tag}")
    _genonline_rc_string(GENONLINE_SHA "${_sha}")
    _genonline_rc_string(GENONLINE_DATE "${_date}")
    _genonline_rc_string(GENONLINE_BASELINE_PACK "genonline_${game}@${_compat}.gpk")

    set(_out "${CMAKE_CURRENT_BINARY_DIR}/genonline_version.rc")
    configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/Version.rc.in" "${_out}" @ONLY)
    target_sources(${target} PRIVATE "${_out}")

    # RTS.RC includes the FileInfo.rc of cmake/fileinfo.cmake, and a binary holds only one version resource.
    # An empty FileInfo.rc ahead of that one on the resource include path leaves this resource as the only one.
    set(_shadow "${CMAKE_CURRENT_BINARY_DIR}/genonline_fileinfo")
    file(CONFIGURE OUTPUT "${_shadow}/FileInfo.rc" CONTENT "// The version resource is genonline_version.rc.\n" @ONLY)
    target_include_directories(${target} BEFORE PRIVATE "$<$<COMPILE_LANGUAGE:RC>:${_shadow}>")
endfunction()

function(_genonline_version_info_InfoPlistSection target game description)
    _genonline_version_values()

    _genonline_plist_string(GENONLINE_DESCRIPTION "${description}")
    _genonline_plist_string(GENONLINE_EXECUTABLE_NAME "genonline_${game}")
    _genonline_plist_string(GENONLINE_PRODUCT_VERSION "${_product}")
    _genonline_plist_string(GENONLINE_COMPAT "${_compat}")
    _genonline_plist_string(GENONLINE_CHANNEL "${_kind}")
    _genonline_plist_string(GENONLINE_TAG "${_tag}")
    _genonline_plist_string(GENONLINE_SHA "${_sha}")
    _genonline_plist_string(GENONLINE_DATE "${_date}")
    _genonline_plist_string(GENONLINE_BASELINE_PACK "genonline_${game}@${_compat}.gpk")

    set(_out "${CMAKE_CURRENT_BINARY_DIR}/genonline_version.plist")
    configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/Version.plist.in" "${_out}" @ONLY)
    target_link_options(${target} PRIVATE "LINKER:-sectcreate,__TEXT,__info_plist,${_out}")
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${_out}")
endfunction()

# game is zerohour or generals, description is the FileDescription string.
function(genonline_version_info target game description)
    genonline_platform_adapter(GenOnlineVersionInfo _adapter)
    if(NOT COMMAND _genonline_version_info_${_adapter})
        message(FATAL_ERROR "The ${GENONLINE_PLATFORM} profile names the adapter ${_adapter} for GenOnlineVersionInfo, which has the adapters: VersionResource, InfoPlistSection, Null.")
    endif()

    message(STATUS "Generals Online platform ${GENONLINE_PLATFORM}: GenOnlineVersionInfo=${_adapter}")
    cmake_language(CALL _genonline_version_info_${_adapter} ${target} ${game} "${description}")
    if(_adapter STREQUAL "Null")
        return()
    endif()

    # A new commit changes the git index, so CMake configures again and the version info follows.
    _genonline_git_output(_index_path rev-parse --git-path index)
    if(NOT _index_path STREQUAL "")
        get_filename_component(_index_path "${_index_path}" ABSOLUTE BASE_DIR "${CMAKE_SOURCE_DIR}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_index_path}")
    endif()
endfunction()
