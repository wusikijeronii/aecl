#include <acul/algorithm.hpp>
#include <acul/log.hpp>
#include <acul/memory/unique_ptr.hpp>
#include <aecl/image/export.hpp>
#include <umbf/ext/image/utils.hpp>
#include <umbf/version.h>


namespace aecl::image
{
    inline bool oiio_error(oiio_params &params, OIIO::ImageOutput *out)
    {
        params.error = out->geterror().c_str();
        return false;
    }

    bool bmp::save(const acul::string &path, params &bp)
    {
        auto &image = bp.image;
        void *pixels = image.pixels;
        acul::unique_ptr<void> tmp;
        ::umbf::image_format dst_format = {bp.format.format_types[0], 1};
        if (!is_image_equals(image, dst_format, 3))
        {
            pixels = ::umbf::convert_image(image, dst_format, 3);
            tmp = acul::unique_ptr<void>(pixels); // release on call end
        }
        auto *c_path = path.c_str();
        std::unique_ptr<OIIO::ImageOutput> out = OIIO::ImageOutput::create(c_path);
        OIIO::ImageSpec spec(image.width, image.height, image.channels.size(), OIIO::TypeDesc::UINT8);
        spec.attribute("x_resolution", bp.dpi);
        spec.attribute("y_resolution", bp.dpi);
        if (bp.dither) spec.attribute("oiio:dither", 1);
        if (!out->open(c_path, spec) || !out->write_image(OIIO::TypeDesc::UINT8, pixels))
            return oiio_error(bp, out.get());
        return out->close();
    }

    bool gif::save(const acul::string &path, params &gp)
    {
        acul::vector<acul::unique_ptr<void>> tmp;
        acul::vector<void *> pixels;
        pixels.reserve(gp.images.size());
        auto *c_path = path.c_str();
        std::unique_ptr<OIIO::ImageOutput> out = OIIO::ImageOutput::create(c_path);
        acul::vector<OIIO::ImageSpec> specs;

        ::umbf::image_format dst_format = {gp.format.format_types[0], 1};
        for (auto &image : gp.images)
        {
            if (!is_image_equals(image, dst_format, 3))
            {
                pixels.emplace_back(::umbf::convert_image(image, dst_format, 3));
                tmp.emplace_back(pixels.back());
            }
            else pixels.emplace_back(image.pixels);
            OIIO::ImageSpec spec(image.width, image.height, 3, OIIO::TypeDesc::UINT8);
            if (gp.interlacing) spec.attribute("gif:interlacing", 1);
            if (gp.images.size() > 1)
            {
                spec.attribute("oiio:loop_count", gp.loops);
                spec.attribute("oiio:movie", 1);
                spec.attribute("gif:FPS", gp.fps);
            }
            specs.push_back(spec);
        }

        if (!out->open(c_path, specs.size(), specs.data())) return oiio_error(gp, out.get());

        for (size_t i{0}; i < pixels.size(); i++)
        {
            if (i > 0)
            {
                if (!out->open(c_path, specs[i], OIIO::ImageOutput::AppendSubimage))
                {
                    gp.error = out->geterror().c_str();
                    return false;
                }
            }
            if (!out->write_image(OIIO::TypeDesc::UINT8, pixels[i]))
            {
                gp.error = out->geterror().c_str();
                return false;
            }
        }
        return out->close();
    }

    bool hdr::save(const acul::string &path, params &hp)
    {
        acul::unique_ptr<void> tmp;
        void *pixels = hp.image.pixels;
        ::umbf::image_format dst_format = {hp.format.format_types[2], 4};
        if (!is_image_equals(hp.image, dst_format, 3))
        {
            pixels = ::umbf::convert_image(hp.image, dst_format, 3);
            tmp = acul::unique_ptr<void>(pixels); // release on call end
        }
        auto *c_path = path.c_str();
        std::unique_ptr<OIIO::ImageOutput> out = OIIO::ImageOutput::create(c_path);
        OIIO::ImageSpec spec(hp.image.width, hp.image.height, 3, OIIO::TypeDesc::FLOAT);
        if (!out->open(c_path, spec) || !out->write_image(OIIO::TypeDesc::FLOAT, pixels))
            return oiio_error(hp, out.get());
        return out->close();
    }

