#include <acul/cstring.hpp>
#include <aecl/image/export.hpp>
#include <aecl/image/import.hpp>
#include "../env.hpp"

using namespace aecl;

void test_image_export()
{
    test_environment env;
    create_test_environment(env);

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
