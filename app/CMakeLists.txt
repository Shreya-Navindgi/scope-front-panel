add_library(scope_core STATIC
    src/acquisition/Acquisition.cpp
    src/acquisition/Acquisition.h
    src/acquisition/ChannelBuffers.h
    src/acquisition/EdgeTrigger.h
    src/acquisition/RingBuffer.h
    src/acquisition/SignalGenerator.cpp
    src/acquisition/SignalGenerator.h
    src/acquisition/SignalPath.cpp
    src/acquisition/SignalPath.h
    src/common/Constants.h
    src/common/LatestValue.h
    src/common/LeakInjector.cpp
    src/common/LeakInjector.h
    src/common/Log.h
    src/common/Logger.cpp
    src/common/Logger.h
    src/common/NonBlockingWriter.cpp
    src/common/NonBlockingWriter.h
    src/common/Options.cpp
    src/common/Options.h
    src/common/PerformanceLog.cpp
    src/common/PerformanceLog.h
    src/common/ProcessMemory.cpp
    src/common/ProcessMemory.h
    src/common/RecordView.h
    src/common/Results.h
    src/common/Settings.h
    src/common/StageTimer.h
    src/common/StatsPublisher.cpp
    src/common/StatsPublisher.h
    src/control/ChannelSettings.cpp
    src/control/ChannelSettings.h
    src/control/Format.cpp
    src/control/Format.h
    src/control/SettingsLog.cpp
    src/control/SettingsLog.h
    src/control/SettingsModel.cpp
    src/control/SettingsModel.h
    src/control/SoakDriver.cpp
    src/control/SoakDriver.h
    src/control/Steps.h
    src/processing/Decimator.cpp
    src/processing/Decimator.h
    src/processing/Measurements.cpp
    src/processing/Measurements.h
    src/processing/RecordProcessor.cpp
    src/processing/RecordProcessor.h
    src/view/FrameCounter.h
)
target_include_directories(scope_core PUBLIC src)
target_link_libraries(scope_core PUBLIC Qt6::Core)

# The ThreadSanitizer build covers the lock-free code only and needs no display.
if(SCOPE_TSAN)
    return()
endif()

qt_policy(SET QTP0001 NEW) # modules are found under the resource path /qt/qml
qt_policy(SET QTP0004 NEW)

# Lets the QML module see the settings classes.
qt_extract_metatypes(scope_core)

# The screen, as a library so that a test can load it.
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_library(scope_ui STATIC)
qt_add_qml_module(scope_ui
    URI ScopePanel
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/ScopePanel
    QML_FILES
        qml/ChannelPopup.qml
        qml/ChannelReadout.qml
        qml/ChoiceRow.qml
        qml/Main.qml
        qml/PanelButton.qml
        qml/PanelPopup.qml
        qml/Stepper.qml
        qml/Theme.qml
        qml/TriggerPopup.qml
    SOURCES
        src/view/FrontPanel.cpp
        src/view/FrontPanel.h
        src/view/Readouts.cpp
        src/view/Readouts.h
        src/view/SettingsTypes.h
        src/view/WaveformGeometry.cpp
        src/view/WaveformGeometry.h
        src/view/WaveformItem.cpp
        src/view/WaveformItem.h
)
target_include_directories(scope_ui PUBLIC src src/view)
target_link_libraries(scope_ui PUBLIC scope_core Qt6::Quick)

qt_add_executable(scope-panel src/main.cpp)
target_compile_definitions(scope-panel PRIVATE SCOPE_VERSION="${PROJECT_VERSION}")
target_link_libraries(scope-panel PRIVATE scope_ui scope_uiplugin)
