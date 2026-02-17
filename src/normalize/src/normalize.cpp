#include "normalize.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <optional>
#include <span>
#include <utility>

#include <fmt/format.h>

#include <gsl/util>

#include <magic_enum/magic_enum.hpp>

#include <sqlite3.h>

#include <ka/common/cast.hpp>
#include <ka/common/fixed.hpp>
#include <ka/common/log.hpp>
#include <ka/geometry_types/Vec2.hpp>
#include <ka/tilecut/polygon_orientation.hpp>
#include <ka/tilepack/core/TaskPool.hpp>
#include <ka/tilepack/core/geometry.hpp>
#include <ka/tilepack/core/grid.hpp>
#include <ka/tilepack/core/make_grid.hpp>
#include <ka/tilepack/core/wkb.hpp>

#include <tracy/Tracy.hpp>

#include "SnapPolygons.hpp"

namespace ka
{

namespace
{

constexpr auto select_multi_polygon_geometries = R"(
    SELECT ogc_fid, GEOMETRY
    FROM multipolygons
)";

// void exec_sql(sqlite3 * db, char const * const sql)
// {
//     char * errmsg;
//     if (sqlite3_exec(db, sql, nullptr, nullptr, &errmsg) != SQLITE_OK)
//     {
//         log_error(fmt::format("Statement execution failed:\n{}", sql));
//         log_error(fmt::format("Error: {}", errmsg));
//         throw std::runtime_error { errmsg };
//     }
// }

} // namespace

// class Processor final
// {
// public:
//     s64 process_batch(const MultiPolygonBuffers<Vec2f64> & multi_polygons)
//     {
//         ZoneScoped;

//         s64 ccw_vs_cw = 0;
//         for (const auto multi_polygon : multi_polygons.objects())
//         {
//             for (const auto polygon : multi_polygon.polygons)
//             {
//                 bool outer_ring = true;
//                 for (const auto ring : polygon.rings)
//                 {
//                     clean_ring.clear();
//                     std::ranges::unique_copy(ring.vertices, std::back_inserter(clean_ring));

//                     // TODO: Skip degenerate geometries.

//                     const auto orientation = contour_orientation(clean_ring);
//                     if (outer_ring == (orientation == PolygonOrientation::CounterClockwise))
//                     {
//                         ccw_vs_cw++;
//                     }
//                     else
//                     {
//                         ccw_vs_cw--;
//                     }
//                     outer_ring = false;
//                 }
//             }
//         }
//         return ccw_vs_cw;
//     }

// private:
//     std::vector<Vec2f64> clean_ring;
// };

class Batch final
{
public:
    struct Info final
    {
        bool last_batch;
        size_t objects_count;
    };

public:
    [[nodiscard]] Info init(sqlite3_stmt * select, const size_t batch_size, const LevelGrid grid)
    {
        grid_ = grid;
        output_size_ = 0;
        return read(select, batch_size);
    }

    void process()
    {
        ZoneScoped;

        convert_geometry(std::move(points), ring_sizes, polygon_sizes, multi_polygon_sizes, multi_polygons);

        AR_ASSERT(grid_.has_value());
        const auto snapped = snap_polygons.snap(*grid_, multi_polygons.objects());

        compute_output_size(snapped);

        reset();
    }

    [[nodiscard]] std::size_t output_size() const noexcept
    {
        return output_size_;
    }

private:
    [[nodiscard]] Info read(sqlite3_stmt * select, const size_t batch_size)
    {
        ZoneScoped;

        for (size_t i = 0; i < batch_size; ++i)
        {
            const auto step_result = sqlite3_step(select);
            if (step_result == SQLITE_DONE)
            {
                return {
                    .last_batch = true,
                    .objects_count = i,
                };
            }

            const auto ogc_fid = sqlite3_column_int64(select, 0);
            const std::span<const std::byte> wkb {
                reinterpret_cast<std::byte const *>(sqlite3_column_blob(select, 1)),
                exact_cast<size_t>(sqlite3_column_bytes(select, 1)),
            };

            const auto result = read_multi_polygon_wkb(wkb, points, ring_sizes, polygon_sizes, multi_polygon_sizes);
            if (result != WkbResult::Success)
            {
                log_error(
                    fmt::format("Failed to parse wkb for feature {}: {}", ogc_fid, magic_enum::enum_name(result)));
                continue;
            }
        }
        return {
            .last_batch = false,
            .objects_count = batch_size,
        };
    }

