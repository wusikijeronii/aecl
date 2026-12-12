#pragma once

#include <OpenImageIO/imageio.h>
#include <acul/array.hpp>
#include <acul/enum.hpp>
#include <acul/scalars.hpp>
#include <acul/string/string_view.hpp>
#include <acul/type_traits.hpp>
#include <umbf/ext/image/image.hpp>

namespace aecl
{
    namespace image
    {
        struct format_flags_scope
        {
            enum enum_type
            {
                none = 0x0,
                bit8 = 0x1,
                bit16 = 0x2,
                bit32 = 0x4,
                read_only = 0x8,
                multilayer = 0x10,
                alpha = 0x20,
            };
        };
        ACUL_ENUM_FLAGS(format_flags);

        struct format
        {
            format_flags flags = format_flags::none;
            umbf::image_type format_types[3];
        };

        inline OIIO::TypeDesc umbf_format_to_oiio(umbf::image_format format)
        {
            switch (format.type)
            {
                case umbf::image_type::uint:
                    switch (format.bytes_per_channel)
                    {
                        case 1:
                            return OIIO::TypeDesc::UINT8;
                        case 2:
                            return OIIO::TypeDesc::UINT16;
                        case 4:
                            return OIIO::TypeDesc::UINT32;
                    }
                    break;
                case umbf::image_type::sfloat:
                    switch (format.bytes_per_channel)
                    {
                        case 2:
                            return OIIO::TypeDesc::HALF;
                        case 4:
                            return OIIO::TypeDesc::FLOAT;
                    }
                    break;
                default:
                    break;
            }
            return OIIO::TypeDesc::UNKNOWN;
        }

        enum class type
        {
            unknown,
            bmp,
            gif,
            hdr,
            heif,
            jpeg,
            openexr,
            png,
            pbm,
            targa,
            tiff,
            webp,
            umbf
        };

        constexpr type get_type_by_extension(acul::string_view extension)
        {
            constexpr acul::array<acul::pair<acul::string_view, type>, 25> extension_map = {
                {{".bmp", type::bmp},     {".gif", type::gif},   {".hdr", type::hdr},   {".heif", type::heif},
                 {".heic", type::heif},   {".avif", type::heif}, {".jpg", type::jpeg},  {".jpe", type::jpeg},
                 {".jpeg", type::jpeg},   {".jif", type::jpeg},  {".jfif", type::jpeg}, {".jfi", type::jpeg},
                 {".exr", type::openexr}, {".png", type::png},   {".pbm", type::pbm},   {".pgm", type::pbm},
                 {".ppm", type::pbm},     {".pnm", type::pbm},   {".tga", type::targa}, {".tpic", type::targa},
                 {".tif", type::tiff},    {".tiff", type::tiff}, {".webp", type::webp}, {".umia", type::umbf},
                 {".umbf", type::umbf}}};

            for (const auto &[ext, type] : extension_map)
                if (ext == extension) return type;
            return type::unknown;
        }
    } // namespace image
} // namespace aecl