cmake_minimum_required(VERSION 3.27)
option(WXMEDIT_STATIC_RUNTIME "Link the MSVC C and C++ runtime statically" OFF)
option(WXMEDIT_STATIC_LIBRARIES "Link wxWidgets, ICU, and cURL statically" OFF)
if(WXMEDIT_STATIC_RUNTIME)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
if(WXMEDIT_STATIC_LIBRARIES)
    set(wxWidgets_USE_STATIC ON)
    set(CURL_USE_STATIC_LIBS ON)
endif()
project(wxmedit VERSION 3.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(CTest)
option(WXMEDIT_BUILD_EDITOR "Build the graphical editor" ON)

find_path(BOOST_INCLUDE_DIR boost/config.hpp REQUIRED)
find_package(ICU 50 REQUIRED COMPONENTS uc i18n data)

set(encoding_sources
    src/xm/encoding/cp20932.cpp
    src/xm/encoding/doublebyte.cpp
    src/xm/encoding/encoding.cpp
    src/xm/encoding/gb18030.cpp
    src/xm/encoding/multibyte.cpp
    src/xm/encoding/singlebyte.cpp
    src/xm/encoding/unicode.cpp
    src/xm/encdet.cpp
    src/xm/mad_encdet.cpp
    src/xm/uutils.cpp)
add_library(wxmedit_encoding STATIC ${encoding_sources})
target_include_directories(wxmedit_encoding PUBLIC ${BOOST_INCLUDE_DIR})
target_link_libraries(wxmedit_encoding PUBLIC ICU::uc ICU::i18n ICU::data)
if(WXMEDIT_STATIC_LIBRARIES)
    target_compile_definitions(wxmedit_encoding PUBLIC U_STATIC_IMPLEMENTATION)
endif()
if(MSVC)
    target_compile_definitions(wxmedit_encoding PUBLIC _CRT_SECURE_NO_WARNINGS _SCL_SECURE_NO_WARNINGS)
endif()

if(WXMEDIT_BUILD_EDITOR)
    find_package(CURL REQUIRED)
    find_package(wxWidgets 3.2 CONFIG REQUIRED COMPONENTS core base aui)

    set(app_sources
        src/dialog/wxm_conv_enc_dialog.cpp
        src/dialog/wxm_enumeration_dialog.cpp
        src/dialog/wxm_find_in_files_dialog.cpp
        src/dialog/wxm_highlighting_dialog.cpp
        src/dialog/wxm_purge_histories_dialog.cpp
        src/dialog/wxm_search_replace_dialog.cpp
        src/dialog/wxm_sort_dialog.cpp
        src/dialog/wxm_word_count_dialog.cpp
        src/dialog/wxmedit_about_dialog.cpp
        src/dialog/wxmedit_options_dialog.cpp
        src/mad_utils.cpp
        src/wxm/case_conv.cpp
        src/wxm/edit/inframe.cpp
        src/wxm/edit/simple.cpp
        src/wxm/edit/single_line.cpp
        src/wxm/recent_list.cpp
        src/wxm/searcher.cpp
        src/wxm/status_bar.cpp
        src/wxm/update.cpp
        src/wxm/utils.cpp
        src/wxm/wx_icu.cpp
        src/wxm_printout.cpp
        src/wxmedit/caret_new.cpp
        src/wxmedit/clipbrd_gtk.cpp
        src/wxmedit/trad_simp.cpp
        src/wxmedit/wxm_lines.cpp
        src/wxmedit/wxm_syntax.cpp
        src/wxmedit/wxm_undo.cpp
        src/wxmedit/wxmedit.cpp
        src/wxmedit/wxmedit_advanced.cpp
        src/wxmedit/wxmedit_basic.cpp
        src/wxmedit/wxmedit_command.cpp
        src/wxmedit/wxmedit_gtk.cpp
        src/wxmedit_app.cpp
        src/wxmedit_frame.cpp
        src/xm/remote.cpp
        src/xm/ublock.cpp
        src/xm/ublock_des.cpp
    )
    if(WIN32)
        enable_language(RC)
        list(REMOVE_ITEM app_sources
            src/wxmedit/caret_new.cpp
            src/wxmedit/clipbrd_gtk.cpp
            src/wxmedit/wxmedit_gtk.cpp)
        list(APPEND app_sources src/dialog/wxm_file_association_dialog.cpp src/wxmedit_app.rc)
    endif()
    add_executable(wxmedit WIN32 ${app_sources})
    target_link_libraries(wxmedit PRIVATE wxmedit_encoding wxWidgets::wxWidgets CURL::libcurl)
    if(WIN32)
        target_link_libraries(wxmedit PRIVATE imm32)
        if(CMAKE_GENERATOR_PLATFORM MATCHES "^[Aa][Rr][Mm]64$")
            set(WXMEDIT_MANIFEST_ARCH arm64)
        elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(WXMEDIT_MANIFEST_ARCH amd64)
        else()
            set(WXMEDIT_MANIFEST_ARCH x86)
        endif()
        configure_file(src/wxmedit.manifest.in wxmedit.manifest @ONLY)
        target_include_directories(wxmedit PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
        target_compile_definitions(wxmedit PRIVATE wxUSE_NO_MANIFEST=1 WXMEDIT_CUSTOM_MANIFEST=1)
        if(MSVC)
            target_link_options(wxmedit PRIVATE /MANIFEST:NO)
        endif()
    endif()
    target_include_directories(wxmedit PRIVATE src)
    if(MSVC)
        target_compile_options(wxmedit PRIVATE /utf-8 /bigobj /MP)
    endif()

    add_custom_command(TARGET wxmedit POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/syntax" "$<TARGET_FILE_DIR:wxmedit>/syntax"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/README.txt" "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
            "$<TARGET_FILE_DIR:wxmedit>"
        VERBATIM)
    file(GLOB catalogs "${CMAKE_CURRENT_SOURCE_DIR}/po/*.gmo")
    foreach(catalog IN LISTS catalogs)
        get_filename_component(language "${catalog}" NAME_WE)
        set(locale_dir "$<TARGET_FILE_DIR:wxmedit>/locale/${language}/LC_MESSAGES")
        add_custom_command(TARGET wxmedit POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${locale_dir}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${catalog}" "${locale_dir}/wxmedit.mo"
            VERBATIM)
    endforeach()
endif()

if(BUILD_TESTING)
    file(GLOB test_sources CONFIGURE_DEPENDS test/encoding/*.cpp test/encdet/*.cpp)
    add_executable(wxmedit_test test/test.cpp ${test_sources})
    target_link_libraries(wxmedit_test PRIVATE wxmedit_encoding)
    if(MSVC)
        # Optimizing the large generated mapping tables is very expensive and
        # adds no value to these correctness tests; the encoding library keeps
        # the optimization level selected by the build configuration.
        target_compile_options(wxmedit_test PRIVATE /bigobj /MP /Od)
    endif()
    add_test(NAME wxmedit_test COMMAND wxmedit_test --report_level=short)
    if(WIN32 AND WXMEDIT_BUILD_EDITOR)
        add_executable(wxmedit_dpi_test test/dpi/test_fonts.cpp src/wxmedit_app.rc)
        target_link_libraries(wxmedit_dpi_test PRIVATE wxWidgets::wxWidgets)
        target_include_directories(wxmedit_dpi_test PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}")
        target_compile_definitions(wxmedit_dpi_test PRIVATE wxUSE_NO_MANIFEST=1 WXMEDIT_CUSTOM_MANIFEST=1)
        if(MSVC)
            target_link_options(wxmedit_dpi_test PRIVATE /MANIFEST:NO)
        endif()
        add_test(NAME wxmedit_dpi_test COMMAND wxmedit_dpi_test)
    endif()
endif()
