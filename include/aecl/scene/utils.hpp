#pragma once

#include <acul/array.hpp>
#include <amal/geometric.hpp>
#include <amal/vector.hpp>
#include <umbf/ext/scene/scene.hpp>

namespace aecl::utils
{
    using vertex2d = acul::array<f32, 2>;
    acul::vector<u32> triangulate(const umbf::scene::face &face, const acul::vector<umbf::scene::vertex> &vertices);
} // namespace aecl::utils
