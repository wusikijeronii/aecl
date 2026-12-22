#pragma once

#include <acul/enum.hpp>
#include <acul/op_result.hpp>
#include <umbf/ext/scene/scene.hpp>
#include <umbf/umbf.hpp>
#include <umbf/version.h>

namespace aecl::scene
{
    struct mesh_export_flags_scope
    {
        enum enum_type
        {
            none,
            transform_reverse_x = 0x1,
            transform_reverse_y = 0x2,
            transform_reverse_z = 0x4,
            transform_swap_xy = 0x8,
            transform_swap_xz = 0x10,
            transform_swap_yz = 0x20,
            export_uv = 0x40,
            export_normals = 0x80,
            export_triangulated = 0x100
        };
    };

    ACUL_ENUM_FLAGS(mesh_export_flags);

    namespace material_export_flags
    {
        enum
        {
            none,           // do not export materials
            texture_none,   // do not export textures
            texture_origin, // as present in the material manager (external references)
            texture_copy    // create "tex" folder and copy textures there (keeping them external, but local)
        };
    };

    class exporter
    {
    public:
        acul::string path;
        mesh_export_flags mesh_flags;
        int material_flags;
        acul::vector<umbf::block_list> objects;
        acul::vector<umbf::block_list> materials;
        acul::vector<umbf::block_list> textures;

        /**
         * @brief create a scene exporter
         * @param filename name of the file
         **/
        exporter(const acul::string &path) : path(path) {}

        virtual ~exporter() = default;

        virtual acul::op_result save() = 0;

        inline void clear()
        {
            objects.clear();
            materials.clear();
            textures.clear();
        }

        const acul::string &error() const { return _error; }

    protected:
        acul::string _error;
    };
} // namespace aecl::scene