    void convert_geometry(
        std::vector<Vec2f64> && points,
        std::vector<u32> & ring_sizes,
        std::vector<u32> & polygon_sizes,
        std::vector<u32> & multi_polygon_sizes,
        MultiPolygonBuffers<Vec2f64> & multi_polygons)
    {
        ZoneScoped;

        multi_polygons.assign(std::move(points), ring_sizes, polygon_sizes, multi_polygon_sizes);
    }

    void compute_output_size(const std::span<const MultiPolygon<Vec2s64>> snapped)
    {
        output_size_ += snapped.size() * sizeof(u32);
        for (const auto multi_poolygon : snapped)
        {
            output_size_ += multi_poolygon.polygons.size() * sizeof(u32);
            for (const auto polygon : multi_poolygon.polygons)
            {
                output_size_ += polygon.rings.size() * sizeof(u32);
                for (const auto ring : polygon.rings)
                {
                    output_size_ += ring.vertices.size_bytes();
                }
            }
        }
    }

    void reset()
    {
        points = multi_polygons.clear();
        points.clear();
        ring_sizes.clear();
        polygon_sizes.clear();
        multi_polygon_sizes.clear();
    }

private:
    std::optional<LevelGrid> grid_;

    std::vector<Vec2f64> points;
    std::vector<u32> ring_sizes;
    std::vector<u32> polygon_sizes;
    std::vector<u32> multi_polygon_sizes;

    MultiPolygonBuffers<Vec2f64> multi_polygons;

    SnapPolygons snap_polygons;

    std::size_t output_size_;
};

void normalize(const NormalizeArguments & args)
{
    log_info(fmt::format("Sqlite version: {}", sqlite3_libversion()));

    if (sqlite3_config(SQLITE_CONFIG_MULTITHREAD, false) != SQLITE_OK)
    {
        log_warning("Failed to switch SQLite to multithreaded mode");
    }
    if (sqlite3_config(SQLITE_CONFIG_MEMSTATUS, false) != SQLITE_OK)
    {
        log_warning("Failed to disable slow SQLITE_CONFIG_MEMSTATUS");
    }

    constexpr size_t thread_number = 30;
    constexpr size_t pool_size = thread_number * 2;
    TaskPool<Batch, pool_size> task_pool { pool_size, thread_number, &Batch::process };

    const LevelGrid grid = []
    {
        const auto result = make_grid(16, 0);
        if (!result.has_value())
        {
            throw std::runtime_error("Unable to create grid");
        }
        return *result;
    }();

    sqlite3 * input_db;
    const auto close_input_db = gsl::finally(
        [&]
        {
            sqlite3_close(input_db);
        });
    const auto abs_path = std::filesystem::absolute(args.input);
    if (sqlite3_open_v2(abs_path.c_str(), &input_db, SQLITE_OPEN_READONLY | SQLITE_OPEN_NOMUTEX, 0) != SQLITE_OK)
    {
        log_fatal(fmt::format("Unable to open database '{}': {}", abs_path.c_str(), sqlite3_errmsg(input_db)));
        throw std::runtime_error("Unable to open database");
    }

    sqlite3_stmt * select;
    const auto finalize_select = gsl::finally(
        [&]
        {
            sqlite3_finalize(select);
        });
    if (sqlite3_prepare_v2(input_db, select_multi_polygon_geometries, -1, &select, nullptr) != SQLITE_OK)
    {
        log_fatal(fmt::format("Unable to prepare statement: {}", sqlite3_errmsg(input_db)));
        throw std::runtime_error("Unable to prepare statement");
    }

    size_t batches_count = 0;
    size_t objects_count = 0;

    size_t output_size = 0;
    while (true)
    {
        const auto batch_info = task_pool.put(
            [&](Batch & batch)
            {
                return batch.init(select, args.batch_size, grid);
            });

        ++batches_count;
        objects_count += batch_info.objects_count;
        if (batches_count % 1000 == 0)
        {
            log_info(
                fmt::format(
                    std::locale("en_US.UTF-8"),
                    "Read {:L} batches with total of {:L} objects",
                    batches_count,
                    objects_count));
        }

        if (batch_info.last_batch)
        {
            break;
        }
    }
    log_info(
        fmt::format(
            std::locale("en_US.UTF-8"),
            "Processed {:L} objects. Estimated output size: {:L}",
            objects_count,
            output_size));
}

} // namespace ka
