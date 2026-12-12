#pragma once

#include <acul/op_result.hpp>
#include "../asset.hpp"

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

        // get the list of imported objects
        acul::vector<asset> &objects() { return _objects; }

        // get the list of imported materials
        acul::vector<asset> &materials() { return _materials; }

        // get the list of imported textures
        acul::vector<asset> &images() { return _images; }

        inline void clear()
        {
            _objects.clear();
            _materials.clear();
            _images.clear();
        }
        const acul::string &error() const { return _error; }

    protected:
        acul::string _path, _error;
        acul::vector<asset> _objects;
        acul::vector<asset> _images;
        acul::vector<asset> _materials;
    };
} // namespace aecl::scene
