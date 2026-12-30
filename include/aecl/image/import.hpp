#pragma once

#include <aecl/symbol_export.h>
#include <umbf/ext/image/image.hpp>
#include "format.hpp"

namespace aecl::image
{
    /**
     * @brief abstract base class for image loaders.
     *
     * defines the interface for classes responsible for loading images. derived classes must implement
     * the load method to provide specific loading functionality.
     */
    class loader
    {
    public:
        virtual ~loader() = default;

        /**
         * @brief load images from a given file path.
         *
         * @param path filesystem path to the image.
         * @param images vector to store the loaded image data.
         * @return true if the image is successfully loaded, false otherwise.
         */
        virtual bool load(const acul::string &path, acul::vector<::umbf::image2d> &images) = 0;

        // A texture consumer only needs the first layer. Formats without
        // random access retain their existing import behaviour.
        virtual bool load_first(const acul::string &path, acul::vector<::umbf::image2d> &images)
        {
            return load(path, images);
        }

        const ::umbf::image_layer_composition &composition() const { return _composition; }

        const acul::string &error() const { return _error; }

    protected:
        ::umbf::image_layer_composition _composition;
        acul::string _error;
    };

    class oiio_loader : public loader
    {
    public:
        oiio_loader(format format) : _format(format) {}

        /**
         * @brief load images from a given file path using OIIO.
         *
         * @param path filesystem path to the image.
         * @param images vector to store the loaded image data.
         * @return true if the image is successfully loaded, false otherwise.
         */
        virtual bool load(const acul::string &path, acul::vector<::umbf::image2d> &images) override;

    protected:
        format _format;
    };

    class bmp_loader final : public oiio_loader
    {
    public:
        bmp_loader()
            : oiio_loader({format_flags::bit8 | format_flags::alpha,
                           {::umbf::image_type::uint, ::umbf::image_type::none, ::umbf::image_type::none}})
        {
        }
    };

    class gif_loader final : public oiio_loader
    {
    public:
        gif_loader()
            : oiio_loader({format_flags::bit8 | format_flags::multilayer,
                           {::umbf::image_type::uint, ::umbf::image_type::none, ::umbf::image_type::none}})
        {
        }
    };

    class hdr_loader final : public oiio_loader
    {
    public:
        hdr_loader()
            : oiio_loader({format_flags::bit16 | format_flags::bit32,
                           {::umbf::image_type::none, ::umbf::image_type::sfloat, ::umbf::image_type::sfloat}})
        {
        }
    };

    class heif_loader final : public oiio_loader
    {
    public:
        heif_loader()
            : oiio_loader(
                  {format_flags::bit8 | format_flags::alpha | format_flags::multilayer | format_flags::read_only,
                   {::umbf::image_type::uint, ::umbf::image_type::none, ::umbf::image_type::none}})
        {
        }
    };

    class jpeg_loader final : public oiio_loader
    {
    public:
        jpeg_loader()
            : oiio_loader(
                  {format_flags::bit8, {::umbf::image_type::uint, ::umbf::image_type::none, ::umbf::image_type::none}})
        {
        }
    };

    class open_exr_loader final : public oiio_loader
    {
    public:
        open_exr_loader()
            : oiio_loader({format_flags::bit16 | format_flags::bit32 | format_flags::alpha | format_flags::multilayer,
                           {::umbf::image_type::none, ::umbf::image_type::sfloat, ::umbf::image_type::sfloat}})
        {
        }
    };

    class png_loader final : public oiio_loader
    {
    public:
        png_loader()
            : oiio_loader({format_flags::bit8 | format_flags::bit16 | format_flags::alpha,
                           {::umbf::image_type::uint, ::umbf::image_type::uint, ::umbf::image_type::none}})
        {
        }
    };

    class pbm_loader final : public oiio_loader
    {
    public:
        pbm_loader()
            : oiio_loader(
                  {format_flags::bit8, {::umbf::image_type::uint, ::umbf::image_type::none, ::umbf::image_type::none}})
        {
        }
    };

    class targa_loader final : public oiio_loader
    {
    public:
        targa_loader()
            : oiio_loader({format_flags::bit8 | format_flags::bit16 | format_flags::alpha | format_flags::read_only,
                           {::umbf::image_type::uint, ::umbf::image_type::uint, ::umbf::image_type::none}})
        {
        }
    };

    class tiff_loader final : public oiio_loader
    {
    public:
        tiff_loader()
            : oiio_loader({format_flags::bit8 | format_flags::bit16 | format_flags::bit32 | format_flags::alpha |
                               format_flags::multilayer,
                           {::umbf::image_type::uint, ::umbf::image_type::uint, ::umbf::image_type::sfloat}})
        {
        }
    };

    class webp_loader final : public oiio_loader
    {
    public:
        webp_loader()
            : oiio_loader({format_flags::bit8 | format_flags::alpha,
                           {::umbf::image_type::uint, ::umbf::image_type::none, ::umbf::image_type::none}})
        {
        }
    };

    class umbf_loader final : public loader
    {
    public:
        /**
         * @brief load asset images from a given file path.
         *
         * @param path filesystem path to the image.
         * @param images vector to store the loaded image data.
         * @return true if the image is successfully loaded, false otherwise.
         */
        virtual bool load(const acul::string &path, acul::vector<::umbf::image2d> &images) override;

        bool load_first(const acul::string &path, acul::vector<::umbf::image2d> &images) override;

    private:
        bool load_images(const acul::string &path, acul::vector<::umbf::image2d> &images, bool first_only);
        u32 _checksum = 0;
    };

    AECL_EXPORT loader *get_importer_by_path(const acul::string &path);
} // namespace aecl::image
