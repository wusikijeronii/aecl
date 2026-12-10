#include <acul/io/fs/file.hpp>
#include <acul/string/string_view_pool.hpp>
#include <acul/string/utils.hpp>
#include <aecl/scene/obj/export.hpp>
#include <amal/geometric.hpp>
#include <amal/string.hpp>
#include "../env.hpp"
#include "common.hpp"

namespace
{
    void verify_faces(const acul::string &path, size_t corners, size_t faces_per_object)
    {
        acul::vector<char> buffer;
        const bool loaded = acul::fs::read_binary(path, buffer);
        ACUL_ASSERT(loaded);
        acul::string_view_pool<char> lines;
        acul::fill_line_buffer(buffer.data(), buffer.size(), lines);

        acul::vector<amal::vec3> positions, normals;
        size_t first_position = 0, object = 0, face_count = 0;
        for (const auto &line : lines)
        {
            if (line.size() < 2) continue;
            if (line[0] == 'g' && line[1] == ' ')
            {
                ACUL_ASSERT(face_count == object * faces_per_object);
                first_position = positions.size();
                ++object;
            }
            else if (line[0] == 'v' && (line[1] == ' ' || (line.size() >= 3 && line[1] == 'n' && line[2] == ' ')))
            {
                const bool is_normal = line[1] == 'n';
                const char *token = line.data() + (is_normal ? 3 : 2);
                amal::vec3 value{};
                const bool parsed = acul::stov3(token, value);
                ACUL_ASSERT(parsed);
                (is_normal ? normals : positions).push_back(value);
            }
            else if (line[0] == 'f' && line[1] == ' ')
            {
                acul::vector<amal::vec3> vertices, face_normals;
                const char *token = line.data() + 2;
                const char *end = line.data() + line.size();
                while (token < end && acul::is_space(*token)) ++token;
                while (token < end)
                {
                    int position = 0, normal = 0;
                    const bool position_parsed = acul::stoi(token, position);
                    ACUL_ASSERT(position_parsed && end - token >= 2 && token[0] == '/' && token[1] == '/');
                    token += 2;
                    const bool normal_parsed = acul::stoi(token, normal);
                    ACUL_ASSERT(normal_parsed);
                    ACUL_ASSERT(position > 0 && size_t(position) > first_position &&
                                size_t(position) <= positions.size());
                    ACUL_ASSERT(normal > 0 && size_t(normal) <= normals.size());
                    vertices.push_back(positions[position - 1]);
                    face_normals.push_back(normals[normal - 1]);
                    while (token < end && acul::is_space(*token)) ++token;
                }
                ACUL_ASSERT(vertices.size() == corners);
                const auto area = amal::cross(vertices[1] - vertices[0], vertices[2] - vertices[0]);
                for (const auto &normal : face_normals) ACUL_ASSERT(amal::dot(area, normal) > 0.f);
                ++face_count;
            }
        }
        ACUL_ASSERT(object == 2 && face_count == object * faces_per_object);
    }
} // namespace

void test_obj_export_triangles()
{
    test_environment env;
    create_test_environment(env);
    using namespace aecl::scene;
    obj::Exporter exporter(acul::path(env.output_dir) / "export_origin.obj");
    exporter.material_flags = MaterialExportFlags::none;
    exporter.obj_flags = obj::ObjExportFlagBits::object_policy_groups;
    create_objects(exporter.objects);
    create_objects(exporter.objects);
    auto &geometry = static_cast<umbf::mesh::Mesh &>(*exporter.objects.back().blocks[1]).geometry;
    for (auto &vertex : geometry.vertices) vertex.pos.x += 300.f;
    ++geometry.group_count;
    for (auto &face : geometry.faces)
    {
        // Leave group zero empty so its ID does not correspond to an emitted position.
        for (auto &ref : face.vertices) ++ref.group;
    }

    exporter.mesh_flags = MeshExportFlagBits::export_normals | MeshExportFlagBits::export_triangulated |
                          MeshExportFlagBits::transform_swap_xy;
    const auto state = exporter.save();
    ACUL_ASSERT(state.success());
    verify_faces(exporter.path, 3, 12);

    exporter.path = acul::path(env.output_dir) / "export_polygons.obj";
    exporter.mesh_flags = MeshExportFlagBits::export_normals | MeshExportFlagBits::transform_reverse_x |
                          MeshExportFlagBits::transform_reverse_y;
    const auto polygons = exporter.save();
    ACUL_ASSERT(polygons.success());
    verify_faces(exporter.path, 4, 6);
    ACUL_ASSERT(geometry.vertices.front().pos.x > 100.f);
    exporter.clear();
}
