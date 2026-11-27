cmake_minimum_required(VERSION 3.10)
project(ERL_HUB VERSION 1.0.0 LANGUAGES CXX)

set(ERL_CXX_STANDARD "17" CACHE STRING "C++ standard to build with (11, 14, or 17)")
set_property(CACHE ERL_CXX_STANDARD PROPERTY STRINGS 11 14 17)

if(NOT ERL_CXX_STANDARD MATCHES "^(11|14|17)$")
    message(FATAL_ERROR "ERL_CXX_STANDARD must be 11, 14, or 17 (got '${ERL_CXX_STANDARD}')")
endif()

option(ERL_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

set(CMAKE_CXX_STANDARD ${ERL_CXX_STANDARD})
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(ERL_WARNING_FLAGS -Wall -Wextra -Wpedantic -Werror)
set(ERL_SANITIZER_COMPILE_FLAGS "")
set(ERL_SANITIZER_LINK_FLAGS "")

if(ERL_ENABLE_SANITIZERS OR CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(ERL_SANITIZER_COMPILE_FLAGS -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined)
    set(ERL_SANITIZER_LINK_FLAGS -fsanitize=address,undefined)
endif()

set(ERL_CORE_SOURCES
    src/core/Types.cpp
    src/core/IncidentCommander.cpp
    src/exceptions/ReliefExceptions.cpp
    src/inventory/ReliefCargo.cpp
    src/inventory/DistributionDepot.cpp
    src/inventory/SupplyAllocator.cpp
    src/logistics/TransportVehicle.cpp
    src/logistics/Corridor.cpp
    src/logistics/components/GPSBeacon.cpp
    src/logistics/components/EmergencyLifeSupportUnit.cpp
    src/logistics/vehicles/ReliefVehicle.cpp
    src/logistics/vehicles/AerialTransport.cpp
    src/logistics/vehicles/GroundConvoy.cpp
    src/logistics/vehicles/AmphibiousCraft.cpp
    src/logistics/vehicles/AmphibiousMedicalUnit.cpp
    src/logistics/DispatchCoordinator.cpp
    src/dispatch/DispatchRequest.cpp
    src/dispatch/Functors.cpp
    src/persistence/BinaryRecords.cpp
    src/persistence/AuditStore.cpp
    src/io/Manipulators.cpp
)

add_library(erl_core STATIC ${ERL_CORE_SOURCES})
target_include_directories(erl_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_options(erl_core PRIVATE ${ERL_WARNING_FLAGS} ${ERL_SANITIZER_COMPILE_FLAGS})
target_link_libraries(erl_core PUBLIC ${ERL_SANITIZER_LINK_FLAGS})

add_executable(erl_hub apps/erl_hub_main.cpp)
target_link_libraries(erl_hub PRIVATE erl_core ${ERL_SANITIZER_LINK_FLAGS})
target_compile_options(erl_hub PRIVATE ${ERL_WARNING_FLAGS} ${ERL_SANITIZER_COMPILE_FLAGS})

enable_testing()

function(erl_add_unit_test target_name source_file)
    add_executable(${target_name} ${source_file})
    target_link_libraries(${target_name} PRIVATE erl_core ${ERL_SANITIZER_LINK_FLAGS})
    target_compile_options(${target_name} PRIVATE ${ERL_WARNING_FLAGS} ${ERL_SANITIZER_COMPILE_FLAGS})
    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

erl_add_unit_test(test_unit1_core tests/test_unit1_core.cpp)
erl_add_unit_test(test_unit2_memory_operators tests/test_unit2_memory_operators.cpp)
erl_add_unit_test(test_unit3_polymorphism tests/test_unit3_polymorphism.cpp)
erl_add_unit_test(test_unit4_streams_stl tests/test_unit4_streams_stl.cpp)
