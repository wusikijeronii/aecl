#include <acul/cstring.hpp>
#include <acul/memory/shared_ptr.hpp>
#include <acul/memory/unique_ptr.hpp>
#include <acul/utility.hpp>
#include <aecl/image/import.hpp>
#include <aecl/scene/obj/export.hpp>
#include "../env.hpp"
#include "common.hpp"

void test_obj_export_texgen()
{
    test_environment env;
    create_test_environment(env);
    using namespace aecl::scene;
    auto path = acul::path(env.output_dir);
    obj::exporter exporter(path / "export_origin.obj");
    exporter.mesh_flags =
        mesh_export_flags::export_normals | mesh_export_flags::export_uv | mesh_export_flags::transform_reverse_y;
    exporter.material_flags = material_export_flags::texture_origin;
    exporter.mesh_policy = obj::export_mesh_policy::objects;
    exporter.material_policy = obj::export_material_policy::pbr;

    create_objects(exporter.objects);
    auto mat = acul::make_shared<umbf::material_range>();
    mat->mat_id = 0;
    exporter.objects.front().blocks.push_back(acul::make_unique<umbf::material_range>(*mat));

    create_materials(exporter.materials);

    acul::string texture;
    create_generated_texture(texture, path / "tex");
    exporter.textures.push_back(target_texture(texture));

    ACUL_ASSERT(exporter.save().success());

    // embedded textures are exported directly from prepared pixels.
    unsigned char pixels[] = {17, 42, 230, 255, 100, 80, 0, 127};
    auto image = acul::make_shared<umbf::image2d>();
    image->width = 2u;
    image->height = 1u;
    image->channels = {"R", "G", "B", "A"};
    image->format = {umbf::image_type::uint, 1u};
    image->pixels = pixels;
    aecl::asset embedded;
    embedded.header.type_sign = umbf::sign_block::format::image;
    embedded.blocks.push_back(acul::make_unique<umbf::image2d>(*image));
    exporter.textures[0] = acul::move(embedded);
    ACUL_ASSERT(exporter.save().success());
    auto &blocks = exporter.textures[0].blocks;
    auto composition = acul::make_unique<umbf::image_layer_composition>();
    composition->layers = {{"Beauty", 1}, {"Depth", 2}};
    blocks.push_back(acul::move(composition));
    ACUL_ASSERT(!exporter.save().success());
    float depth[]{10.f, 15.f};
    auto layer = acul::make_unique<umbf::image2d>();
    layer->width = 2;
    layer->height = 1;
    layer->channels = {"Z"};
    layer->format = {umbf::image_type::sfloat, 4};
    layer->pixels = depth;
    blocks.push_back(acul::move(layer));
    ACUL_ASSERT(exporter.save().success());
    auto *loader = aecl::image::get_importer_by_path(path / "tex" / "export_origin_texture_0.png");
    ACUL_ASSERT(loader);
    acul::vector<umbf::image2d> restored;
    ACUL_ASSERT(loader->load(path / "tex" / "export_origin_texture_0.png", restored));
    ACUL_ASSERT(restored.size() == 1u && restored[0].size() == sizeof(pixels));
    ACUL_ASSERT(acul::memcmp(restored[0].pixels, pixels, sizeof(pixels)) == 0);
    for (auto &layer : restored) layer.release_pixels();
    acul::release(loader);
}
