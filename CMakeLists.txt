cmake_minimum_required(VERSION 3.20)

project(
    SmartEquipmentManager
    VERSION 1.0.0
    DESCRIPTION "A modern C++20 equipment lifecycle manager demonstrating OOP principles"
    LANGUAGES CXX
)

option(SEM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

add_library(smart_equipment
    src/csv_equipment_repository.cpp
    src/date.cpp
    src/equipment.cpp
    src/equipment_manager.cpp
    src/maintenance_record.cpp
    src/power_tool.cpp
    src/sensor.cpp
    src/status.cpp
    src/vehicle.cpp
)

target_include_directories(smart_equipment PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(smart_equipment PUBLIC cxx_std_20)
set_target_properties(smart_equipment PROPERTIES CXX_EXTENSIONS OFF)

function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        if(SEM_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        if(SEM_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()

enable_project_warnings(smart_equipment)

add_executable(sem src/main.cpp)
target_link_libraries(sem PRIVATE smart_equipment)
enable_project_warnings(sem)

include(CTest)
if(BUILD_TESTING)
    add_executable(sem_tests tests/test_main.cpp)
    target_link_libraries(sem_tests PRIVATE smart_equipment)
    enable_project_warnings(sem_tests)
    add_test(NAME sem_tests COMMAND sem_tests)
endif()

include(GNUInstallDirs)
install(TARGETS sem RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
