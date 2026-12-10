#pragma once

#include <acul/string/string.hpp>
#include <acul/vector.hpp>
#include <amal/vector.hpp>
#include <oneapi/tbb/concurrent_vector.h>

namespace aecl::scene::obj
{
    template <typename T>
    struct Line
    {
        int index; // Line index
        T value;   // Line content

        bool operator<(const Line &other) const { return index < other.index; }
    };

    template <template <typename> class Container>
    struct ParseData
    {
        Container<Line<amal::vec3>> v;
        Container<Line<amal::vec2>> vt;
        Container<Line<amal::vec3>> vn;
        Container<Line<acul::vector<amal::ivec3> *>> f;
        Container<Line<acul::string>> g;
        acul::string mtllib;
        Container<Line<acul::string>> use_mtl;
    };

    using ParseDataWrite = ParseData<oneapi::tbb::concurrent_vector>;
    using ParseDataRead = ParseData<acul::vector>;

    void parse_line(ParseDataWrite &data, acul::string_view line, int line_index);
} // namespace aecl::scene::obj
