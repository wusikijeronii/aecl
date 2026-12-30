#pragma once

#include <aecl/symbol_export.h>
#include <acul/hash/hashmap.hpp>
#include <umbf/ext/image/image.hpp>
#include "format.hpp"

namespace aecl::image
{
    struct oiio_params
    {
        format format;
        acul::string error;
        oiio_params(struct format format) : format(format) {}
    };

    namespace bmp
    {
        struct params : oiio_params
        {
            umbf::image2d image;
            f32 dpi;
            bool dither;

            params(const umbf::image2d &image, f32 dpi = 72.0f, bool dither = false)
                : oiio_params(
                      {format_flags::bit8 | format_flags::alpha,
                       {umbf::image_type::uint, umbf::image_type::none, umbf::image_type::none}}),
                  image(image),
                  dpi(dpi),
                  dither(dither)
            {
            }
        };

        AECL_EXPORT bool save(const acul::string &path, params &bp);
    } // namespace bmp

    namespace gif
    {
        struct params : oiio_params
        {
            acul::vector<umbf::image2d> images;
            bool interlacing;
            int loops;
            int fps;

            params(const acul::vector<umbf::image2d> &images, bool interlacing = false, int loops = 0, int fps = 0)
                : oiio_params(
                      {format_flags::bit8 | format_flags::multilayer,
                       {umbf::image_type::uint, umbf::image_type::none, umbf::image_type::none}}),
                  images(images),
                  interlacing(interlacing),
                  loops(loops),
                  fps(fps)
            {
            }
        };

        AECL_EXPORT bool save(const acul::string &path, params &gp);
    } // namespace gif

    namespace hdr
    {
        struct params : oiio_params
        {
            umbf::image2d image;

            params(const umbf::image2d &image)
                : oiio_params({format_flags::bit32,
                              {umbf::image_type::none, umbf::image_type::none,
                               umbf::image_type::sfloat}}),
                  image(image)
            {
            }
        };

        AECL_EXPORT bool save(const acul::string &path, params &hp);
    } // namespace hdr

    namespace jpeg
    {
        struct params : oiio_params
        {
            umbf::image2d image;
            f32 dpi;
            bool dither;
            bool progressive;
            int compression;
            acul::string app_name;

            params(const umbf::image2d &image, f32 dpi = 72.0f, bool dither = false, bool progressive = false,
                   int compression = 100, const acul::string &app_name = {})
                : oiio_params(
                      {format_flags::bit8,
                       {umbf::image_type::uint, umbf::image_type::none, umbf::image_type::none}}),
                  image(image),
                  dpi(dpi),
                  dither(dither),
                  progressive(progressive),
                  compression(compression),
                  app_name(app_name)
            {
            }
        };

        AECL_EXPORT bool save(const acul::string &path, params &jp);
    } // namespace jpeg

    namespace openexr
    {
        struct params : oiio_params
        {
            const acul::vector<umbf::image2d> &images;
            // Named layers keep their native channel formats instead of the legacy global bit depth.
            const ::umbf::image_layer_composition *composition = nullptr;
            /*
             * the image comression. can be the one of:
             * "none", "rle", "zip", "zips", "piz", "pxr24", "b44", "b44a",
             * "dwaa", or "dwab". if the writer receives a request for a compression type
             * it does not recognize or is not supported by the version of open_exr on the system,
             * it will use "zip" by default. for "dwaa" and "dwab", the dwaCompressionLevel
             * may be optionally appended to the compression name after a colon, like this: "dwaa:200".
             * (the default DWA compression value is 45.) for "zip" and "zips" compression,
             * a level from 1 to 9 may be appended (the default is "zip:4"),
             * but note that this is only honored when building against open_exr 3.1.3 or later.
             */
            acul::string compression;

            params(const acul::vector<umbf::image2d> &images, const acul::string &compression = "none")
                : oiio_params({format_flags::bit16 | format_flags::bit32 | format_flags::alpha |
                                  format_flags::multilayer,
                              {umbf::image_type::none, umbf::image_type::sfloat,
                               umbf::image_type::sfloat}}),
                  images(images),
                  compression(compression)
            {
            }
        };

        AECL_EXPORT bool save(const acul::string &path, params &op, u8 dst_bit);
        // Single-part EXR with named channels, mixed native types and shared string attributes.
        AECL_EXPORT bool save_channels(const acul::string &path, params &op, const acul::string &view,
                                       const acul::hashmap<acul::string, acul::string> &attributes);
    } // namespace openexr
    namespace png
    {
        struct params : oiio_params
        {
            umbf::image2d image;
            f32 dpi;
            bool dither;
            /*   compression level for zip/deflate compression,
             * on a scale from 0 (fastest, minimal compression) to 9 (slowest, maximal compression).
             * the default is 6. PNG compression is always lossless.
             * @param filter controls the scanline filters that prepare the image for optimal compression.
             * the default is 0 (PNG_NO_FILTERS), but other values
             * (which may be "or-ed" or summed to combine their effects) are 8 (PNG_FILTER_NONE),
             * 16 (PNG_FILTER_SUB), 32 (PNG_FILTER_UP), 64 (PNG_FILTER_AVG), or 128 (PNG_FILTER_PAETH).
             * @param unassociated_alpha whether to use unassociated alpha in the exported image.
             */
            int compression;
            int filter;
            bool unassociated_alpha;

