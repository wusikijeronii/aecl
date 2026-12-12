#include <acul/cstddef.hpp>
#include <acul/functional/unique_function.hpp>
#include <acul/hash/hashmap.hpp>
#include <acul/io/fs/path.hpp>
#include <acul/memory/unique_ptr.hpp>
#include <acul/utility.hpp>
#include <aecl/image/import.hpp>
#include <inttypes.h>
#include <umbf/ext/image/utils.hpp>

namespace aecl::image
{
    bool oiio_loader::load_image(
        const std::unique_ptr<OIIO::ImageInput> &inp, int subimage,
        acul::unique_function<bool(const std::unique_ptr<OIIO::ImageInput> &, int, int, void *, size_t)> load_handler,
        umbf::image2d &info)
    {
        info.pixels = acul::mem_allocator<acul::byte>::allocate(info.size());
        return load_handler(inp, subimage, info.channels.size(), info.pixels, info.size());
    }

    bool oiio_loader::load(const acul::string &path, acul::vector<umbf::image2d> &images)
    {
        auto inp = OIIO::ImageInput::open(path.c_str());
        if (!inp)
        {
            _error = OIIO::geterror().c_str();
            return false;
        }
        acul::unique_function<bool(const std::unique_ptr<OIIO::ImageInput> &inp, int, int, void *, size_t)>
            load_handler{nullptr};
        umbf::image_format image_format;
        for (int subimage{0}; inp->seek_subimage(subimage, 0); subimage++)
        {
            const OIIO::ImageSpec &spec = inp->spec();
            acul::vector<acul::string> channel_names(spec.channelnames.size());
            for (int i = 0; i < spec.nchannels; i++) channel_names[i] = spec.channelnames[i].c_str();
            umbf::image2d info;
            info.width = spec.width;
            info.height = spec.height;
            info.channels = channel_names;
            image_format.bytes_per_channel = spec.pixel_bytes() / spec.nchannels;
            ACUL_ASSERT(image_format.bytes_per_channel <= 4);
            image_format.type = _format.format_types[image_format.bytes_per_channel / 2];
            info.pixels = nullptr;
            if (!load_handler)
            {
                if (image_format.type == umbf::image_type::none)
                {
                    _error = "unsupported image format";
                    return false;
                }
                OIIO::TypeDesc dst_type = umbf_format_to_oiio(image_format);
                load_handler = [dst_type](const std::unique_ptr<OIIO::ImageInput> &inp, int subimage, int channels,
                                          void *dst, size_t size) {
                    if (!inp->read_image(subimage, 0, 0, channels, dst_type, dst)) return false;
                    return true;
                };
            }
            info.format = image_format;
            load_image(inp, subimage, acul::move(load_handler), info);
            images.push_back(info);
        }
        inp->close();
        return !images.empty();
    }

    bool umbf_loader::load(const acul::string &path, acul::vector<umbf::image2d> &images)
    {
        umbf::read_descriptor asset;
        auto res = umbf::create_read_descriptor(path, asset);
        if (!res.success())
        {
            _error = acul::format("failed to load file. error code: 0x%016" PRIx64, static_cast<u64>(res));
            return false;
        }
        _checksum = asset.file->checksum;
        acul::unique_ptr<umbf::image2d> image;
        for (auto block = asset.begin(); block != asset.end(); ++block)
        {
            if (block->signature != umbf::sign_block::image) continue;
            auto value = umbf::get_block(block);
            if (value && value->signature() == umbf::sign_block::image)
                image = acul::unique_ptr<umbf::image2d>(static_cast<umbf::image2d *>(value.release()));
            break;
        }
        if (!image)
        {
            _error = "provided file is not an image";
            umbf::close_read_descriptor(asset);
            return false;
        }
        images.push_back(acul::move(*image));
        umbf::close_read_descriptor(asset);
        return true;
    }

    loader *get_importer_by_path(const acul::string &path)
    {
        switch (get_type_by_extension(acul::fs::get_extension(path)))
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
