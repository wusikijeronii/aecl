#include <acul/cstring.hpp>
#include <cstring>
#include <fstream>
#include <aecl/image/export.hpp>
#include <aecl/image/import.hpp>
#include "../env.hpp"

using namespace aecl;

static void test_layers(const acul::path &dir)
{
    umbf::image_layer_composition composition;
    composition.layers = {{"Beauty", 1}, {"Depth", 2}, {"ObjectID", 3}};
    acul::vector<umbf::image2d> images(3);
    u16 color[]{0x3c00, 0x4000, 0, 0x3c00, 0, 0x3c00, 0, 0x3c00};
    float depth[]{0.125f, 1048576.25f};
    u32 ids[]{0x1000001u, 0xffffffffu};
    for (auto &layer : images)
    {
        layer.width = 2;
        layer.height = 1;
    }
    images[0].channels = {"R", "G", "B", "A"};
    images[0].format = {umbf::image_type::sfloat, 2};
    images[0].pixels = color;
    images[1].channels = {"Z"};
    images[1].format = {umbf::image_type::sfloat, 4};
    images[1].pixels = depth;
    images[2].channels = {"ID"};
    images[2].format = {umbf::image_type::uint, 4};
    images[2].pixels = ids;
    image::openexr::params exr(images);
    image::tiff::params tiff(images);
    exr.composition = tiff.composition = &composition;
    ACUL_ASSERT(image::umbf::save(dir / "layers.umia", composition, images));
    {
        umbf::read_descriptor file;
        ACUL_ASSERT(umbf::create_read_descriptor(dir / "layers.umia", file).success());
        const auto &segments = file.file->sg_table;
        ACUL_ASSERT(segments.size() == images.size() + 1);
        for (size_t i = 0; i < segments.size(); ++i)
        {
            ACUL_ASSERT(segments[i].block_count == 1);
            ACUL_ASSERT(segments[i].signature == (i ? UMBF_SEGMENT_COMPRESSED_IMAGE : UMBF_SEGMENT_COMPRESSED));
        }
        umbf::block_iterator beauty(file, 1);
        auto layer = beauty.read();
        ACUL_ASSERT(layer && layer->signature() == umbf::sign_block::image);
        auto &color_layer = *static_cast<umbf::image2d *>(layer.get());
        ACUL_ASSERT(color_layer.size() == sizeof(color) && std::memcmp(color_layer.pixels, color, sizeof(color)) == 0);
        color_layer.release_pixels();
    }
    ACUL_ASSERT(image::openexr::save(dir / "layers.exr", exr, 2));
    ACUL_ASSERT(image::tiff::save(dir / "layers.tiff", tiff, 2));
    for (auto name : {"layers.umia", "layers.exr", "layers.tiff"})
    {
        auto path = dir / name;
        acul::unique_ptr<image::loader> loader(image::get_importer_by_path(path));
        acul::vector<umbf::image2d> loaded;
        ACUL_ASSERT(loader && loader->load(path, loaded));
        const auto &entries = loader->composition().layers;
        ACUL_ASSERT(entries.size() == composition.layers.size());
        for (size_t i = 0; i < entries.size(); ++i)
        {
            ACUL_ASSERT(entries[i].name == composition.layers[i].name);
            ACUL_ASSERT(entries[i].segment_index == (std::strcmp(name, "layers.umia") == 0 ? i + 1 : 0));
        }
        ACUL_ASSERT(loaded.size() == images.size());
        for (size_t i = 0; i < images.size(); ++i)
        {
            ACUL_ASSERT(loaded[i].format == images[i].format && loaded[i].size() == images[i].size());
            ACUL_ASSERT(std::memcmp(loaded[i].pixels, images[i].pixels, images[i].size()) == 0);
            loaded[i].release_pixels();
        }
    }
    // Logical order is independent of segment order. Damage Depth without touching Beauty.
    const acul::string path = dir / "shuffled.umia";
    umbf::image_layer_composition shuffled;
    shuffled.layers = {{"Beauty", 3}, {"Depth", 1}, {"ObjectID", 2}};
    {
        umbf::header h{};
        h.type_sign = umbf::sign_block::format::image;
        umbf::write_descriptor writer;
        ACUL_ASSERT(umbf::create_write_descriptor(h, writer, 5).success());
        writer.default_segment_signature = UMBF_SEGMENT_COMPRESSED;
        ACUL_ASSERT(umbf::add_block(writer, &shuffled));
        writer.default_segment_signature = UMBF_SEGMENT_COMPRESSED_IMAGE;
        for (auto i : {1, 2, 0}) ACUL_ASSERT(umbf::add_block(writer, &images[i]));
        ACUL_ASSERT(umbf::save_file(writer, path));
    }
    acul::unique_ptr<image::loader> selective(image::get_importer_by_path(path));
    acul::vector<umbf::image2d> selected;
    ACUL_ASSERT(selective && selective->load(path, selected) && selected.size() == images.size());
    for (size_t i = 0; i < selected.size(); ++i)
    {
        ACUL_ASSERT(selected[i].size() == images[i].size());
        ACUL_ASSERT(std::memcmp(selected[i].pixels, images[i].pixels, images[i].size()) == 0);
        selected[i].release_pixels();
    }
    selected.clear();
    std::streamoff offset;
    {
        umbf::read_descriptor rd;
        ACUL_ASSERT(umbf::create_read_descriptor(path, rd).success());
        umbf::image_layer_composition directory;
        ACUL_ASSERT(umbf::read_image_composition(rd, directory) == umbf::layer_directory_status::ready);
        ACUL_ASSERT(directory.layers == shuffled.layers);
        auto id = umbf::read_image_layer(rd, directory.layers[2]);
        ACUL_ASSERT(id && id->size() == sizeof(ids) && std::memcmp(id->pixels, ids, sizeof(ids)) == 0);
        id->release_pixels();
        offset = rd.payload_offset + rd.file->sg_table[1].offset;
    }
    {
        std::fstream f(path.c_str(), std::ios::binary | std::ios::in | std::ios::out);
        char byte;
        ACUL_ASSERT(f.seekg(offset).get(byte));
        ACUL_ASSERT(f.seekp(offset).put(byte ^ 1).flush());
    }
    ACUL_ASSERT(selective->load_first(path, selected) && selected.size() == 1);
    ACUL_ASSERT(selective->composition().layers == shuffled.layers);
    ACUL_ASSERT(selected[0].size() == sizeof(color) && std::memcmp(selected[0].pixels, color, sizeof(color)) == 0);
    selected[0].release_pixels();
    selected.clear();
    ACUL_ASSERT(!selective->load(path, selected) && selected.empty());

    composition.layers.pop_back();
    ACUL_ASSERT(!image::umbf::save(dir / "invalid.umia", composition, images));
    ACUL_ASSERT(!image::openexr::save(dir / "invalid.exr", exr, 2));
    ACUL_ASSERT(!image::tiff::save(dir / "invalid.tiff", tiff, 2));

    // A header claiming two layers cannot silently degrade to one.
    umbf::write_descriptor bad;
    umbf::header header{};
    header.type_sign = umbf::sign_block::format::image;
    ACUL_ASSERT(umbf::create_write_descriptor(header, bad).success());
    ACUL_ASSERT(umbf::add_block(bad, &composition) && umbf::add_block(bad, &images[0]));
    ACUL_ASSERT(umbf::save_file(bad, dir / "mismatch.umia"));
    acul::unique_ptr<image::loader> reader(image::get_importer_by_path(dir / "mismatch.umia"));
    acul::vector<umbf::image2d> incomplete;
    ACUL_ASSERT(reader && !reader->load(dir / "mismatch.umia", incomplete));
    ACUL_ASSERT(incomplete.empty() && reader->composition().layers.empty());
}

