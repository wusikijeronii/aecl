#include <acul/algorithm.hpp>
#include <algorithm>
#include <acul/io/fs/file.hpp>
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
    void transform_vertex(amal::vec3 &pos, mesh_export_flags flags)
    {
        if (flags & mesh_export_flags::transform_reverse_x) pos.x = -pos.x;
        if (flags & mesh_export_flags::transform_reverse_y) pos.y = -pos.y;
        if (flags & mesh_export_flags::transform_reverse_z) pos.z = -pos.z;
        if (flags & mesh_export_flags::transform_swap_xy) acul::swap(pos.x, pos.y);
        if (flags & mesh_export_flags::transform_swap_xz) acul::swap(pos.x, pos.z);
        if (flags & mesh_export_flags::transform_swap_yz) acul::swap(pos.y, pos.z);
    }

    static bool reverses_winding(mesh_export_flags flags)
    {
        return bool(flags & mesh_export_flags::transform_reverse_x) ^
               bool(flags & mesh_export_flags::transform_reverse_y) ^
               bool(flags & mesh_export_flags::transform_reverse_z) ^
               bool(flags & mesh_export_flags::transform_swap_xy) ^ bool(flags & mesh_export_flags::transform_swap_xz) ^
               bool(flags & mesh_export_flags::transform_swap_yz);
    }

    acul::vector<size_t> exporter::write_vertices(const umbf::scene::geometry &geometry,
                                                  const acul::vector<umbf::scene::vertex_group> &groups,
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

        const bool write_uv = mesh_flags & mesh_export_flags::export_uv;
        const bool write_normals = mesh_flags & mesh_export_flags::export_normals;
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

    void exporter::write_corner(acul::stringstream &stream, size_t position, const umbf::scene::vertex &vertex) const
    {
        const bool write_uv = mesh_flags & mesh_export_flags::export_uv;
        const bool write_normals = mesh_flags & mesh_export_flags::export_normals;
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

    void exporter::write_triangles(const umbf::scene::geometry &geometry, acul::stringstream &os,
                                   const acul::vector<u32> &faces, const acul::vector<size_t> &group_positions,
                                   const acul::vector<umbf::scene::vertex_group> &groups)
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

    void exporter::write_faces(const umbf::scene::geometry &geometry, acul::stringstream &os,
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
     * writes a number to the output stream with a given token.
     *
     * @param os the output stream to write to.
     * @param token the token to write before the number.
     * @param value the number to write.
     */
    template <typename T> inline void write_number(acul::stringstream &os, const acul::string &token, const T &value)
    {
        os << token << " " << value << "\n";
    }

    bool exporter::write_texture(acul::stringstream &os, const acul::string &token, u64 texture_id)
    {
        if (material_flags == material_export_flags::none || material_flags == material_export_flags::texture_none)
            return true;
        if (texture_id >= textures.size() || textures[texture_id].blocks.empty())
        {
            _error = acul::format("missing texture resource #%" PRIu64, texture_id);
            return false;
        }
        umbf::image2d *image = nullptr;
        umbf::target *target = nullptr;
        const auto &blocks = textures[texture_id].blocks;
        const auto *composition = static_cast<const umbf::image_layer_composition *>(
            umbf::find_block(blocks, umbf::sign_block::image_layer_composition));
        size_t layers = 0;
        for (const auto &block : blocks)
        {
            if (!block) continue;
            if (block->signature() == umbf::sign_block::image)
            {
                // MTL can reference one texture. Use the primary layer of named UMIA images.
                if (composition)
                {
                    if (block->tag) continue;
                    ++layers;
                    if (image) continue;
                }
                if (image)
                {
                    _error = "multiple image blocks: prepare a single image for OBJ export";
                    return false;
                }
                image = static_cast<umbf::image2d *>(block.get());
            }
            else if (block->signature() == umbf::sign_block::target)
            {
                if (target)
                {
                    _error = "multiple texture targets: prepare a single target for OBJ export";
                    return false;
                }
                target = static_cast<umbf::target *>(block.get());
            }
        }
        if (composition && (!layers || composition->layers.size() != layers))
        {
            _error = "Invalid image layer composition";
            return false;
        }
        const auto output_dir = acul::path(path).parent_path();
        const auto texture_dir = output_dir / "tex";
        const auto ensure_texture_dir = [&]() {
            if (acul::fs::is_directory(texture_dir.str().c_str())) return true;
            if (acul::fs::create_directory(texture_dir.str().c_str()).success()) return true;
            _error = "failed to create texture directory: " + texture_dir.str();
            return false;
        };
        const acul::string basename = acul::format("%s_texture_%" PRIu64, acul::path(path).stem().c_str(), texture_id);
        if (image)
        {
            if (!image->pixels || !image->width || !image->height || image->channels.empty())
            {
                _error = "texture has no prepared pixel data";
                return false;
            }
            if (!ensure_texture_dir()) return false;
            acul::string filename;
            bool saved = false;
            if (image->format.type == umbf::image_type::uint &&
                (image->format.bytes_per_channel == 1u || image->format.bytes_per_channel == 2u))
            {
                filename = basename + ".png";
                aecl::image::png::params params(*image);
                saved = aecl::image::png::save(texture_dir / filename, params, image->format.bytes_per_channel);
                if (!saved) _error = params.error;
            }
            else if (image->format.type == umbf::image_type::sfloat &&
                     (image->format.bytes_per_channel == 2u || image->format.bytes_per_channel == 4u))
            {
                filename = basename + ".exr";
                acul::vector<umbf::image2d> layers{*image};
                aecl::image::openexr::params params(layers, "zip");
                saved = aecl::image::openexr::save(texture_dir / filename, params, image->format.bytes_per_channel);
                if (!saved) _error = params.error;
            }
            else _error = "unsupported prepared texture format for OBJ export";
            if (!saved)
            {
                if (_error.empty()) _error = "failed to export prepared texture";
                return false;
            }
            os << token << " ./tex/" << filename << "\n";
            return true;
        }
        if (!target || target->url.empty())
        {
            _error = "texture requires prepared pixels or a target";
            return false;
        }
        const acul::path source(target->url);
        if (source.scheme() != "file")
        {
            _error = "unresolved texture target: " + target->url;
            return false;
        }
        const auto type = aecl::image::get_type_by_extension(source.extension());
        if (type == aecl::image::type::umbf || type == aecl::image::type::unknown)
        {
            _error = "prepare image data before exporting texture target to OBJ: " + target->url;
            return false;
        }
        if (material_flags == material_export_flags::texture_origin)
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
            _error = "failed to copy texture: " + source.str();
            return false;
        }
        os << token << " ./tex/" << filename << "\n";
        return true;
    }

    static void write_default_material(acul::stringstream &os, bool use_pbr)
    {
        os << "\nnewmtl default\n";
        write_vec3_as_rgb(os, "Ka", {1, 1, 1});
        write_vec3_as_rgb(os, "Kd", {1, 1, 1});
        write_vec3_as_rgb(os, "Ks", {1, 1, 1});
        write_number(os, "Ns", 80);
        if (use_pbr)
        {
            write_number(os, "Pr", 0.33);
            write_number(os, "Pm", 0);
        }
        write_number(os, "illum", 2);
    }

    bool exporter::write_material(const umbf::material_binding *material_info, const umbf::material *material,
                                  acul::stringstream &os)
    {
        os << "\nnewmtl " << material_info->name << "\n";
        write_vec3_as_rgb(os, "Ka", {1, 1, 1});
        if (!material)
        {
            _error = "material target must be resolved before OBJ export";
            return false;
        }
        write_vec3_as_rgb(os, "Kd", material->albedo.rgb);
        if (material->albedo.textured)
        {
            if (!write_texture(os, "map_Kd", material->albedo.texture_id)) return false;
        }
        write_vec3_as_rgb(os, "Ks", material->specular_color * material->specular_weight);
        write_vec3_as_rgb(os, "Ke", material->emission);
        const float rough = std::clamp(material->roughness, 0.001f, 1.f);
        write_number(os, "Ns", std::min(1000.f, 2.f / (rough * rough) - 2.f));
        write_number(os, "Ni", material->ior);
        const bool glass = material->transmission > 0.f;
        write_number(os, "d", glass ? 1.f - material->transmission : material->opacity);
        write_number(os, "illum", glass ? 7 : 2);
        if (material->emission_texture >= 0 && !write_texture(os, "map_Ke", material->emission_texture)) return false;
        if (material_policy == export_material_policy::pbr)
        {
            write_number(os, "Pr", material->roughness);
            write_number(os, "Pm", material->metallic);
            write_number(os, "Pc", material->coat_weight);
            write_number(os, "Pcr", material->coat_roughness);
            const auto &sheen = material->sheen_color;
            write_number(os, "Ps", std::max({sheen.x, sheen.y, sheen.z}));
            if (material->normal_texture >= 0 && !write_texture(os, "norm", material->normal_texture)) return false;
        }
        return true;
    }

    void exporter::collect_materials()
    {
        for (auto &material : exporter::materials)
        {
            if (material.blocks.empty()) continue;
            umbf::material *ptr = nullptr;
            for (const auto &block : material.blocks)
            {
                if (!block) continue;
                switch (block->signature())
                {
                    case umbf::sign_block::material:
                        ptr = static_cast<umbf::material *>(block.get());
                        break;
                    case umbf::sign_block::material_info:
                    {
                        auto *info = static_cast<umbf::material_binding *>(block.get());
                        _material_map[info->id] = {info, ptr};
                    }
                    break;
                    default:
                        break;
                }
            }
        }
    }

    u32 exporter::write_object(const aecl::asset &object, acul::stringstream &stream, size_t &position_count)
    {
        umbf::scene::object_info *descriptor = nullptr;
        for (const auto &block : object.blocks)
        {
            if (block && block->signature() == umbf::sign_block::object_info)
            {
                descriptor = static_cast<umbf::scene::object_info *>(block.get());
                break;
            }
        }
        if (!descriptor)
        {
            _error = "scene object descriptor block not found";
            return AECL_OP_CODE_MESH_ERROR;
        }
        umbf::scene::mesh *mesh = nullptr;
        acul::vector<acul::shared_ptr<umbf::material_range>> assignes;
        for (const auto &block : object.blocks)
        {
            if (!block) continue;
            switch (block->signature())
            {
                case umbf::sign_block::mesh:
                    mesh = static_cast<umbf::scene::mesh *>(block.get());
                    break;
                case umbf::sign_block::material_range:
                    assignes.push_back(
                        acul::make_shared<umbf::material_range>(*static_cast<umbf::material_range *>(block.get())));
                    break;
            }
        }
        if (!mesh)
        {
            _error = acul::format("mesh block not found in object: 0x%" PRIx64, descriptor->id);
            return AECL_OP_CODE_MESH_ERROR;
        }
        acul::vector<umbf::scene::vertex_group> vertex_groups;
        umbf::scene::fill_vertex_groups(mesh->geometry, vertex_groups);
        if (mesh_policy == export_mesh_policy::groups) stream << "g " << descriptor->name << "\n";
        else if (mesh_policy == export_mesh_policy::objects) stream << "o " << descriptor->name << "\n";
        const auto &geometry = mesh->geometry;
        const auto group_positions = write_vertices(geometry, vertex_groups, stream, position_count);
        acul::vector<acul::shared_ptr<umbf::material_range>> assignes_attr;
        auto default_mat_id_it =
            acul::find_if(assignes.begin(), assignes.end(),
                          [](const acul::shared_ptr<umbf::material_range> &range) { return range->faces.empty(); });
        u64 default_mat_id = default_mat_id_it == assignes.end() ? 0 : (*default_mat_id_it)->mat_id;
        umbf::filter_material_assignments(assignes, geometry.faces.size(), default_mat_id, assignes_attr);
        u32 op_code = 0;
        for (auto &assign : assignes_attr)
        {
            if (assign->faces.empty()) continue;
            if (material_flags != material_export_flags::none)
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
                        _error = acul::format("material not found: 0x%" PRIx64, assign->mat_id);
                        op_code |= AECL_OP_CODE_MATERIAL_ERROR;
                    }
                    else stream << "usemtl " << it->second.info->name << "\n";
                }
            }
            if (mesh_flags & mesh_export_flags::export_triangulated)
                write_triangles(geometry, stream, assign->faces, group_positions, vertex_groups);
            else write_faces(geometry, stream, assign->faces, group_positions);
        }
        return op_code;
    }

    bool exporter::write_mtl(const acul::string &mtl_path)
    {
        acul::stringstream stream;
        stream << "# AECL MTL exporter\n";
        if (!_all_materials_exist) write_default_material(stream, material_policy == export_material_policy::pbr);
        for (auto it = _material_map.begin(); it != _material_map.end(); it++)
        {
            auto &ref = it->second;
            if (!write_material(ref.info, ref.mat, stream)) return false;
        }
        if (acul::fs::write_text(mtl_path, stream.str())) return true;
        _error = "failed to write mtl file: " + mtl_path;
        return false;
    }

    acul::op_result exporter::save()
    {
        _error.clear();
        _material_map.clear();
        _vt_map.clear();
        _vn_map.clear();
        _all_materials_exist = true;
        acul::stringstream ss;
        ss << "# AECL OBJ exporter\n";
        acul::string mtl_path;
        if (material_flags != material_export_flags::none)
        {
            mtl_path = acul::replace_extension(path, ".mtl");
            ss << "mtllib ./" << acul::get_filename(mtl_path) << "\n";
            collect_materials();
        }
        u32 op_code = 0;
        size_t position_count = 0;
        for (const auto &object : objects)
            if (!object.blocks.empty()) op_code |= write_object(object, ss, position_count);

        auto wr = acul::fs::write_by_block(path, ss.str().c_str(), 1024 * 1024);
        if (!wr.success()) return wr;
        if (!mtl_path.empty() && !write_mtl(mtl_path))
            return acul::op_result(ACUL_OP_WRITE_ERROR, AECL_OP_DOMAIN, AECL_OP_CODE_MATERIAL_ERROR);
        return acul::op_result(ACUL_OP_SUCCESS, AECL_OP_DOMAIN, op_code);
    }
} // namespace aecl::scene::obj