    bool jpeg::save(const acul::string &path, params &jp)
    {
        acul::unique_ptr<void> tmp;
        void *pixels = jp.image.pixels;
        ::umbf::image_format dst_format = {jp.format.format_types[0], 1};
        if (!is_image_equals(jp.image, dst_format, 3))
        {
            pixels = ::umbf::convert_image(jp.image, dst_format, 3);
            tmp = acul::unique_ptr<void>(pixels); // release on call end
        }
        auto *c_path = path.c_str();
        std::unique_ptr<OIIO::ImageOutput> out = OIIO::ImageOutput::create(c_path);
        OIIO::ImageSpec spec(jp.image.width, jp.image.height, 3, OIIO::TypeDesc::UINT8);
        spec.attribute("x_resolution", jp.dpi);
        spec.attribute("y_resolution", jp.dpi);
        spec.attribute("resolution_unit", "in");
        spec.attribute("compression", "jpeg:" + std::to_string(jp.compression));
        if (jp.dither) spec.attribute("oiio:dither", 1);
        if (jp.progressive) spec.attribute("jpeg:progressive", 1);
        spec.attribute("oiio:color_space", "sRGB");
        spec.attribute("software", jp.app_name.c_str());
        if (!out->open(c_path, spec) || !out->write_image(OIIO::TypeDesc::UINT8, pixels))
            return oiio_error(jp, out.get());
        return out->close();
    }

    bool openexr::save(const acul::string &path, params &op, u8 dst_bit)
    {
        ACUL_ASSERT(dst_bit == 2 || dst_bit == 4);
        acul::vector<acul::unique_ptr<void>> tmp;
        acul::vector<void *> pixels;
        pixels.reserve(op.images.size());
        auto *c_path = path.c_str();
        std::unique_ptr<OIIO::ImageOutput> out = OIIO::ImageOutput::create(c_path);
        acul::vector<OIIO::ImageSpec> specs;
        u32 max_width = 0, max_height = 0;
        for (const auto &image : op.images)
        {
            max_width = amal::max(max_width, image.width);
            max_height = amal::max(max_height, image.height);
        }
        ::umbf::image_format dst_format = {op.format.format_types[dst_bit / 2], dst_bit};
        const OIIO::TypeDesc dst_type = umbf_format_to_oiio(dst_format);

        for (auto &image : op.images)
        {
            if (!is_image_equals(image, dst_format, image.channels.size()))
            {
                pixels.emplace_back(::umbf::convert_image(image, dst_format, image.channels.size()));
                tmp.emplace_back(pixels.back());
            }
            else pixels.emplace_back(image.pixels);
            OIIO::ImageSpec spec(image.width, image.height, image.channels.size(), dst_type);
            OIIO::ROI full_roi(0, max_width, 0, max_height);
            spec.full_x = full_roi.xbegin;
            spec.full_y = full_roi.ybegin;
            spec.full_width = full_roi.width();
            spec.full_height = full_roi.height();
            spec.attribute("compression", op.compression.c_str());
            specs.push_back(spec);
        }

        if (!out->open(c_path, specs.size(), specs.data())) return oiio_error(op, out.get());

        for (size_t i{0}; i < pixels.size(); i++)
        {
            if (i > 0 && !out->open(c_path, specs[i], OIIO::ImageOutput::AppendSubimage))
                return oiio_error(op, out.get());
            if (!out->write_image(dst_type, pixels[i])) return oiio_error(op, out.get());
        }
        return out->close();
    }

