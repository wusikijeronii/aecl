#pragma once

#include <acul/hash/hl_hashmap.hpp>
#include <acul/io/ofstream.hpp>
#include <acul/io/ostream.hpp>
#include <acul/op_result.hpp>
#include <acul/string/sstream.hpp>
#include <acul/type_traits.hpp>
#include <aecl/symbol_export.h>
#include <oneapi/tbb/concurrent_unordered_set.h>
#include <umbf/ext/material/material.hpp>
#include <umbf/ext/scene/utils.hpp>
#include "../export.hpp"

namespace aecl::scene::obj
{
    // policy for exporting objects
    enum class export_mesh_policy
    {
        none = 0x0,    // exporting all object in 'default' group (without grouping)
        groups = 0x1,  // exporting objects with 'g' flag
        objects = 0x2, // exporting objects with 'o' flag
    };

    // policy for exporting materials
    enum class export_material_policy
    {
        none = 0x0,
        pbr = 0x1
    };

    struct material_ref
    {
        umbf::material_binding *info = nullptr;
        umbf::material *mat = nullptr;
    };

    // OBJ file exporter
    class AECL_CLASS_EXPORT exporter final : public scene::exporter
    {
    public:
        export_mesh_policy mesh_policy;
        export_material_policy material_policy;

        /**
         * constructs an exporter object with the given parameters.
         *
         * @param path the path to the output file.
         */
        exporter(const acul::string &path)
            : scene::exporter(path),
              mesh_policy(export_mesh_policy::none),
              material_policy(export_material_policy::none)
        {
        }

        /**
         * saves the exported scene to the output file.
         *
         * @return `true` if the export was successful, `false` otherwise.
         */
        AECL_EXPORT acul::op_result save() override;

    private:
        acul::hl_hashmap<amal::vec2, u32> _vt_map;
        acul::hl_hashmap<amal::vec3, u32> _vn_map;
        acul::hashmap<u64, material_ref> _material_map;
        bool _all_materials_exist = true;

        AECL_NO_EXPORT void write_corner(acul::stringstream &stream, size_t position,
                                         const umbf::scene::vertex &vertex) const;
        AECL_NO_EXPORT acul::vector<size_t> write_vertices(const umbf::scene::geometry &geometry,
                                                           const acul::vector<umbf::scene::vertex_group> &groups,
                                                           acul::stringstream &ss, size_t &position_count);
        AECL_NO_EXPORT void write_faces(const umbf::scene::geometry &geometry, acul::stringstream &os,
                                        const acul::vector<u32> &faces, const acul::vector<size_t> &group_positions);
        AECL_NO_EXPORT void write_triangles(const umbf::scene::geometry &geometry, acul::stringstream &os,
                                            const acul::vector<u32> &faces, const acul::vector<size_t> &group_positions,
                                            const acul::vector<umbf::scene::vertex_group> &groups);
        AECL_NO_EXPORT bool write_texture(acul::stringstream &os, const acul::string &token, u64 texture_id);

        AECL_NO_EXPORT bool write_material(const umbf::material_binding *material_info, const umbf::material *material,
                                           acul::ostream &os);
        AECL_NO_EXPORT bool write_mtllib_info(acul::ofstream &mtl_stream, acul::stringstream &obj_stream);
        AECL_NO_EXPORT bool write_mtl(acul::ofstream &stream);
        AECL_NO_EXPORT u32 write_object(const asset &object, acul::stringstream &stream, size_t &position_count);
    };
} // namespace aecl::scene::obj