void test_image_export()
{
    test_environment env;
    create_test_environment(env);
    test_layers(acul::path(env.output_dir));

    auto p = acul::path(env.data_dir) / "image.png";
    auto loader = aecl::image::get_importer_by_path(p);
    ACUL_ASSERT(loader);
    acul::vector<umbf::image2d> images;
    ACUL_ASSERT(loader->load(p, images));
    ACUL_ASSERT(!images.empty());
    auto &inp = images.front();

    acul::path op = env.output_dir;
    using namespace aecl::image;

    // BMP
    bmp::params bmp_params(inp, 72.0f, false);
    ACUL_ASSERT(bmp::save(op / "image_export.bmp", bmp_params));

    // GIF
    gif::params gif_params(images);
    ACUL_ASSERT(gif::save(op / "image_export.gif", gif_params));

    // HDR
    hdr::params hdr_params(inp);
    ACUL_ASSERT(hdr::save(op / "image_export.hdr", hdr_params));

    // JPEG
    jpeg::params jpeg_params(inp);
    ACUL_ASSERT(jpeg::save(op / "image_export.jpg", jpeg_params));

    // open_exr
    openexr::params open_exr_params(images);
    ACUL_ASSERT(openexr::save(op / "image_export.exr", open_exr_params, 2));

    // PNG
    png::params png_params(inp);
    ACUL_ASSERT(png::save(op / "image_export.png", png_params, 1));

    // PNM
    pnm::params pnm_params(inp);
    ACUL_ASSERT(pnm::save(op / "image_export.ppm", pnm_params));

    // targa
    targa::params targa_params(inp);
    ACUL_ASSERT(targa::save(op / "image_export.tga", targa_params));

    // TIFF
    tiff::params tiff_params(images);
    ACUL_ASSERT(tiff::save(op / "image_export.tiff", tiff_params, 1));

    // web_p
    webp::params webp_params(inp);
    ACUL_ASSERT(webp::save(op / "image_export.webp", webp_params));

    // UMBF
    aecl::image::umbf::params umbf_params{inp};
    const auto umbf_path = op / "image_export.umia";
    ACUL_ASSERT(aecl::image::umbf::save(umbf_path, umbf_params));
    auto umbf_loader = aecl::image::get_importer_by_path(umbf_path);
    ACUL_ASSERT(umbf_loader);
    acul::vector<::umbf::image2d> restored_images;
    ACUL_ASSERT(umbf_loader->load(umbf_path, restored_images));
    ACUL_ASSERT(restored_images.size() == 1u);
    const auto &restored = restored_images.front();
    ACUL_ASSERT(restored.width == inp.width && restored.height == inp.height && restored.channels == inp.channels &&
           restored.format == inp.format && restored.size() == inp.size());
    ACUL_ASSERT(acul::memcmp(restored.pixels, inp.pixels, inp.size()) == 0);
    restored_images.front().release_pixels();
    acul::release(umbf_loader);

    for (auto &image : images) image.release_pixels();
    acul::release(loader);
}
