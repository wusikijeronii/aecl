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
    acul::vector<umbf::Image2D> images;
    ACUL_ASSERT(loader->load(p, images));
    ACUL_ASSERT(!images.empty());
    auto &inp = images.front();

    acul::path op = env.output_dir;
    using namespace aecl::image;

    // BMP
    bmp::Params bmpp(inp, 72.0f, false);
    ACUL_ASSERT(bmp::save(op / "image_export.bmp", bmpp));

    // GIF
    gif::Params gifp(images);
    ACUL_ASSERT(gif::save(op / "image_export.gif", gifp));

    // HDR
    hdr::Params hdrp(inp);
    ACUL_ASSERT(hdr::save(op / "image_export.hdr", hdrp));

    // JPEG
    jpeg::Params jpegp(inp);
    ACUL_ASSERT(jpeg::save(op / "image_export.jpg", jpegp));

    // OpenEXR
    openexr::Params openEXRp(images);
    ACUL_ASSERT(openexr::save(op / "image_export.exr", openEXRp, 2));

    // PNG
    png::Params pngp(inp);
    ACUL_ASSERT(png::save(op / "image_export.png", pngp, 1));

    // PNM
    pnm::Params pnmp(inp);
    ACUL_ASSERT(pnm::save(op / "image_export.ppm", pnmp));

    // Targa
    targa::Params targap(inp);
    ACUL_ASSERT(targa::save(op / "image_export.tga", targap));

    // TIFF
    tiff::Params tiffp(images);
    ACUL_ASSERT(tiff::save(op / "image_export.tiff", tiffp, 1));

    // WebP
    webp::Params webpp(inp);
    ACUL_ASSERT(webp::save(op / "image_export.webp", webpp));

    // UMBF
    aecl::image::umbf::Params umbfp{inp};
    const auto umbf_path = op / "image_export.umia";
    ACUL_ASSERT(aecl::image::umbf::save(umbf_path, umbfp));
    auto umbf_loader = aecl::image::get_importer_by_path(umbf_path);
    ACUL_ASSERT(umbf_loader);
    acul::vector<::umbf::Image2D> restored_images;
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
