#include <acul/cstddef.hpp>
#include <acul/functional/unique_function.hpp>
#include <acul/hash/hashmap.hpp>
#include <acul/io/path.hpp>
#include <acul/memory/unique_ptr.hpp>
#include <acul/utility.hpp>
#include <aecl/image/import.hpp>
#include <inttypes.h>
#include <umbf/ext/image/utils.hpp>

namespace aecl::image
{
    namespace
    {
        // image2d is a non-owning block. Do not publish a partial set on decode failure.
        struct pending_images
        {
            acul::vector<umbf::image2d> layers;
            umbf::image_layer_composition composition;

            ~pending_images()
            {
                for (auto &layer : layers) layer.release_pixels();
            }

            void commit(acul::vector<umbf::image2d> &dst, umbf::image_layer_composition &meta)
            {
                dst.reserve(dst.size() + layers.size());
                for (auto &layer : layers)
                {
                    dst.push_back(acul::move(layer));
                    layer.pixels = nullptr;
                }
                meta.layers = acul::move(composition.layers);
            }
        };
    }

    bool oiio_loader::load(const acul::string &path, acul::vector<umbf::image2d> &images)
    {
        _error.clear();
        _composition.layers.clear();
        auto inp = OIIO::ImageInput::open(path.c_str());
        if (!inp)
        {
            _error = OIIO::geterror().c_str();
            return false;
        }
        pending_images result;
        const auto kind = get_type_by_extension(acul::get_extension(path));
        bool named = true;
        for (int part = 0; inp->seek_subimage(part, 0); ++part)
        {
            const auto &spec = inp->spec();
            if (spec.width <= 0 || spec.height <= 0 || spec.nchannels <= 0 || spec.nchannels > UINT8_MAX ||
                spec.depth != 1 || spec.deep)
            {
                _error = "Unsupported image layout";
                return false;
            }
            result.layers.emplace_back();
            auto &image = result.layers.back();
            image.width = spec.width;
            image.height = spec.height;
            for (const auto &channel : spec.channelnames) image.channels.emplace_back(channel.c_str());
            auto pixel = spec.format;
            if (pixel != OIIO::TypeDesc::UINT8 && pixel != OIIO::TypeDesc::UINT16 &&
                pixel != OIIO::TypeDesc::UINT32 && pixel != OIIO::TypeDesc::HALF && pixel != OIIO::TypeDesc::FLOAT)
                pixel = OIIO::TypeDesc::FLOAT;
            image.format = {pixel == OIIO::TypeDesc::HALF || pixel == OIIO::TypeDesc::FLOAT
                                ? umbf::image_type::sfloat : umbf::image_type::uint,
                            static_cast<u8>(pixel.size())};
            const size_t stride = pixel.size() * spec.nchannels;
            if (image.channels.size() != size_t(spec.nchannels) || size_t(image.width) > SIZE_MAX / stride / image.height)
            {
                _error = "Invalid image size";
                return false;
            }
            image.pixels = acul::mem_allocator<acul::byte>::allocate(image.size());
            if (!inp->read_image(part, 0, 0, spec.nchannels, pixel, image.pixels))
            {
                _error = inp->geterror().c_str();
                return false;
            }
            auto name = spec.get_string_attribute(kind == type::tiff ? "ImageDescription" : "oiio:subimagename");
            if (name.empty()) named = false;
            else result.composition.layers.push_back({name.c_str()});
        }
        if (!inp->close() || result.layers.empty())
        {
            _error = inp->geterror().c_str();
            return false;
        }
        if (!named || (kind != type::openexr && kind != type::tiff)) result.composition.layers.clear();
        result.commit(images, _composition);
        return true;
    }

    bool umbf_loader::load(const acul::string &path, acul::vector<umbf::image2d> &images)
    {
        return load_images(path, images, false);
    }

    bool umbf_loader::load_first(const acul::string &path, acul::vector<umbf::image2d> &images)
    {
        return load_images(path, images, true);
    }

    bool umbf_loader::load_images(const acul::string &path, acul::vector<umbf::image2d> &images, bool first_only)
    {
        _error.clear();
        _composition.layers.clear();
        umbf::read_descriptor asset;
        auto res = umbf::create_read_descriptor(path, asset);
        if (!res.success())
        {
            _error = acul::format("failed to load file. error code: 0x%016" PRIx64, static_cast<u64>(res));
            return false;
        }
        _checksum = asset.file->checksum;
        pending_images result;
        if (asset.file->sg_table.size() > 1)
        {
            const auto status = umbf::read_image_composition(asset, result.composition);
            if (status == umbf::layer_directory_status::invalid)
            {
                _error = "Invalid UMIA layer directory";
                return false;
            }
            if (status == umbf::layer_directory_status::ready)
            {
                const auto &layers = result.composition.layers;
                result.layers.reserve(first_only ? 1 : layers.size());
                for (const auto &entry : layers)
                {
                    auto image = umbf::read_image_layer(asset, entry);
                    if (!image)
                    {
                        _error = "Cannot read UMIA layer: " + entry.name;
                        return false;
                    }
                    result.layers.push_back(acul::move(*image));
                    if (first_only) break;
                }
                result.commit(images, _composition);
                return true;
            }
        }
        auto &names = result.composition.layers;
        auto it = asset.begin();
        for (; it != asset.end(); ++it)
        {
            if (it->signature == umbf::sign_block::image_layer_composition)
            {
                auto meta = it.read();
                if (!meta || !names.empty())
                {
                    _error = "Invalid or duplicate layer composition";
                    return false;
                }
                names = acul::move(static_cast<umbf::image_layer_composition *>(meta.get())->layers);
            }
            else if (it->signature == umbf::sign_block::image && it->tag == 0)
            {
                auto value = it.read();
                if (!value)
                {
                    _error = "Invalid image layer";
                    return false;
                }
                result.layers.push_back(acul::move(*static_cast<umbf::image2d *>(value.get())));
            }
        }
        if (it.failed() || result.layers.empty() || (!names.empty() && names.size() != result.layers.size()))
        {
            _error = "Missing image or mismatched layer count";
            return false;
        }
        if (names.empty())
        {
            for (size_t i = 1; i < result.layers.size(); ++i) result.layers[i].release_pixels();
            result.layers.resize(1);
        }
        result.commit(images, _composition);
        return true;
    }

    loader *get_importer_by_path(const acul::string &path)
    {
        switch (get_type_by_extension(acul::get_extension(path)))
        {
            case type::bmp:
                return acul::alloc<bmp_loader>();
            case type::gif:
                return acul::alloc<gif_loader>();
            case type::hdr:
                return acul::alloc<hdr_loader>();
            case type::heif:
                return acul::alloc<heif_loader>();
            case type::jpeg:
                return acul::alloc<jpeg_loader>();
            case type::openexr:
                return acul::alloc<open_exr_loader>();
            case type::png:
                return acul::alloc<png_loader>();
            case type::pbm:
                return acul::alloc<pbm_loader>();
            case type::targa:
                return acul::alloc<targa_loader>();
            case type::tiff:
                return acul::alloc<tiff_loader>();
            case type::webp:
                return acul::alloc<webp_loader>();
            case type::umbf:
                return acul::alloc<umbf_loader>();
            default:
                return nullptr;
        }
    }
} // namespace aecl::image
