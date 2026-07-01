cmake_minimum_required(VERSION 3.21)

project(DenoiseRfSignalApp
    VERSION 0.1.0
    LANGUAGES C CXX
)

include(FetchContent)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Multimedia)

qt_standard_project_setup()

option(DENOISE_ENABLE_RNNOISE "Build with RNNoise speech denoising support" ON)

if(DENOISE_ENABLE_RNNOISE)
    FetchContent_Declare(rnnoise_source
        GIT_REPOSITORY https://github.com/xiph/rnnoise.git
        GIT_TAG 904a876dce1f9ab8860c0a5000ed151f9f6eef58
        GIT_SHALLOW TRUE
    )
    FetchContent_Declare(rnnoise_model
        URL https://media.xiph.org/rnnoise/models/rnnoise_data-0b50c45.tar.gz
        URL_HASH SHA256=4ac81c5c0884ec4bd5907026aaae16209b7b76cd9d7f71af582094a2f98f4b43
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )

    FetchContent_MakeAvailable(rnnoise_source rnnoise_model)

    add_library(rnnoise STATIC
        ${rnnoise_source_SOURCE_DIR}/src/celt_lpc.c
        ${rnnoise_source_SOURCE_DIR}/src/denoise.c
        ${rnnoise_source_SOURCE_DIR}/src/kiss_fft.c
        ${rnnoise_source_SOURCE_DIR}/src/nnet.c
        ${rnnoise_source_SOURCE_DIR}/src/nnet_default.c
        ${rnnoise_source_SOURCE_DIR}/src/parse_lpcnet_weights.c
        ${rnnoise_source_SOURCE_DIR}/src/pitch.c
        ${rnnoise_source_SOURCE_DIR}/src/rnn.c
        ${rnnoise_source_SOURCE_DIR}/src/rnnoise_tables.c
        ${rnnoise_model_SOURCE_DIR}/src/rnnoise_data.c
    )
    set_target_properties(rnnoise PROPERTIES
        AUTOGEN_TARGET_DEPENDS ""
        AUTOMOC OFF
        AUTORCC OFF
        AUTOUIC OFF
    )
    target_include_directories(rnnoise
        PUBLIC
            ${rnnoise_source_SOURCE_DIR}/include
        PRIVATE
            ${rnnoise_source_SOURCE_DIR}/src
            ${rnnoise_model_SOURCE_DIR}/src
    )
    target_compile_definitions(rnnoise PRIVATE RNNOISE_BUILD=1)

    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(rnnoise PRIVATE -Wno-cpp)
    endif()

    if(NOT MSVC)
        target_link_libraries(rnnoise PUBLIC m)
    endif()
endif()

qt_add_executable(DenoiseRfSignalApp
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/audio/AudioController.cpp
    src/audio/AudioController.h
    src/denoise/BypassNoiseReducer.h
    src/denoise/INoiseReducer.h
    src/denoise/NoiseReducerFactory.cpp
    src/denoise/NoiseReducerFactory.h
)

target_link_libraries(DenoiseRfSignalApp
    PRIVATE
        Qt6::Widgets
        Qt6::Multimedia
)

if(DENOISE_ENABLE_RNNOISE)
    target_sources(DenoiseRfSignalApp
        PRIVATE
            src/denoise/RnNoiseReducer.cpp
            src/denoise/RnNoiseReducer.h
    )
    target_compile_definitions(DenoiseRfSignalApp PRIVATE DENOISE_HAVE_RNNOISE=1)
    target_link_libraries(DenoiseRfSignalApp PRIVATE rnnoise)
endif()

if(WIN32)
    set_target_properties(DenoiseRfSignalApp PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

if(APPLE)
    set_target_properties(DenoiseRfSignalApp PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/MacOSXBundleInfo.plist.in"
    )
endif()
