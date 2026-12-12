#pragma once

#include <acul/memory/unique_ptr.hpp>
#include <acul/utility.hpp>
#include <aecl/scene/export.hpp>
#include <umbf/ext/image/image.hpp>
#include <umbf/ext/material/material.hpp>

void create_cube_verticles(acul::vector<umbf::scene::vertex> &vertices);
void create_cube_faces(acul::vector<umbf::scene::face> &faces);
void create_objects(acul::vector<aecl::asset> &objects);
void create_materials(acul::vector<aecl::asset> &materials);

inline void create_default_texture(acul::string &tex, const acul::path &data_dir)
{
    tex = (data_dir / "devCheck.jpg").str();
}

void create_generated_texture(acul::string &tex, const acul::path &tex_folder);

inline aecl::asset target_texture(const acul::string &url)
{
    aecl::asset resource;
    resource.header.type_sign = umbf::sign_block::format::target;
    auto target = acul::make_unique<umbf::target>();
    target->header.type_sign = umbf::sign_block::format::image;
    target->url = url;
    resource.blocks.push_back(acul::move(target));
    return resource;
}