    bool png::save(const acul::string &path, params &pp, u8 dst_bit)
    {
        ACUL_ASSERT(dst_bit == 1 || dst_bit == 2);
        acul::unique_ptr<void> tmp;
        void *pixels = pp.image.pixels;
        const ::umbf::image_format dst_format = {pp.format.format_types[dst_bit / 2], dst_bit};
        const OIIO::TypeDesc dst_type = umbf_format_to_oiio(dst_format);
        int dst_channels = pp.image.channels.size() > 3 ? 4 : 3;
        if (!is_image_equals(pp.image, dst_format, dst_channels))
        {
            pixels = ::umbf::convert_image(pp.image, dst_format, dst_channels);
            tmp = acul::unique_ptr<void>(pixels); // release on call end
        }
        auto *c_path = path.c_str();
        std::unique_ptr<OIIO::ImageOutput> out = OIIO::ImageOutput::create(c_path);
        OIIO::ImageSpec spec(pp.image.width, pp.image.height, dst_channels, dst_type);
        spec.attribute("x_resolution", pp.dpi);
        spec.attribute("y_resolution", pp.dpi);
        spec.attribute("resolution_unit", "in");
        spec.attribute("png:compressionLevel", pp.compression);
        spec.attribute("png:filter", pp.filter);
        if (pp.dither) spec.attribute("oiio:dither", 1);
        spec.attribute("oiio:color_space", "sRGB");
        if (pp.unassociated_alpha) spec.attribute("oiio:unassociated_alpha", 1);
        if (!out->open(c_path, spec) || !out->write_image(dst_type, pixels)) return oiio_error(pp, out.get());
        return out->close();
    }

    bool pnm::save(const acul::string &path, params &pp)
    {
        acul::unique_ptr<void> tmp;
        void *pixels = pp.image.pixels;
        ::umbf::image_format dst_format = {pp.format.format_types[0], 1};
        if (!is_image_equals(pp.image, dst_format, 3))
        {
            pixels = ::umbf::convert_image(pp.image, dst_format, 3);
            tmp = acul::unique_ptr<void>(pixels); // release on call end
        }
        auto *c_path = path.c_str();
        std::unique_ptr<OIIO::ImageOutput> out = OIIO::ImageOutput::create(c_path);
        OIIO::ImageSpec spec(pp.image.width, pp.image.height, 3, OIIO::TypeDesc::UINT8);
        if (pp.binary) spec.attribute("pnm:binary", 1);
        if (pp.dither) spec.attribute("oiio:dither", 1);
        if (!out->open(c_path, spec) || !out->write_image(OIIO::TypeDesc::UINT8, pixels))
            return oiio_error(pp, out.get());
        return out->close();
    }

    bool targa::save(const acul::string &path, params &tp)
    {
        acul::unique_ptr<void> tmp;
        void *pixels = tp.image.pixels;
        ::umbf::image_format dst_format = {tp.format.format_types[0], 1};
        size_t dst_channels = tp.image.channels.size() > 3 ? 4 : 3;
        if (!is_image_equals(tp.image, dst_format, dst_channels))
        {
            pixels = ::umbf::convert_image(tp.image, dst_format, dst_channels);
            tmp = acul::unique_ptr<void>(pixels); // release on call end
        }
        auto *c_path = path.c_str();
        std::unique_ptr<OIIO::ImageOutput> out = OIIO::ImageOutput::create(c_path);
        OIIO::ImageSpec spec(tp.image.width, tp.image.height, dst_channels, OIIO::TypeDesc::UINT8);
        spec.attribute("targa:compression", tp.compression.c_str());
        spec.attribute("targa:alpha_type", tp.alpha_type);
        spec.attribute("software", tp.app_name.c_str());
        spec.attribute("oiio:bits_per_sample", 8);
        spec.attribute("oiio:color_space", "sRGB");
        if (tp.dither) spec.attribute("oiio:dither", 1);
        if (!out->open(c_path, spec) || !out->write_image(OIIO::TypeDesc::UINT8, pixels))
            return oiio_error(tp, out.get());
        return out->close();
    }