            params(const umbf::image2d &image, f32 dpi = 72.0f, bool dither = false, int compression = 6,
                   int filter = 0, bool unassociated_alpha = false)
                : oiio_params(
                      {format_flags::bit8 | format_flags::bit16 | format_flags::alpha,
                       {umbf::image_type::uint, umbf::image_type::uint, umbf::image_type::none}}),
                  image(image),
                  dpi(dpi),
                  dither(dither),
                  compression(compression),
                  filter(filter),
                  unassociated_alpha(unassociated_alpha)
            {
            }
        };

        AECL_EXPORT bool save(const acul::string &path, params &pp, u8 dst_bit);
    } // namespace png

    namespace pnm
    {
        struct params : oiio_params
        {
            umbf::image2d image;
            bool binary;
            bool dither;

            params(const umbf::image2d &image, bool binary = false, bool dither = false)
                : oiio_params(
                      {format_flags::bit8,
                       {umbf::image_type::uint, umbf::image_type::none, umbf::image_type::none}}),
                  image(image),
                  binary(binary),
                  dither(dither)
            {
            }
        };

        AECL_EXPORT bool save(const acul::string &path, params &pp);
    } // namespace pnm

    namespace targa
    {
        struct params : oiio_params
        {
            umbf::image2d image;
            bool dither;
            // compression level for the exporting image.
            // values of none and rle are supported. the default is RLE.
            acul::string compression;
            acul::string app_name;
            // meaning of any alpha channel (0 = none; 1 = undefined, ignore; 2 = undefined, preserve; 3 = useful
            // unassociated alpha; 4 = useful associated alpha / premultiplied color).
            int alpha_type;

            params(const umbf::image2d &image, bool dither = false, const acul::string &compression = "rle",
                   const acul::string &app_name = {}, int alpha_type = 4)
                : oiio_params(
                      {format_flags::bit8 | format_flags::bit16 | format_flags::alpha | format_flags::read_only,
                       {umbf::image_type::uint, umbf::image_type::uint, umbf::image_type::none}}),
                  image(image),
                  dither(dither),
                  compression(compression),
                  app_name(app_name),
                  alpha_type(alpha_type)
            {
            }
        };

        AECL_EXPORT bool save(const acul::string &path, params &tp);
    } // namespace targa

    namespace tiff
    {
        struct params : oiio_params
        {
            acul::vector<umbf::image2d> images;
            const ::umbf::image_layer_composition *composition = nullptr;
            bool unassociated_alpha;
            bool dither;
            /* an integer representing the quality level for ZIP compression.
             * A time-vs-space knob for zip compression, ranging from 1-9 (default is 6).
             * higher means compress to less space, but taking longer to do so.
             * it is strictly a time vs space tradeoff, the visual image quality is identical (lossless)
             * no matter what the setting.
             */
            int zipquality;
            // A boolean representing whether to force the use of big_tiff format that allows files to be more than
            // 4 GB (default: 0).
            bool force_big_tiff;
            f32 dpi;
            // A string representing the compression algorithm to be used for the exported image.
            acul::string compression;

            params(const acul::vector<umbf::image2d> &images, bool unassociated_alpha = false, bool dither = false,
                   int zipquality = 6, bool force_big_tiff = false, const acul::string &app_name = {}, f32 dpi = 72.0f,
                   const acul::string &compression = "none")
                : oiio_params({format_flags::bit8 | format_flags::bit16 | format_flags::bit32 |
                                  format_flags::alpha | format_flags::multilayer,
                              {umbf::image_type::uint, umbf::image_type::uint,
                               umbf::image_type::sfloat}}),
                  images(images),
                  unassociated_alpha(unassociated_alpha),
                  dither(dither),
                  zipquality(zipquality),
                  force_big_tiff(force_big_tiff),
                  dpi(dpi),
                  compression(compression)
            {
            }
        };

        AECL_EXPORT bool save(const acul::string &path, params &tp, u8 dst_bit);
    } // namespace tiff

    namespace webp
    {
        struct params : oiio_params
        {
            umbf::image2d image;
            bool dither;

            params(const umbf::image2d &image, bool dither = false)
                : oiio_params(
                      {format_flags::bit8 | format_flags::alpha,
                       {umbf::image_type::uint, umbf::image_type::none, umbf::image_type::none}}),
                  image(image),
                  dither(dither)
            {
            }
        };

        AECL_EXPORT bool save(const acul::string &path, params &wp);
    } // namespace webp

    namespace umbf
    {
        struct params
        {
            ::umbf::image2d image;
            int compression = 5;
            u32 checksum;
        };

        AECL_EXPORT bool save(const acul::string &path, params &up);
        AECL_EXPORT bool save(const acul::string &path, ::umbf::image_layer_composition &composition,
                              acul::vector<::umbf::image2d> &images, int compression = 5);
    } // namespace umbf

    inline bool is_image_equals(const ::umbf::image2d &image, ::umbf::image_format dst_format, size_t dst_channels)
    {
        if (image.channels.size() < dst_channels) return false;
        return dst_format == image.format;
    }
} // namespace aecl::image
