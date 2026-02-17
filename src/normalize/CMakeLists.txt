ka_target(current_target EXECUTABLE)

target_sources(${current_target}
    PRIVATE
        src/main.cpp
        src/normalize.cpp
        src/normalize.hpp
        src/SnapPolygons.cpp
        src/SnapPolygons.hpp
)

find_package(ka_common CONFIG REQUIRED)
find_package(ka_tilecut COMPONENTS geometry_types CONFIG REQUIRED)

find_package(Boost COMPONENTS program_options REQUIRED)
find_package(fmt CONFIG REQUIRED)
find_package(magic_enum CONFIG REQUIRED)
find_package(Microsoft.GSL CONFIG REQUIRED)
find_package(SQLite3 CONFIG REQUIRED)

find_package(Tracy CONFIG REQUIRED)

target_link_libraries(${current_target}
    PUBLIC
        Tracy::TracyClient

        Boost::program_options
        fmt::fmt
        magic_enum::magic_enum
        Microsoft.GSL::GSL
        SQLite::SQLite3

        ka::common
        ka::geometry_types
        ka::tilecut

        ka::core
)
