#include <acul/io/fs/file.hpp>
#include <aecl/image/import.hpp>
#include <string.h>
#include "../../env.hpp"

using namespace aecl;
using namespace aecl::image;

void test_image_import_png()
{
    test_environment env;
    create_test_environment(env);
    acul::path p = env.data_dir;
    const auto source = p / "image.png";

    // Keep the PNG header intact so opening succeeds and only the pixel read fails.
    acul::vector<char> bytes;
    ACUL_REQUIRE(acul::fs::read_binary(source, bytes));
    size_t i = 0;
    while (i + 4 < bytes.size() && memcmp(bytes.data() + i, "IDAT", 4) != 0) ++i;
    ACUL_REQUIRE(i + 4 < bytes.size());
    const auto broken = acul::path(env.output_dir) / "truncated.png";
    ACUL_REQUIRE(acul::fs::write_binary(broken, bytes.data(), i + 5));
    ACUL_REQUIRE(OIIO::ImageInput::open(broken.str().c_str()));

    auto *loader = get_importer_by_path(source);
    ACUL_REQUIRE(loader);
    acul::vector<umbf::image2d> images;
    ACUL_REQUIRE(loader->load(source, images) && images.size() == 1 && images.front().pixels);
    const auto *pixels = images.front().pixels;
    ACUL_REQUIRE(!loader->load(broken, images));
    ACUL_REQUIRE(!loader->error().empty());
    ACUL_REQUIRE(images.size() == 1 && images.front().pixels == pixels);
    ACUL_REQUIRE(loader->load(source, images) && loader->error().empty());
    acul::release(loader);
    for (auto &image : images) image.release_pixels();
}
