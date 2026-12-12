#include <acul/memory/shared_ptr.hpp>
#include <acul/memory/unique_ptr.hpp>
#include <acul/utility.hpp>
#include <aecl/scene/obj/export.hpp>
#include "../env.hpp"
#include "common.hpp"

void test_obj_export_texture()
{
    test_environment env;
    create_test_environment(env);
    using namespace aecl::scene;
    obj::exporter exporter(acul::path(env.output_dir) / "export_origin.obj");
    exporter.mesh_flags =
        mesh_export_flags::export_normals | mesh_export_flags::export_uv | mesh_export_flags::transform_reverse_y;
    exporter.mesh_policy = obj::export_mesh_policy::groups;
    exporter.material_policy = obj::export_material_policy::pbr;
    exporter.material_flags = material_export_flags::texture_copy;

    create_objects(exporter.objects);
    auto mat = acul::make_shared<umbf::material_range>();
    mat->mat_id = 0;
    exporter.objects.front().blocks.push_back(acul::make_unique<umbf::material_range>(*mat));

    create_materials(exporter.materials);

    acul::string texture;
    create_default_texture(texture, env.data_dir);
    auto resource = target_texture(texture);
    exporter.textures.push_back(acul::move(resource));

    auto state = exporter.save();
    ACUL_ASSERT(state.success());
    const auto copied = acul::path(env.output_dir) / "tex" / "export_origin_texture_0.jpg";
    acul::vector<char> original_bytes, copied_bytes;
    ACUL_ASSERT(acul::fs::read_binary(texture, original_bytes));
    ACUL_ASSERT(acul::fs::read_binary(copied, copied_bytes));
    ACUL_ASSERT(original_bytes == copied_bytes);
    exporter.textures[0] = target_texture("assets://unresolved/origin.png");
    ACUL_ASSERT(!exporter.save().success());
    ACUL_ASSERT(exporter.error().find("unresolved texture target") != acul::string::npos);
    exporter.textures[0] = target_texture(texture);
    auto target_asset = target_texture(texture);
    exporter.textures[0].blocks.push_back(acul::move(target_asset.blocks.front()));
    ACUL_ASSERT(!exporter.save().success());
    ACUL_ASSERT(exporter.error().find("multiple texture targets") != acul::string::npos);
    exporter.textures.clear();
    ACUL_ASSERT(!exporter.save().success());
    ACUL_ASSERT(exporter.error().find("missing texture") != acul::string::npos);
    exporter.textures.resize(1u);
    ACUL_ASSERT(!exporter.save().success());
    ACUL_ASSERT(exporter.error().find("missing texture") != acul::string::npos);
    exporter.material_flags = material_export_flags::texture_none;
    ACUL_ASSERT(exporter.save().success());
    exporter.clear();
}
