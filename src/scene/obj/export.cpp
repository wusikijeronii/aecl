#include <acul/algorithm.hpp>
#include <acul/io/fs/file.hpp>
#include <acul/io/fs/path.hpp>
#include <acul/memory/shared_ptr.hpp>
#include <acul/string/utils.hpp>
#include <acul/utility.hpp>
#include <aecl/image/export.hpp>
#include <aecl/scene/obj/export.hpp>
#include <aecl/status.hpp>
#include <inttypes.h>
#include <oneapi/tbb/parallel_for.h>
#include <umbf/ext/material/utils.hpp>

namespace aecl::scene::obj
{
    void transform_vertex(amal::vec3 &pos, MeshExportFlags flags)
    {
        if (flags & MeshExportFlagBits::transform_reverse_x) pos.x = -pos.x;
        if (flags & MeshExportFlagBits::transform_reverse_y) pos.y = -pos.y;
        if (flags & MeshExportFlagBits::transform_reverse_z) pos.z = -pos.z;
        if (flags & MeshExportFlagBits::transform_swap_xy) acul::swap(pos.x, pos.y);
        if (flags & MeshExportFlagBits::transform_swap_xz) acul::swap(pos.x, pos.z);
        if (flags & MeshExportFlagBits::transform_swap_yz) acul::swap(pos.y, pos.z);
    }

    static bool reverses_winding(MeshExportFlags flags)
    {
        return bool(flags & MeshExportFlagBits::transform_reverse_x) ^
               bool(flags & MeshExportFlagBits::transform_reverse_y) ^
               bool(flags & MeshExportFlagBits::transform_reverse_z) ^
               bool(flags & MeshExportFlagBits::transform_swap_xy) ^
               bool(flags & MeshExportFlagBits::transform_swap_xz) ^
               bool(flags & MeshExportFlagBits::transform_swap_yz);
    }

    acul::vector<size_t> Exporter::write_vertices(const umbf::mesh::Geometry &geometry,
                                                  const acul::vector<umbf::mesh::VertexGroup> &groups,
                                                  acul::stringstream &ss, size_t &position_count)
    {
        // A group can be empty, in which case it consumes no OBJ position index.
        acul::vector<size_t> group_positions(groups.size());
        for (size_t group = 0; group < groups.size(); ++group)
        {
            if (groups[group].vertices.empty()) continue;
            auto pos = geometry.vertices[groups[group].vertices.front()].pos;
            transform_vertex(pos, mesh_flags);
            ss << "v " << pos.x << " " << pos.y << " " << pos.z << "\n";
            group_positions[group] = ++position_count;
        }

        const bool write_uv = mesh_flags & MeshExportFlagBits::export_uv;
        const bool write_normals = mesh_flags & MeshExportFlagBits::export_normals;
        for (const auto &vertex : geometry.vertices)
        {
            if (write_uv)
            {
                auto [it, inserted] = _vt_map.emplace(vertex.uv, _vt_map.size());
                if (inserted) ss << "vt " << vertex.uv.x << " " << vertex.uv.y << "\n";
            }
            if (write_normals)
            {
                auto normal = vertex.normal;
                transform_vertex(normal, mesh_flags);
                auto [it, inserted] = _vn_map.emplace(normal, _vn_map.size());
                if (inserted) ss << "vn " << normal.x << " " << normal.y << " " << normal.z << "\n";
            }
        }
        return group_positions;
    }

    void Exporter::write_corner(acul::stringstream &stream, size_t position, const umbf::mesh::Vertex &vertex) const
    {
        const bool write_uv = mesh_flags & MeshExportFlagBits::export_uv;
        const bool write_normals = mesh_flags & MeshExportFlagBits::export_normals;
        stream << position;
        if (write_uv || write_normals) stream << "/";
        if (write_uv) stream << _vt_map.find(vertex.uv)->second + 1;
        if (write_normals)
        {
            auto normal = vertex.normal;
            transform_vertex(normal, mesh_flags);
            stream << "/" << _vn_map.find(normal)->second + 1;
        }
        stream << " ";
    }

