enable_testing()

add_executable(test_dom test_dom.c)
target_link_libraries(test_dom PRIVATE eBrowser_engine)
add_test(NAME test_dom COMMAND test_dom)

add_executable(test_html_parser test_html_parser.c)
target_link_libraries(test_html_parser PRIVATE eBrowser_engine)
add_test(NAME test_html_parser COMMAND test_html_parser)

add_executable(test_css_parser test_css_parser.c)
target_link_libraries(test_css_parser PRIVATE eBrowser_engine)
add_test(NAME test_css_parser COMMAND test_css_parser)

add_executable(test_layout test_layout.c)
target_link_libraries(test_layout PRIVATE eBrowser_engine)
add_test(NAME test_layout COMMAND test_layout)

add_executable(test_layout_flex test_layout_flex.c)
target_link_libraries(test_layout_flex PRIVATE eBrowser_engine)
add_test(NAME test_layout_flex COMMAND test_layout_flex)

# The painter draws through LVGL, so its test needs the rendering backend.
if(TARGET eBrowser_render)
    add_executable(test_render test_render.c)
    target_link_libraries(test_render PRIVATE eBrowser_render)
    add_test(NAME test_render COMMAND test_render)
endif()

add_executable(test_url test_url.c)
target_link_libraries(test_url PRIVATE eBrowser_network)
add_test(NAME test_url COMMAND test_url)

# omnibox.c is built straight into the test: its library, eBrowser_browser,
# links LVGL and is only configured with eBrowser_BUILD_BROWSER.
add_executable(test_omnibox test_omnibox.c ${CMAKE_SOURCE_DIR}/src/browser/omnibox.c)
target_include_directories(test_omnibox PRIVATE ${CMAKE_SOURCE_DIR}/include)
add_test(NAME test_omnibox COMMAND test_omnibox)

add_executable(test_input test_input.c)
target_link_libraries(test_input PRIVATE eBrowser_input)
add_test(NAME test_input COMMAND test_input)

add_executable(test_platform test_platform.c)
target_link_libraries(test_platform PRIVATE eBrowser_platform)
add_test(NAME test_platform COMMAND test_platform)

# Drives the browser shell on a headless LVGL display. HOME points at the build
# folder so that the test does not read the user's bookmarks and settings.
if(TARGET eBrowser_browser)
    add_executable(test_browser_history test_browser_history.c)
    target_link_libraries(test_browser_history PRIVATE eBrowser_browser)
    add_test(NAME test_browser_history COMMAND test_browser_history)
    set_tests_properties(test_browser_history PROPERTIES
        ENVIRONMENT "HOME=${CMAKE_CURRENT_BINARY_DIR}")
endif()

# The settings file is found through HOME, which the test points at the build
# folder. Windows uses the user's real %APPDATA% folder instead, so the test is
# not built there.
if(TARGET eBrowser_browser AND NOT WIN32)
    set(settings_home ${CMAKE_CURRENT_BINARY_DIR}/settings_home)
    file(MAKE_DIRECTORY ${settings_home}/.config/eBrowser)
    add_executable(test_settings test_settings.c)
    target_compile_definitions(test_settings PRIVATE SETTINGS_HOME="${settings_home}")
    target_link_libraries(test_settings PRIVATE eBrowser_browser)
    add_test(NAME test_settings COMMAND test_settings)

    # Only these platforms create the profile folder.
    if(NOT eBrowser_PLATFORM_EOS AND NOT eBrowser_PLATFORM_WEB)
        set(profile_home ${CMAKE_CURRENT_BINARY_DIR}/profile_home)
        file(MAKE_DIRECTORY ${profile_home})
        add_executable(test_profile_folder test_profile_folder.c)
        target_compile_definitions(test_profile_folder PRIVATE PROFILE_HOME="${profile_home}")
        target_link_libraries(test_profile_folder PRIVATE eBrowser_browser)
        add_test(NAME test_profile_folder COMMAND test_profile_folder)
    endif()
endif()

add_executable(test_crypto test_crypto.c)
target_link_libraries(test_crypto PRIVATE eBrowser_security)
add_test(NAME test_crypto COMMAND test_crypto)

add_executable(test_tls test_tls.c)
target_link_libraries(test_tls PRIVATE eBrowser_security)
add_test(NAME test_tls COMMAND test_tls)

add_executable(test_security test_security.c)
target_link_libraries(test_security PRIVATE eBrowser_security)
add_test(NAME test_security COMMAND test_security)

add_executable(test_svg test_svg.c)
target_link_libraries(test_svg PRIVATE eBrowser_engine)
add_test(NAME test_svg COMMAND test_svg)

add_executable(test_modules test_modules.c)
target_link_libraries(test_modules PRIVATE eBrowser_engine eBrowser_network eBrowser_telemetry eBrowser_plugin eBrowser_security)
add_test(NAME test_modules COMMAND test_modules)

