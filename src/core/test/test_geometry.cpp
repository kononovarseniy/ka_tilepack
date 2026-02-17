#include <gtest/gtest.h>

#include <span>

#include <ka/common/fixed.hpp>
#include <ka/geometry_types/Vec2.hpp>
#include <ka/tilepack/core/geometry.hpp>

namespace ka
{

TEST(GeometryTestSuite, nestable_concept_works)
{
    static_assert(!Nestable<float>);

    struct Foo
    {
        std::span<const float> numbers;
    };

    static_assert(Nestable<float, Foo>);

    struct Bar
    {
        std::span<const Foo> foos;
    };

    static_assert(Nestable<float, Foo, Bar>);

    struct Baz
    {
        std::span<const Bar> bars;
    };

    static_assert(Nestable<float, Foo, Bar, Baz>);

    static_assert(!Nestable<Vec2f32, Foo, Bar, Baz>);
    static_assert(!Nestable<Foo, Bar, Baz, float>);
}

TEST(GeometryTestSuite, nested_buffers_interface)
{
    struct Line
    {
        std::span<const Vec2u16> points;
    };

    struct MultiLine
    {
        std::span<const Line> lines;
    };

    using Buffers = NestedBuffers<Vec2u16, Line, MultiLine>;

    Buffers buffers;

    EXPECT_EQ(buffers.clear(), std::vector<Vec2u16> {});
    EXPECT_EQ(buffers.clear(), std::vector<Vec2u16> {});

    std::vector<Vec2u16> vertices { { 1, 2 }, { 3, 4 }, { 5, 6 }, { 7, 8 }, { 9, 10 }, { 10, 11 }, { 11, 12 } };
    const auto vertices_copy = vertices;
    std::vector<u8> line_sizes { 2, 3, 2 };
    std::vector<s32> multi_line_sizes { 2, 1 };

    buffers.assign(std::move(vertices), line_sizes, multi_line_sizes);

    const auto multi_lines = buffers.objects();
    EXPECT_EQ(multi_lines.size(), 2);
    EXPECT_EQ(multi_lines[0].lines.size(), 2);
    EXPECT_EQ(multi_lines[0].lines[0].points.size(), 2);
    EXPECT_EQ(multi_lines[0].lines[1].points.size(), 3);
    EXPECT_EQ(multi_lines[1].lines.size(), 1);
    EXPECT_EQ(multi_lines[1].lines[0].points.size(), 2);

    EXPECT_EQ(buffers.clear(), vertices_copy);
    EXPECT_TRUE(buffers.objects().empty());

    EXPECT_EQ(buffers.clear(), std::vector<Vec2u16> {});
}

} // namespace ka
