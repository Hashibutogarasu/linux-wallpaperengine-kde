add_library(lwe-audio-fade STATIC
    AudioFilter.h
    FadeFilter.cpp
    FadeFilter.h
    LoopCrossfade.cpp
    LoopCrossfade.h
    VolumeRamp.cpp
    VolumeRamp.h
)

target_include_directories(lwe-audio-fade PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_compile_features(lwe-audio-fade PUBLIC cxx_std_20)
set_target_properties(lwe-audio-fade PROPERTIES POSITION_INDEPENDENT_CODE ON)
