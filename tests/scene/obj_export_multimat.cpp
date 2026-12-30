#include <acul/memory/shared_ptr.hpp>
#include <acul/memory/unique_ptr.hpp>
#include <aecl/scene/obj/export.hpp>
#include <aecl/scene/obj/import.hpp>
#include <cmath>
#include <umbf/version.h>
#include "../env.hpp"
#include "common.hpp"

void create_multi_materials(acul::vector<aecl::asset> &materials, u64 object_id, u64 *materials_ids)
{
    acul::id_gen generator;
    materials.resize(2);
    {
        auto mat = acul::make_shared<umbf::material>();
        mat->albedo.rgb = amal::vec3(0.5, 1.0, 0.0f);
        mat->roughness = 0.22f;
        mat->metallic = 0.72f;
        mat->coat_weight = 0.43f;
        mat->coat_roughness = 0.17f;
        mat->opacity = 0.75f;
        mat->emission = {3.f, 2.f, 1.f};
        mat->normal_texture = 0;
        mat->emission_texture = 0;
        mat->albedo.textured = false;
        mat->albedo.texture_id = -1;
        auto meta = acul::make_shared<umbf::material_binding>();
        meta->name = "ecl:test:mat_first_e";
        meta->id = generator();
        materials_ids[0] = meta->id;
        meta->assignments.push_back(object_id);
        materials[0].blocks.push_back(acul::make_unique<umbf::material>(*mat));
        materials[0].blocks.push_back(acul::make_unique<umbf::material_binding>(*meta));
    }
    {
        auto mat = acul::make_shared<umbf::material>();
        mat->albedo.rgb = amal::vec3(1.0, 0.5, 0.0f);
        mat->ior = 1.65f;
        mat->transmission = 0.9f;
        mat->albedo.textured = false;
        mat->albedo.texture_id = -1;
        auto meta = acul::make_shared<umbf::material_binding>();
        meta->name = "ecl:test:mat_second_e";
        meta->id = generator();
        materials_ids[1] = meta->id;
        meta->assignments.push_back(object_id);
        materials[1].blocks.push_back(acul::make_unique<umbf::material>(*mat));
        materials[1].blocks.push_back(acul::make_unique<umbf::material_binding>(*meta));
    }
}

void test_obj_export_multimat()
{
    using namespace aecl::scene;

    test_environment env;
    create_test_environment(env);
    obj::exporter exporter(acul::path(env.output_dir) / "export_origin.obj");
    exporter.mesh_flags =
        mesh_export_flags::export_normals | mesh_export_flags::export_uv | mesh_export_flags::transform_reverse_y;
    exporter.material_flags = material_export_flags::texture_copy;
    exporter.mesh_policy = obj::export_mesh_policy::objects;
    exporter.material_policy = obj::export_material_policy::pbr;

    create_objects(exporter.objects);
    acul::shared_ptr<umbf::scene::object_info> object;
    for (const auto &block : exporter.objects.front().blocks)
    {
        if (block && block->signature() == umbf::sign_block::object_info)
        {
            object = acul::make_shared<umbf::scene::object_info>(*static_cast<umbf::scene::object_info *>(block.get()));
            break;
        }
    }
    ACUL_ASSERT(object);
    u64 materials_ids[2];
    create_multi_materials(exporter.materials, object->id, materials_ids);
    // materials assignments
    auto mat0 = acul::make_shared<umbf::material_range>();
    mat0->mat_id = materials_ids[0];
    mat0->faces.resize(2);
    mat0->faces[0] = 2;
    mat0->faces[1] = 3;
    exporter.objects.front().blocks.push_back(acul::make_unique<umbf::material_range>(*mat0));

    auto mat1 = acul::make_shared<umbf::material_range>();
    mat1->mat_id = materials_ids[1];
    mat1->faces.resize(2);
    mat1->faces[0] = 4;
    mat1->faces[1] = 5;
    exporter.objects.front().blocks.push_back(acul::make_unique<umbf::material_range>(*mat1));

    acul::string texture;
    create_default_texture(texture, env.data_dir);
    exporter.textures.push_back(target_texture(texture));
    auto state = exporter.save();
    exporter.clear();
    ACUL_ASSERT(state.success());
    obj::importer importer(acul::path(env.output_dir) / "export_origin.obj");
    ACUL_ASSERT(importer.load().success());
    ACUL_ASSERT(importer.images().size() == 1);
    bool metal = false, glass = false;
    for (const auto &asset : importer.materials())
        for (const auto &block : asset.blocks)
        {
            if (block->signature() != umbf::sign_block::material) continue;
            const auto &m = *static_cast<const umbf::material *>(block.get());
            if (std::abs(m.metallic - 0.72f) < 1e-5f)
                metal = std::abs(m.roughness - 0.22f) < 1e-5f && m.emission.x == 3.f &&
                        std::abs(m.coat_weight - 0.43f) < 1e-5f && std::abs(m.coat_roughness - 0.17f) < 1e-5f &&
                        m.opacity == 0.75f && m.transmission == 0.f && m.normal_texture == 0 && m.emission_texture == 0;
            if (std::abs(m.ior - 1.65f) < 1e-5f)
                glass = std::abs(m.transmission - 0.9f) < 1e-5f && m.opacity == 1.f;
        }
    ACUL_ASSERT(metal && glass);
}
