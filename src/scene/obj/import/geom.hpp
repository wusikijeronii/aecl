#pragma once

#include <acul/string/string.hpp>
#include <acul/vector.hpp>
#include <amal/vector.hpp>
#include <oneapi/tbb/concurrent_vector.h>

namespace aecl::scene::obj
{
    template <typename T> struct line
    {
        int index; // line index
        T value;   // line content

        bool operator<(const line &other) const { return index < other.index; }
    };

    template <template <typename> class C> struct parse_data
    {
        C<line<amal::vec3>> v;
        C<line<amal::vec2>> vt;
        C<line<amal::vec3>> vn;
        C<line<acul::vector<amal::ivec3> *>> f;
        C<line<acul::string>> g;
        acul::string mtllib;
        C<line<acul::string>> use_mtl;
    };

    using parse_data_write = parse_data<oneapi::tbb::concurrent_vector>;
    using parse_data_read = parse_data<acul::vector>;

    void parse_line(parse_data_write &data, acul::string_view line, int line_index);
} // namespace aecl::scene::obj
