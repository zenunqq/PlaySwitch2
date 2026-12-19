cmake_minimum_required(VERSION 3.20)
project(PlaySwitch2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(PLAYSWITCH2_BUILD_TESTS "Build native tests" ON)

add_library(PlaySwitch2Core STATIC
    src/Native/Core/GameLibrary.cpp
    src/Native/Core/ButtonMapping.cpp
    src/Native/Core/CacheTrimmer.cpp
    src/Native/Core/ContentVersion.cpp
    src/Native/Core/CoreConfig.cpp
    src/Native/Core/EmulatorSession.cpp
    src/Native/Core/ModCatalog.cpp
    src/Native/Core/SaveManager.cpp
    src/Native/Core/StorageLayout.cpp
)
target_include_directories(PlaySwitch2Core PUBLIC src/Native/Include)

add_library(PlaySwitch2Native SHARED src/Native/Core/NativeApi.cpp)
target_link_libraries(PlaySwitch2Native PRIVATE PlaySwitch2Core)

foreach(target PlaySwitch2Core PlaySwitch2Native)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

set_target_properties(PlaySwitch2Native PROPERTIES
    OUTPUT_NAME playswitch2native
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Output
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Output
)

if(PLAYSWITCH2_BUILD_TESTS)
    enable_testing()
    add_executable(PlaySwitch2NativeTests Tests/Native/NativeTests.cpp)
    target_link_libraries(PlaySwitch2NativeTests PRIVATE PlaySwitch2Core PlaySwitch2Native)
    set_target_properties(PlaySwitch2NativeTests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Output
    )
    add_test(NAME NativeTests COMMAND PlaySwitch2NativeTests)
endif()