    void Exporter::write_triangles(const umbf::mesh::Geometry &geometry, acul::stringstream &os,
                                   const acul::vector<u32> &faces, const acul::vector<size_t> &group_positions,
                                   const acul::vector<umbf::mesh::VertexGroup> &groups)
    {
        acul::vector<size_t> positions(geometry.vertices.size());
        for (size_t group = 0; group < groups.size(); ++group)
            for (u32 vertex : groups[group].vertices) positions[vertex] = group_positions[group];

        const bool reverse = reverses_winding(mesh_flags);
        acul::vector<acul::stringstream> blocks(oneapi::tbb::this_task_arena::max_concurrency());
        oneapi::tbb::parallel_for(
            oneapi::tbb::blocked_range<size_t>(0, faces.size()), [&](const tbb::blocked_range<size_t> &range) {
                auto &stream = blocks[oneapi::tbb::this_task_arena::current_thread_index()];
                for (size_t i = range.begin(); i != range.end(); ++i)
                {
                    const auto &face = geometry.faces[faces[i]];
                    const u32 triangle_count = face.count / 3;
                    if (!triangle_count) continue;
                    const auto *triangle = geometry.indices.data() + face.first_vertex;
                    for (u32 t = 0; t < triangle_count; ++t, triangle += 3)
                    {
                        stream << "f ";
                        for (u32 vertex : {triangle[0], triangle[reverse ? 2 : 1], triangle[reverse ? 1 : 2]})
                            write_corner(stream, positions[vertex], geometry.vertices[vertex]);
                        stream << "\n";
                    }
                }
            });
        for (const auto &block : blocks) os << block.str();
    }

    void Exporter::write_faces(const umbf::mesh::Geometry &geometry, acul::stringstream &os,
                               const acul::vector<u32> &faces, const acul::vector<size_t> &group_positions)
    {
        const bool reverse = reverses_winding(mesh_flags);
        acul::vector<acul::stringstream> blocks(oneapi::tbb::this_task_arena::max_concurrency());
        oneapi::tbb::parallel_for(
            oneapi::tbb::blocked_range<size_t>(0, faces.size()), [&](const tbb::blocked_range<size_t> &range) {
                auto &stream = blocks[oneapi::tbb::this_task_arena::current_thread_index()];
                for (size_t i = range.begin(); i != range.end(); ++i)
                {
                    const auto &face = geometry.faces[faces[i]];
                    if (face.vertices.size() < 3) continue;
                    stream << "f ";
                    for (size_t j = 0; j < face.vertices.size(); ++j)
                    {
                        const auto &ref = face.vertices[reverse && j ? face.vertices.size() - j : j];
                        write_corner(stream, group_positions[ref.group], geometry.vertices[ref.vertex]);
                    }
                    stream << "\n";
                }
            });
        for (const auto &block : blocks) os << block.str();
    }

    inline void write_vec3_as_rgb(acul::stringstream &os, const acul::string &token, const amal::vec3 &vec)
    {
        os << token << " " << vec.x << " " << vec.y << " " << vec.z << "\n";
    }

    /**
     * Writes a number to the output stream with a given token.
     *
     * @param os The output stream to write to.
     * @param token The token to write before the number.
     * @param value The number to write.
     */
    template <typename T>
    inline void write_number(acul::stringstream &os, const acul::string &token, const T &value)
    {
        os << token << " " << value << "\n";
    }