    bool tiff::save(const acul::string &path, params &tp, u8 dst_bit)
    {
        acul::vector<acul::unique_ptr<void>> tmp;
        acul::vector<void *> pixels;
        pixels.reserve(tp.images.size());
        auto *c_path = path.c_str();
        std::unique_ptr<OIIO::ImageOutput> out = OIIO::ImageOutput::create(c_path);
        ACUL_ASSERT(out);
        acul::vector<OIIO::ImageSpec> specs;
        const ::umbf::image_format dst_format = {tp.format.format_types[dst_bit / 2], dst_bit};
        const OIIO::TypeDesc dst_type = umbf_format_to_oiio(dst_format);

        for (auto &image : tp.images)
        {
            if (!is_image_equals(image, dst_format, image.channels.size()))
            {
                pixels.emplace_back(::umbf::convert_image(image, dst_format, image.channels.size()));
                tmp.emplace_back(pixels.back());
            }
            else pixels.emplace_back(image.pixels);
            OIIO::ImageSpec spec(image.width, image.height, image.channels.size(), dst_type);
            if (tp.dither) spec.attribute("oiio:dither", 1);
            if (tp.unassociated_alpha) spec.attribute("oiio:unassociated_alpha", 1);
            spec.attribute("tiff:zipquality", tp.zipquality);
            spec.attribute("tiff:bigtiff", tp.force_big_tiff);
            spec.attribute("x_resolution", tp.dpi);
            spec.attribute("y_resolution", tp.dpi);
            spec.attribute("resolution_unit", "in");
            spec.attribute("compression", tp.compression.c_str());
            specs.push_back(spec);
        }

        if (!out->open(c_path, specs.size(), specs.data())) return oiio_error(tp, out.get());

        for (size_t i{0}; i < pixels.size(); i++)
        {
            if (i > 0 && !out->open(c_path, specs[i], OIIO::ImageOutput::AppendSubimage))
                return oiio_error(tp, out.get());
            if (!out->write_image(dst_type, pixels[i])) return oiio_error(tp, out.get());
        }
        return out->close();
    }

    bool webp::save(const acul::string &path, params &wp)
    {
        acul::unique_ptr<void> tmp;
        void *pixels = wp.image.pixels;
        ::umbf::image_format dst_format = {wp.format.format_types[0], 1};
        if (!is_image_equals(wp.image, dst_format, 3))
        {
            pixels = ::umbf::convert_image(wp.image, dst_format, wp.image.channels.size() > 3 ? 4 : 3);
            tmp = acul::unique_ptr<void>(pixels); // release on call end
        }
        auto *c_path = path.c_str();
        std::unique_ptr<OIIO::ImageOutput> out = OIIO::ImageOutput::create(c_path);
        OIIO::ImageSpec spec(wp.image.width, wp.image.height, wp.image.channels.size(), OIIO::TypeDesc::UINT8);
        if (wp.dither) spec.attribute("oiio:dither", 1);
        if (!out->open(c_path, spec) || !out->write_image(OIIO::TypeDesc::UINT8, pixels))
            return oiio_error(wp, out.get());
        return out->close();
    }

    bool umbf::save(const acul::string &path, params &up)
    {
        ::umbf::write_descriptor asset;
        ::umbf::header header;
        header.vendor_sign = UMBF_VENDOR_ID;
        header.vendor_version = UMBF_VERSION;
        header.spec_version = UMBF_VERSION;
        header.type_sign = ::umbf::sign_block::format::image;
        if (!::umbf::create_write_descriptor(header, asset, up.compression).success()) return false;
        asset.default_segment_signature = up.compression > 0 ? UMBF_SEGMENT_COMPRESSED_IMAGE : UMBF_SEGMENT_RAW;
        ::umbf::add_block(asset, &up.image);
        return ::umbf::save_file(asset, path);
    }
} // namespace aecl::image