# --- New module tests ---

add_executable(test_memory_safety test_memory_safety.c)
target_link_libraries(test_memory_safety PRIVATE eb_memory_safety)
add_test(NAME test_memory_safety COMMAND test_memory_safety)

add_executable(test_sandbox test_sandbox.c)
target_link_libraries(test_sandbox PRIVATE eb_sandbox)
add_test(NAME test_sandbox COMMAND test_sandbox)

add_executable(test_firewall test_firewall.c)
target_link_libraries(test_firewall PRIVATE eb_firewall)
add_test(NAME test_firewall COMMAND test_firewall)

add_executable(test_anti_fingerprint test_anti_fingerprint.c)
target_link_libraries(test_anti_fingerprint PRIVATE eb_anti_fingerprint m)
add_test(NAME test_anti_fingerprint COMMAND test_anti_fingerprint)

add_executable(test_dns_query_count test_dns_query_count.c)
target_link_libraries(test_dns_query_count PRIVATE eb_dns_security)
add_test(NAME test_dns_query_count COMMAND test_dns_query_count)

add_executable(test_extension test_extension.c)
target_link_libraries(test_extension PRIVATE eb_extensions)
add_test(NAME test_extension COMMAND test_extension)

add_executable(test_privacy test_privacy.c)
target_link_libraries(test_privacy PRIVATE eb_privacy)
add_test(NAME test_privacy COMMAND test_privacy)

add_executable(test_privacy_invariants test_privacy_invariants.c)
target_link_libraries(test_privacy_invariants PRIVATE eb_privacy)
add_test(NAME test_privacy_invariants COMMAND test_privacy_invariants)

add_executable(test_tab_manager test_tab_manager.c)
target_link_libraries(test_tab_manager PRIVATE eb_ui)
add_test(NAME test_tab_manager COMMAND test_tab_manager)

add_executable(test_bookmark test_bookmark.c)
target_link_libraries(test_bookmark PRIVATE eb_ui)
add_test(NAME test_bookmark COMMAND test_bookmark)

add_executable(test_download test_download.c)
target_link_libraries(test_download PRIVATE eb_ui)
add_test(NAME test_download COMMAND test_download)

add_executable(test_perf_cache test_perf_cache.c)
target_link_libraries(test_perf_cache PRIVATE eb_perf)
add_test(NAME test_perf_cache COMMAND test_perf_cache)
# Both regressions this covers were a hang, not a wrong answer, so an
# unbounded test run would stall the suite rather than fail it.
set_tests_properties(test_perf_cache PROPERTIES TIMEOUT 30)

# --- Benchmark ---
add_executable(benchmark benchmark.c)
target_link_libraries(benchmark PRIVATE
    eBrowser_engine eBrowser_network eBrowser_security eBrowser_plugin eBrowser_telemetry
    eb_memory_safety eb_sandbox eb_firewall eb_anti_fingerprint eb_privacy
    eb_dns_security eb_extensions eb_perf eb_ui m)
target_include_directories(benchmark PRIVATE /include)

# --- HTTP/2 Server + Load Test ---
# http2_server.c is an epoll server, and epoll exists only on Linux. Built
# unconditionally, its sys/epoll.h include stopped every BUILD_TESTING=ON
# build on macOS before a single test could run. It is a demo, not a ctest
# test, so where there is no epoll it is skipped and said so.
include(CheckIncludeFile)
check_include_file(sys/epoll.h EB_HAVE_SYS_EPOLL_H)
if(EB_HAVE_SYS_EPOLL_H)
    add_executable(http2_server http2_server.c)
    target_link_libraries(http2_server PRIVATE
        eb_perf eb_memory_safety eb_firewall eb_anti_fingerprint
        eb_privacy eBrowser_security eb_extensions eb_ui pthread m)
    target_include_directories(http2_server PRIVATE /include)
else()
    message(STATUS "tests: http2_server not built (no sys/epoll.h on this platform)")
endif()

add_executable(load_test load_test.c)
target_link_libraries(load_test PRIVATE pthread)

add_executable(load_test_combined load_test_combined.c)
target_link_libraries(load_test_combined PRIVATE
    eb_perf eb_memory_safety eb_firewall eb_anti_fingerprint
    eb_privacy eBrowser_security eb_extensions eb_ui pthread m)
target_include_directories(load_test_combined PRIVATE /include)

# --- Performance Regression Test ---
add_executable(perf_regression perf_regression.c)
target_link_libraries(perf_regression PRIVATE
    eBrowser_engine eBrowser_network eBrowser_security
    eb_firewall eb_privacy eb_anti_fingerprint eb_extensions
    eb_memory_safety eb_ui m)
target_include_directories(perf_regression PRIVATE ${CMAKE_SOURCE_DIR}/include)
