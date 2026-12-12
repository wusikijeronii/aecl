

#include <aecl/image/import.hpp>

void import_test_image(const acul::path &p)
{
    auto loader = aecl::image::get_importer_by_path(p);
    ACUL_ASSERT(loader);
    acul::vector<umbf::image2d> images;
    ACUL_ASSERT(loader->load(p, images));
    ACUL_ASSERT(!images.empty());
    acul::release(loader);
}