#include <aecl/scene/compose.hpp>
#include <umbf/ext/image/image.hpp>
#include <umbf/ext/material/material.hpp>
#include <umbf/ext/scene/scene.hpp>
#include <umbf/version.h>

namespace aecl::scene
{
    acul::op_result compose(umbf::block_list &dst, acul::vector<umbf::block_list> &objects,
                            acul::vector<umbf::block_list> &materials, acul::vector<umbf::block_list> &images)
    {
        u64 count = dst.size() + 3u;
        for (const auto *group : {&objects, &materials, &images})
            for (const auto &resource : *group) count += resource.size();
        if (count > UINT32_MAX) return acul::make_op_error(ACUL_OP_INVALID_SIZE);
        dst.reserve(count);

        auto object_index = acul::make_unique<umbf::scene::object_list>();
        object_index->objects.reserve(objects.size());
        auto &ranges = object_index->objects;
        dst.push_back(acul::move(object_index));
        for (auto &object : objects) ranges.push_back(umbf::append_blocks(dst, object));

        auto material_index = acul::make_unique<umbf::material_list>();
        auto &entries = material_index->materials;
        entries.reserve(materials.size());
        dst.push_back(acul::move(material_index));
        for (auto &material : materials)
            entries.push_back({{UMBF_VENDOR_ID, UMBF_VERSION, UMBF_VERSION, umbf::sign_block::format::material},
                               umbf::append_blocks(dst, material)});

        auto image_index = acul::make_unique<umbf::image_list>();
        auto &resources = image_index->images;
        resources.reserve(images.size());
        dst.push_back(acul::move(image_index));
        for (auto &image : images)
        {
            const u32 type = umbf::find_block(image, umbf::sign_block::target)
                                 ? u32(umbf::sign_block::format::target)
                                 : u32(umbf::sign_block::format::image);
            resources.push_back({{UMBF_VENDOR_ID, UMBF_VERSION, UMBF_VERSION, type}, umbf::append_blocks(dst, image)});
        }
        objects.clear();
        materials.clear();
        images.clear();
        return acul::make_op_success();
    }
} // namespace aecl::scene
