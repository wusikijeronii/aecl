#include <OpenImageIO/filesystem.h>
#include <acul/cstddef.hpp>
#include <acul/io/path.hpp>
#include <acul/memory/unique_ptr.hpp>
#include <acul/utility.hpp>
#include <aecl/image/import.hpp>
#include <inttypes.h>
#include <umbf/ext/image/utils.hpp>

namespace aecl::image
{
    bool oiio_loader::load(const acul::string &path, acul::vector<umbf::image2d> &images)
    {
        return read(OIIO::ImageInput::open(path.c_str()), images);
    }

    bool oiio_loader::load_from_memory(const acul::string &name, umbf::byte_view bytes,
                                       acul::vector<umbf::image2d> &images)
    {
        if (!bytes.data || !bytes.size || bytes.size > SIZE_MAX)
        {
            _error = "invalid image buffer";
            return false;
        }
        OIIO::Filesystem::IOMemReader reader(bytes.data, static_cast<size_t>(bytes.size));
        return read(OIIO::ImageInput::open(name.c_str(), nullptr, &reader), images);
    }

    bool oiio_loader::read(OIIO::ImageInput::unique_ptr inp, acul::vector<umbf::image2d> &images)
    {
        _error.clear();
        if (!inp)
        {
            _error = OIIO::geterror().c_str();
            return false;
        }

        const size_t start = images.size();
        auto fail = [&](const char *fallback) {
            _error = inp->geterror().c_str();
            if (_error.empty()) _error = fallback;
            while (images.size() > start)
            {
                images.back().release_pixels();
                images.pop_back();
            }
            return false;
        };
        for (int subimage = 0; inp->seek_subimage(subimage, 0); ++subimage)
        {
            const auto &spec = inp->spec();
            if (spec.width <= 0 || spec.height <= 0 || spec.depth != 1 || spec.deep || !spec.size_t_safe() ||
                spec.nchannels <= 0 || spec.channelnames.size() < static_cast<size_t>(spec.nchannels))
                return fail("invalid or unsupported 2D image");

            const auto bytes = spec.format.size();
            if (bytes != 1 && bytes != 2 && bytes != 4) return fail("unsupported channel size");
            umbf::image_format format;
            format.bytes_per_channel = static_cast<u8>(bytes);
            format.type = _format.format_types[bytes / 2];
            if (format.type == umbf::image_type::none) return fail("unsupported image format");

            images.emplace_back();
            auto &info = images.back();
            info.width = spec.width;
            info.height = spec.height;
            info.format = format;
            info.channels.reserve(spec.nchannels);
            for (int i = 0; i < spec.nchannels; ++i) info.channels.emplace_back(spec.channelnames[i].c_str());
            info.pixels = acul::mem_allocator<acul::byte>::allocate(info.size());
            if (!inp->read_image(subimage, 0, 0, spec.nchannels, umbf_format_to_oiio(format), info.pixels))
                return fail("failed to read image pixels");
        }
        if (images.size() == start) return fail("no images found");
        if (!inp->close()) return fail("failed to close image");
        return true;
    }

    bool umbf_loader::load(const acul::string &path, acul::vector<umbf::image2d> &images)
    {
        umbf::read_descriptor asset;
        return read(asset, umbf::create_read_descriptor(path, asset), images);
    }

    bool umbf_loader::load_from_memory(const acul::string &, umbf::byte_view bytes, acul::vector<umbf::image2d> &images)
    {
        umbf::read_descriptor asset;
        return read(asset, umbf::create_read_descriptor(bytes, asset), images);
    }

    bool umbf_loader::read(umbf::read_descriptor &asset, acul::op_result res, acul::vector<umbf::image2d> &images)
    {
        _error.clear();
        if (!res.success())
        {
            _error = acul::format("failed to load file. error code: 0x%016" PRIx64, static_cast<u64>(res));
            return false;
        }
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
