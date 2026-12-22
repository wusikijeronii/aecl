#pragma once

#include <aecl/symbol_export.h>
#include <umbf/umbf.hpp>

namespace aecl::scene
{
    // Append scene indices and transfer the resource blocks to dst.
    AECL_EXPORT acul::op_result compose(umbf::block_list &dst, acul::vector<umbf::block_list> &objects,
                                        acul::vector<umbf::block_list> &materials, acul::vector<umbf::block_list> &images);
} // namespace aecl::scene
