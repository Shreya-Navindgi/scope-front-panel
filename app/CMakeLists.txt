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
    src/common/RecordView.h
    src/common/Results.h
    src/common/Settings.h
    src/processing/Decimator.cpp
    src/processing/Decimator.h
    src/processing/Measurements.cpp
    src/processing/Measurements.h
    src/processing/RecordProcessor.cpp
    src/processing/RecordProcessor.h
)
target_include_directories(scope_core PUBLIC src)
target_link_libraries(scope_core PUBLIC Qt6::Core)
