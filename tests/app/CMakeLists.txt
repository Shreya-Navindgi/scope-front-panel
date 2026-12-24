function(scope_add_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE scope_core Qt6::Test)
    if(SCOPE_TSAN)
        # ThreadSanitizer cannot start here with address randomisation on.
        add_test(NAME ${name} COMMAND setarch -R $<TARGET_FILE:${name}>)
    else()
        add_test(NAME ${name} COMMAND ${name})
    endif()
    # The longer history helps ThreadSanitizer report a race with an older
    # access. Without it, such races are silently ignored.
    set_tests_properties(${name} PROPERTIES
        TIMEOUT 60
        ENVIRONMENT "TSAN_OPTIONS=history_size=7 suppressions='${CMAKE_CURRENT_SOURCE_DIR}/tsan.supp'")
endfunction()

scope_add_test(tst_ringbuffer)
scope_add_test(tst_latestvalue)
scope_add_test(tst_stagetimer)

# Qt itself is not built with ThreadSanitizer, so tests that synchronise
# through Qt could report false races. Only the lock-free types run there.
if(NOT SCOPE_TSAN)
    scope_add_test(tst_generator)
    scope_add_test(tst_trigger)
    scope_add_test(tst_acquisition)
    scope_add_test(tst_decimator)
    scope_add_test(tst_measurements)
    scope_add_test(tst_settings)
    scope_add_test(tst_options)
    scope_add_test(tst_logger)
    target_link_libraries(tst_logger PRIVATE Qt6::Qml)
    scope_add_test(tst_stats)
    scope_add_test(tst_soak)
    scope_add_test(tst_leak)
    scope_add_test(tst_waveform)
    target_link_libraries(tst_waveform PRIVATE scope_ui)
    scope_add_test(tst_frontpanel)
    target_link_libraries(tst_frontpanel PRIVATE scope_ui scope_uiplugin)
    scope_add_test(tst_signalpath)
    # These run in real time, so keep other tests from competing with them.
    set_tests_properties(tst_signalpath tst_frontpanel PROPERTIES RUN_SERIAL TRUE)
endif()