    bool Exporter::write_texture(acul::stringstream &os, const acul::string &token, u64 texture_id)
    {
        if (material_flags == MaterialExportFlags::none || material_flags == MaterialExportFlags::texture_none)
            return true;
        if (texture_id >= textures.size() || textures[texture_id].blocks.empty())
        {
            _error = acul::format("Missing texture resource #%" PRIu64, texture_id);
            return false;
        }
        umbf::Image2D *image = nullptr;
        umbf::Target *target = nullptr;
        for (const auto &block : textures[texture_id].blocks)
        {
            if (!block) continue;
            if (block->signature() == umbf::sign_block::image)
            {
                if (image)
                {
                    _error = "Multiple image blocks: prepare a single image for OBJ export";
                    return false;
                }
                image = static_cast<umbf::Image2D *>(block.get());
            }
            else if (block->signature() == umbf::sign_block::target)
            {
                if (target)
                {
                    _error = "Multiple texture targets: prepare a single target for OBJ export";
                    return false;
                }
                target = static_cast<umbf::Target *>(block.get());
            }
        }
        const auto output_dir = acul::path(path).parent_path();
        const auto texture_dir = output_dir / "tex";
        const auto ensure_texture_dir = [&]() {
            if (acul::fs::is_directory(texture_dir.str().c_str())) return true;
            if (acul::fs::create_directory(texture_dir.str().c_str()).success()) return true;
            _error = "Failed to create texture directory: " + texture_dir.str();
            return false;
        };
        const acul::string basename = acul::format("%s_texture_%" PRIu64, acul::path(path).stem().c_str(), texture_id);
        if (image)
        {
            if (!image->pixels || !image->width || !image->height || image->channels.empty())
            {
                _error = "Texture has no prepared pixel data";
                return false;
            }
            if (!ensure_texture_dir()) return false;
            acul::string filename;
            bool saved = false;
            if (image->format.type == umbf::ImageFormat::Type::uint &&
                (image->format.bytes_per_channel == 1u || image->format.bytes_per_channel == 2u))
            {
                filename = basename + ".png";
                aecl::image::png::Params params(*image);
                saved = aecl::image::png::save(texture_dir / filename, params, image->format.bytes_per_channel);
                if (!saved) _error = params.error;
            }
            else if (image->format.type == umbf::ImageFormat::Type::sfloat &&
                     (image->format.bytes_per_channel == 2u || image->format.bytes_per_channel == 4u))
            {
                filename = basename + ".exr";
                acul::vector<umbf::Image2D> layers{*image};
                aecl::image::openexr::Params params(layers, "zip");
                saved = aecl::image::openexr::save(texture_dir / filename, params, image->format.bytes_per_channel);
                if (!saved) _error = params.error;
            }
            else _error = "Unsupported prepared texture format for OBJ export";
            if (!saved)
            {
                if (_error.empty()) _error = "Failed to export prepared texture";
                return false;
            }
            os << token << " ./tex/" << filename << "\n";
            return true;
        }
        if (!target || target->url.empty())
        {
            _error = "Texture requires prepared pixels or a target";
            return false;
        }
        const acul::path source(target->url);
        if (source.scheme() != "file")
        {
            _error = "Unresolved texture target: " + target->url;
            return false;
        }
        const auto type = aecl::image::get_type_by_extension(source.extension());
        if (type == aecl::image::Type::umbf || type == aecl::image::Type::unknown)
        {
            _error = "Prepare image data before exporting texture target to OBJ: " + target->url;
            return false;
        }
        if (material_flags == MaterialExportFlags::texture_origin)
        {
            os << token << " " << source.str() << "\n";
            return true;
        }
        if (!ensure_texture_dir()) return false;
        const auto filename = basename + source.extension();
        const auto destination = texture_dir / filename;
        if (source != destination &&
            !acul::fs::copy_file(source.str().c_str(), destination.str().c_str(), true).success())
        {
            _error = "Failed to copy texture: " + source.str();
            return false;
        }
        os << token << " ./tex/" << filename << "\n";
        return true;
    }

