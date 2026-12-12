#include <acul/utility.hpp>
#include <aecl/scene/obj/import.hpp>
#include <umbf/ext/material/material.hpp>
#include <umbf/ext/scene/scene.hpp>
#include "../env.hpp"

void test_obj_import()
{
    test_environment env;
    create_test_environment(env);
    aecl::scene::obj::importer importer(acul::path(env.data_dir) / "cube.obj");
    ACUL_ASSERT(!importer.path().empty());
    auto state = importer.load();
    ACUL_ASSERT(state.success());

    ACUL_ASSERT(importer.objects().size() == 1u);
    ACUL_ASSERT(importer.images().size() == 0u);
    ACUL_ASSERT(importer.materials().size() == 1u);

    const auto &object = importer.objects().at(0u);
    ACUL_ASSERT(!importer.objects().at(0u).blocks.empty());
    ACUL_ASSERT(object.header.type_sign == umbf::sign_block::format::none);
    ACUL_ASSERT(object.blocks.size() == 2u);
    bool has_object = false;
    bool has_mesh = false;
    const umbf::scene::mesh *mesh = nullptr;
    for (const auto &block : object.blocks)
    {
        ACUL_ASSERT(block);
        has_object |= block->signature() == umbf::sign_block::object_info;
        has_mesh |= block->signature() == umbf::sign_block::mesh;
        if (block->signature() == umbf::sign_block::mesh) mesh = static_cast<const umbf::scene::mesh *>(block.get());
    }
    ACUL_ASSERT(has_object && has_mesh);
    // all six quads must produce two triangles. front and back have normals
    // parallel to Z and guard the projection-basis regression.
    ACUL_ASSERT(mesh && mesh->geometry.indices.size() == 36u);
    // the first corner of each face references the last vt in cube.obj.
    for (const auto &face : mesh->geometry.faces)
    {
        const auto uv = mesh->geometry.vertices[face.vertices.front().vertex].uv;
        ACUL_ASSERT(uv.x == 1.0f && uv.y == 0.0f);
    }

    auto &material_rc = importer.materials().at(0u);
    ACUL_ASSERT(material_rc.header.type_sign == umbf::sign_block::format::material);
    ACUL_ASSERT(material_rc.blocks.size() == 2u);
    bool has_material = false;
    bool has_binding = false;
    for (const auto &block : material_rc.blocks)
    {
        ACUL_ASSERT(block);
        has_material |= block->signature() == umbf::sign_block::material;
        has_binding |= block->signature() == umbf::sign_block::material_info;
    }
    ACUL_ASSERT(has_material && has_binding);

    ACUL_ASSERT(importer.images().empty());

    // imported resources have one owner and can be transferred without cloning their blocks.
    auto retained = acul::move(importer.objects().at(0u));
    ACUL_ASSERT(!retained.blocks.empty());

    importer.clear();
    ACUL_ASSERT(importer.objects().size() == 0u);
    ACUL_ASSERT(importer.images().size() == 0u);
    ACUL_ASSERT(importer.materials().size() == 0u);
    ACUL_ASSERT(retained.header.type_sign == umbf::sign_block::format::none);
    ACUL_ASSERT(retained.blocks.size() == 2u);
    for (const auto &block : retained.blocks) ACUL_ASSERT(block && block->signature());
}
