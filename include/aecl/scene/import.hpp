#pragma once

#include <acul/op_result.hpp>
#include <umbf/ext/scene/scene.hpp>
#include <umbf/version.h>
#include "compose.hpp"

namespace aecl::scene
{
    class loader
    {
    public:
        loader(const acul::string &filename) : _path(filename) {}
        virtual ~loader() = default;

        virtual acul::op_result read_source() = 0;

        acul::op_result load()
        {
            auto state = read_source();
            if (!state.success()) return state;
            build_geometry();
            return load_materials();
        }

        virtual void build_geometry() = 0;
        virtual acul::op_result load_materials() = 0;

        const acul::string path() const { return _path; }

        acul::op_result take_descriptor(umbf::read_descriptor &descriptor)
        {
            umbf::block_list blocks;
            ACUL_TRY(aecl::scene::compose(blocks, _objects, _materials, _images));
            const umbf::header header{UMBF_VENDOR_ID, UMBF_VERSION, UMBF_VERSION, umbf::sign_block::format::scene};
            ACUL_TRY(umbf::create_read_descriptor(header, acul::move(blocks), descriptor));
            descriptor.path = acul::path(_path);
            return acul::make_op_success();
        }

        inline void clear()
        {
            _objects.clear();
            _materials.clear();
            _images.clear();
        }
        const acul::string &error() const { return _error; }

    protected:
        acul::string _path, _error;
        acul::vector<umbf::block_list> _objects;
        acul::vector<umbf::block_list> _images;
        acul::vector<umbf::block_list> _materials;
    };
} // namespace aecl::scene