    void write_default_material(acul::ofstream &os, bool use_pbr)
    {
        acul::stringstream mat_block;
        mat_block << "newmtl default\n";
        write_vec3_as_rgb(mat_block, "Ka", {1, 1, 1});
        write_vec3_as_rgb(mat_block, "Kd", {1, 1, 1});
        write_vec3_as_rgb(mat_block, "Ks", {1, 1, 1});
        write_number(mat_block, "Ns", 80);
        if (use_pbr)
        {
            write_number(mat_block, "Pr", 0.33);
            write_number(mat_block, "Pm", 1);
        }
        write_number(mat_block, "illum", 7);
        os << "\n" << mat_block.str().c_str();
    }

    bool Exporter::write_material(const umbf::MaterialBinding *material_info, const umbf::Material *material,
                                  acul::ostream &os)
    {
        acul::stringstream mat_block;
        mat_block << "newmtl " << material_info->name << "\n";
        write_vec3_as_rgb(mat_block, "Ka", {1, 1, 1});
        if (!material)
        {
            _error = "Material target must be resolved before OBJ export";
            return false;
        }
        write_vec3_as_rgb(mat_block, "Kd", material->albedo.rgb);
        if (material->albedo.textured)
        {
            if (!write_texture(mat_block, "map_Kd", material->albedo.texture_id)) return false;
        }
        write_vec3_as_rgb(mat_block, "Ks", {1, 1, 1});
        write_number(mat_block, "Ns", 80);
        if (obj_flags & ObjExportFlagBits::materials_pbr)
        {
            write_number(mat_block, "Pr", 0.33);
            write_number(mat_block, "Pm", 1);
        }
        write_number(mat_block, "illum", 7);
        os << "\n" << mat_block.str().c_str();
        return true;
    }

    bool Exporter::write_mtllib_info(acul::ofstream &mtl_stream, acul::stringstream &obj_stream)
    {
        if (material_flags != MaterialExportFlags::none)
        {
            acul::string mtl_path = acul::fs::replace_extension(path, ".mtl");
            mtl_stream.open(mtl_path.c_str());
            if (!mtl_stream.is_open())
            {
                _error = acul::format("Failed to write mtl file. Error: %s", strerror(errno));
                return false;
            }
            else
            {
                obj_stream << "mtllib ./" << acul::fs::get_filename(mtl_path) << "\n";
                mtl_stream << "# App3D ECL MTL Exporter\n";
            }
        }

        for (auto &material : Exporter::materials)
        {
            if (material.blocks.empty()) continue;
            umbf::Material *ptr = nullptr;
            for (const auto &block : material.blocks)
            {
                if (!block) continue;
                switch (block->signature())
                {
                    case umbf::sign_block::material:
                        ptr = static_cast<umbf::Material *>(block.get());
                        break;
                    case umbf::sign_block::material_info:
                    {
                        auto *info = static_cast<umbf::MaterialBinding *>(block.get());
                        _material_map[info->id] = {info, ptr};
                    }
                    break;
                    default:
                        break;
                }
            }
        }
        return true;
    }

