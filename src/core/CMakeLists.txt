ka_target(current_target LIBRARY)

target_sources(${current_target}
    PUBLIC
    FILE_SET HEADERS
    BASE_DIRS include
    FILES
        include/ka/tilepack/core/geometry.hpp
        include/ka/tilepack/core/grid.hpp
        include/ka/tilepack/core/make_grid.hpp
        include/ka/tilepack/core/wkb.hpp
        include/ka/tilepack/core/MPMCBoundedQueue.hpp
        include/ka/tilepack/core/TaskPool.hpp
    PRIVATE
        src/make_grid.cpp
        src/wkb.cpp
)

find_package(ka_common CONFIG REQUIRED)
find_package(ka_tilecut COMPONENTS exact generate_grid tilecut CONFIG REQUIRED)

set(generated_dir ${CMAKE_CURRENT_BINARY_DIR}/include)
set(generated_file ${generated_dir}/ka/tilepack/core/generated/grid_parameters.hpp)

set(GRID_PARAMETERS_ARRAY "")
foreach(BITS_PER_WORLD RANGE 32)
    execute_process(
        COMMAND ka_generate_grid
            --world-cells=0x1p${BITS_PER_WORLD}
            --world-size=inexact:40075016.68
            --min-world-coordinate=inexact:0.005
            --max-world-coordinate=0x1p25
        OUTPUT_VARIABLE GRID_PARAMETERS
        COMMAND_ERROR_IS_FATAL ANY)
    string(CONCAT GRID_PARAMETERS_ARRAY "${GRID_PARAMETERS_ARRAY}${GRID_PARAMETERS}")
endforeach()
configure_file(grid_parameters.hpp.in ${generated_file})
target_sources(${current_target}
    PRIVATE
    FILE_SET generated_headers
    TYPE HEADERS
    BASE_DIRS ${generated_dir}
    FILES
        ${generated_file}
)

target_link_libraries(${current_target}
    PUBLIC
        ka::common
        ka::exact
        ka::geometry_types
        ka::tilecut
)

if (BUILD_TESTING)

    ka_gtest_target(${current_target}_test
        SOURCES
            test/test_geometry.cpp
    )
    target_link_libraries(${current_target}_test
        PRIVATE
            ${current_target}
            ka::common
            ka::geometry_types
    )
endif()
