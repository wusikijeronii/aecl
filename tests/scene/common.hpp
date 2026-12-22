#pragma once

#include <acul/memory/unique_ptr.hpp>
#include <acul/utility.hpp>
#include <aecl/scene/export.hpp>
#include <umbf/ext/image/image.hpp>
#include <umbf/ext/material/material.hpp>

void create_cube_verticles(acul::vector<umbf::scene::vertex> &vertices);
void create_cube_faces(acul::vector<umbf::scene::face> &faces);
void create_objects(acul::vector<umbf::block_list> &objects);
void create_materials(acul::vector<umbf::block_list> &materials);

inline void create_default_texture(acul::string &tex, const acul::path &data_dir)
{
    tex = (data_dir / "devCheck.jpg").str();
}

void create_generated_texture(acul::string &tex, const acul::path &tex_folder);

inline umbf::block_list target_texture(const acul::string &url)
{
    umbf::block_list resource;
    auto target = acul::make_unique<umbf::target>();
    target->header.type_sign = umbf::sign_block::format::image;
    target->url = url;
    resource.push_back(acul::move(target));
    return resource;
}