    u32 Exporter::write_object(const aecl::Asset &object, acul::stringstream &stream, size_t &position_count)
    {
        umbf::ObjectInfo *descriptor = nullptr;
        for (const auto &block : object.blocks)
        {
            if (block && block->signature() == umbf::sign_block::object_info)
            {
                descriptor = static_cast<umbf::ObjectInfo *>(block.get());
                break;
            }
        }
        if (!descriptor)
        {
            _error = "Scene object descriptor block not found";
            return AECL_OP_CODE_MESH_ERROR;
        }
        umbf::mesh::Mesh *mesh = nullptr;
        acul::vector<acul::shared_ptr<umbf::MaterialRange>> assignes;
        for (const auto &block : object.blocks)
        {
            if (!block) continue;
            switch (block->signature())
            {
                case umbf::sign_block::mesh:
                    mesh = static_cast<umbf::mesh::Mesh *>(block.get());
                    break;
                case umbf::sign_block::material_range:
                    assignes.push_back(
                        acul::make_shared<umbf::MaterialRange>(*static_cast<umbf::MaterialRange *>(block.get())));
                    break;
            }
        }
        if (!mesh)
        {
            _error = acul::format("Mesh block not found in object: 0x%" PRIx64, descriptor->id);
            return AECL_OP_CODE_MESH_ERROR;
        }
        acul::vector<umbf::mesh::VertexGroup> vertex_groups;
        umbf::mesh::fill_vertex_groups(mesh->geometry, vertex_groups);
        if (obj_flags & ObjExportFlagBits::object_policy_groups) stream << "g " << descriptor->name << "\n";
        else if (obj_flags & ObjExportFlagBits::object_policy_objects) stream << "o " << descriptor->name << "\n";
        const auto &geometry = mesh->geometry;
        const auto group_positions = write_vertices(geometry, vertex_groups, stream, position_count);
        acul::vector<acul::shared_ptr<umbf::MaterialRange>> assignes_attr;
        auto default_mat_id_it =
            acul::find_if(assignes.begin(), assignes.end(),
                          [](const acul::shared_ptr<umbf::MaterialRange> &range) { return range->faces.empty(); });
        u64 default_mat_id = default_mat_id_it == assignes.end() ? 0 : (*default_mat_id_it)->mat_id;
        umbf::filter_material_assignments(assignes, geometry.faces.size(), default_mat_id, assignes_attr);
        u32 op_code = 0;
        for (auto &assign : assignes_attr)
        {
            if (assign->faces.empty()) continue;
            if (material_flags != MaterialExportFlags::none)
            {
                if (assign->mat_id == 0)
                {
                    stream << "usemtl default\n";
                    _all_materials_exist = false;
                }
                else
                {
                    auto it = _material_map.find(assign->mat_id);
                    if (it == _material_map.end())
                    {
                        _error = acul::format("Material not found: 0x%" PRIx64, assign->mat_id);
                        op_code |= AECL_OP_CODE_MATERIAL_ERROR;
                    }
                    else stream << "usemtl " << it->second.info->name << "\n";
                }
            }
            if (mesh_flags & MeshExportFlagBits::export_triangulated)
                write_triangles(geometry, stream, assign->faces, group_positions, vertex_groups);
            else write_faces(geometry, stream, assign->faces, group_positions);
        }
        return op_code;
    }

    bool Exporter::write_mtl(acul::ofstream &stream)
    {
        if (material_flags == MaterialExportFlags::none) return true;
        if (!stream) return false;
        if (!_all_materials_exist) write_default_material(stream, obj_flags & ObjExportFlagBits::materials_pbr);
        for (auto it = _material_map.begin(); it != _material_map.end(); it++)
        {
            auto &ref = it->second;
            if (!write_material(ref.info, ref.mat, stream)) return false;
        }
        stream.close();
        return !stream.fail();
    }

    acul::op_result Exporter::save()
    {
        _error.clear();
        _material_map.clear();
        _vt_map.clear();
        _vn_map.clear();
        _all_materials_exist = true;
        acul::stringstream ss;
        ss << "# AECL OBJ Exporter\n";
        acul::ofstream mtl_stream;
        u32 op_code = write_mtllib_info(mtl_stream, ss) ? 0 : AECL_OP_CODE_MATERIAL_ERROR;
        size_t position_count = 0;
        for (const auto &object : objects)
            if (!object.blocks.empty()) op_code |= write_object(object, ss, position_count);

        auto wr = acul::fs::write_by_block(path, ss.str().c_str(), 1024 * 1024);
        if (!wr.success()) return wr;
        if (!write_mtl(mtl_stream))
            return acul::op_result(ACUL_OP_WRITE_ERROR, AECL_OP_DOMAIN, AECL_OP_CODE_MATERIAL_ERROR);
        return acul::op_result(ACUL_OP_SUCCESS, AECL_OP_DOMAIN, op_code);
    }
} // namespace aecl::scene::obj
