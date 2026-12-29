add_library(eb_privacy privacy.c tracker_blocker.c
    ../security/anti_fingerprint/anti_fingerprint.c)
target_include_directories(eb_privacy PUBLIC ${CMAKE_SOURCE_DIR}/include)
if(UNIX)
    target_link_libraries(eb_privacy PUBLIC m)     # trunc() in anti_fingerprint.c
endif()
