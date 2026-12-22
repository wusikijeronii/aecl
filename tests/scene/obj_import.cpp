#include <acul/utility.hpp>
#include <aecl/scene/obj/import.hpp>
#include <umbf/ext/image/image.hpp>
#include <umbf/ext/material/material.hpp>
#include <umbf/ext/scene/scene.hpp>
#include "../env.hpp"

void test_obj_import()
{
    test_environment env;
    create_test_environment(env);
    aecl::scene::obj::importer importer(acul::path(env.data_dir) / "cube.obj");
    ACUL_ASSERT(!importer.path().empty());
    auto state = importer.load();
    ACUL_ASSERT(state.success());

    umbf::read_descriptor descriptor;
    state = importer.take_descriptor(descriptor);
    ACUL_ASSERT(state.success());
    importer.clear();
    ACUL_ASSERT(descriptor.has_native_blocks());
    ACUL_ASSERT(descriptor.file->sg_table.size() == 1u);
    const auto segment = descriptor.file->sg_table.front();
    ACUL_ASSERT(segment.size == segment.block_count * sizeof(umbf::block *));
    ACUL_ASSERT(segment.size == descriptor.content->size());

    auto it = descriptor.begin();
    ACUL_ASSERT(it && it->signature == umbf::sign_block::objects_list);
    auto index = it.read();
    const auto &objects = static_cast<umbf::scene::object_list &>(*index).objects;
    ACUL_ASSERT(objects.size() == 1u);
    const auto range = objects.front();
    ACUL_ASSERT(range.block_count == 2u);
    umbf::block_iterator cursor(descriptor, range.first_block);
    auto info = cursor.read();
    ACUL_ASSERT(info && info->signature() == umbf::sign_block::object_info);
    ++cursor;
    ACUL_ASSERT(cursor && cursor->signature == umbf::sign_block::mesh);
    auto alias = descriptor;
    umbf::block_iterator second(alias, range.first_block + 1);
    auto value = cursor.read();
    auto duplicate = second.read();
    ACUL_ASSERT(!duplicate && !cursor.read() && !cursor.failed());
    const auto *mesh = static_cast<const umbf::scene::mesh *>(value.get());
    // all six quads must produce two triangles. front and back have normals
    // parallel to Z and guard the projection-basis regression.
    ACUL_ASSERT(mesh && mesh->geometry.indices.size() == 36u);
    // the first corner of each face references the last vt in cube.obj.
    for (const auto &face : mesh->geometry.faces)
    {
        const auto uv = mesh->geometry.vertices[face.vertices.front().vertex].uv;
        ACUL_ASSERT(uv.x == 1.0f && uv.y == 0.0f);
    }

    ++cursor;
    auto materials = cursor.read();
    ACUL_ASSERT(materials && materials->signature() == umbf::sign_block::materials_list);
    const auto &entries = static_cast<umbf::material_list &>(*materials).materials;
    ACUL_ASSERT(entries.size() == 1u && entries.front().blocks.block_count == 2u);
    ACUL_ASSERT(entries.front().header.type_sign == umbf::sign_block::format::material);
    umbf::block_iterator material(descriptor, entries.front().blocks.first_block);
    auto properties = material.read();
    auto binding = (++material).read();
    ACUL_ASSERT(properties && properties->signature() == umbf::sign_block::material);
    ACUL_ASSERT(binding && binding->signature() == umbf::sign_block::material_info);
    auto images = (++material).read();
    ACUL_ASSERT(images && images->signature() == umbf::sign_block::images_list);
    ACUL_ASSERT(static_cast<umbf::image_list &>(*images).images.empty());
    ++material;
    ACUL_ASSERT(!material && !material.failed());

    auto invalid = segment;
    ++invalid.offset;
    umbf::block_iterator bad(descriptor, invalid);
    ACUL_ASSERT(!bad && bad.failed());
    acul::vector<char> bytes;
    state = umbf::read_segment(descriptor, segment, bytes);
    ACUL_ASSERT(!state.success() && bytes.empty());

    struct tracked_block final : umbf::block
    {
        explicit tracked_block(u32 &count) : destroyed(count) {}
        ~tracked_block() override { ++destroyed; }
        u32 signature() const noexcept override { return 1; }
        u32 &destroyed;
    };

    u32 destroyed = 0;
    umbf::block_list blocks;
    blocks.push_back(acul::make_unique<tracked_block>(destroyed));
    blocks.push_back(acul::make_unique<tracked_block>(destroyed));
    auto *expected = blocks.back().get();
    umbf::read_descriptor partial;
    state = umbf::create_read_descriptor(*descriptor.file, acul::move(blocks), partial);
    ACUL_ASSERT(state.success());
    auto last = partial.file->sg_table.front();
    last.offset = last.size = sizeof(umbf::block *);
    last.block_count = 1u;
    umbf::block_iterator tail(partial, last);
    auto previous = tail++;
    ACUL_ASSERT(!tail && !tail.failed());
    auto copy = previous;
    auto owned = previous.read();
    ACUL_ASSERT(!copy.read());
    ACUL_ASSERT(owned.get() == expected && !destroyed);
    umbf::close_read_descriptor(partial);
    ACUL_ASSERT(!partial.flags && !partial.content && !partial.file);
    ACUL_ASSERT(destroyed == 1u);
    owned.reset();
    ACUL_ASSERT(destroyed == 2u);
}
