#include "mat.hpp"
#include <amal/string.hpp>

namespace aecl::scene::obj
{
    static void process_enable_flag(const char *&token, bool &dst)
    {
        while (acul::is_space(*token)) ++token;
        if (strncmp(token, "on", 2) == 0)
        {
            dst = true;
            token += 2;
        }
        else if (strncmp(token, "off", 3) == 0)
        {
            dst = false;
            token += 3;
        }
    }

    static void process_mtl_texture_option(const char *&token, texture_option &dst)
    {
        bool path_processed = false;
        do
        {
            while (acul::is_space(*token)) ++token;

            if (token[0] == '-')
            {
                ++token;
                if (strncmp(token, "blendu", 6) == 0) process_enable_flag(token += 7, dst.blendu);
                else if (strncmp(token, "blendv", 6) == 0) process_enable_flag(token += 7, dst.blendv);
                else if (strncmp(token, "boost", 5) == 0) acul::stof(token += 6, dst.boost);
                else if (strncmp(token, "mm", 2) == 0) acul::stov2(token += 3, dst.mm);
                else if (token[0] == 'o') acul::stov3_opt(token += 2, dst.offset);
                else if (token[0] == 's') acul::stov3_opt(token += 2, dst.scale);
                else if (token[0] == 't')
                {
                    if (acul::is_space(token[1])) acul::stov3_opt(token += 2, dst.turbulence);
                    else if (strncmp(token, "texres", 6) == 0) acul::stoi(token += 7, dst.resolution);
                    else if (strncmp(token, "type", 4) == 0) dst.type = acul::strip_controls(token += 5);
                }
                else if (strncmp(token, "clamp", 5) == 0) process_enable_flag(token += 6, dst.clamp);
                else if (strncmp(token, "bm", 2) == 0) acul::stof(token += 3, dst.bump_intensity);
                else if (strncmp(token, "imfchan", 7) == 0)
                {
                    token += 8;
                    while (acul::is_space(*token)) ++token;
                    dst.imfchan = token[0];
                    ++token;
                }
            }
            else
            {
                if (path_processed) break;
                dst.path = acul::strip_controls(token);
                path_processed = true;
            }
        } while (true);
    }

    static bool process_mtl_color_option(const char *&token, color_option &dst)
    {
        color_option color_option;
        while (acul::is_space(*token)) ++token;
        if (!isdigit(*token))
        {
            if (strncmp(token, "xyz", 3) == 0)
            {
                color_option.type = color_option::type::xyz;
                token += 3;
            }
            else return false;
        }
        amal::vec3 color;
        if (acul::stov3(token, color)) color_option.value = color;
        else return false;
        dst = color_option;
        return true;
    }

    void parse_mtl_line(const acul::string_view &line, acul::vector<material> &materials, int &mat_index,
                        int line_index)
    {
        if (line.empty() || line[0] == '\0' || line[0] == '#') return;
        // The views share a file buffer. Keep C-string readers inside this record.
        const acul::string record(line.data(), line.size());
        const char *token = record.c_str();
        if (strncmp(token, "newmtl", 6) == 0)
        {
            token += 7;
            material material{acul::strip_controls(token)};
            materials.push_back(acul::move(material));
            ++mat_index;
        }
        else if (mat_index < 0) return;
        else if (token[0] == 'K' || token[0] == 'k')
        {
            if (token[1] == 'a') process_mtl_color_option(token += 3, materials[mat_index].ka);
            else if (token[1] == 'd') process_mtl_color_option(token += 3, materials[mat_index].kd);
            else if (token[1] == 's') process_mtl_color_option(token += 3, materials[mat_index].ks);
            else if (token[1] == 'e')
                materials[mat_index].has_emission = process_mtl_color_option(token += 3, materials[mat_index].ke);
        }
        else if (token[0] == 'N' || (token[0] == 'n' && token[1] != 'o'))
        {
            if (token[1] == 's') acul::stof(token += 3, materials[mat_index].ns);
            else if (token[1] == 'i') acul::stof(token += 3, materials[mat_index].ni);
        }
        else if (strncmp(token, "illum", 5) == 0) acul::stoi(token += 6, materials[mat_index].illum);
        else if (token[0] == 'd' && acul::is_space(token[1])) acul::stof(token += 2, materials[mat_index].d);
        else if (token[0] == 'T')
        {
            if (token[1] == 'r')
            {
                token += 3;
                if (!acul::stof(token, materials[mat_index].tr)) return;
            }
            else if (token[1] == 'f')
            {
                token += 3;
                if (!process_mtl_color_option(token, materials[mat_index].tf)) return;
            }
        }
        else if (strncmp(token, "map_", 4) == 0)
        {
            if (token[4] == 'K')
            {
                if (token[5] == 'a') process_mtl_texture_option(token += 6, materials[mat_index].map_Ka);
                else if (token[5] == 'd') process_mtl_texture_option(token += 6, materials[mat_index].map_Kd);
                else if (token[5] == 's') process_mtl_texture_option(token += 6, materials[mat_index].map_Ks);
                else if (token[5] == 'e') process_mtl_texture_option(token += 6, materials[mat_index].map_Ke);
            }
            else if (token[5] == 'N' && token[6] == 's')
                process_mtl_texture_option(token += 6, materials[mat_index].map_Ns);
            else if (token[5] == 'd') process_mtl_texture_option(token += 6, materials[mat_index].map_d);
            else if (token[5] == 'T' && token[6] == 'r')
                process_mtl_texture_option(token += 6, materials[mat_index].map_Tr);
            else if (strncmp(token, "map_bump", 8) == 0)
                process_mtl_texture_option(token += 9, materials[mat_index].map_bump);
            else if (token[4] == 'P') /// PBR workflow
            {
                if (token[5] == 'r') process_mtl_texture_option(token += 6, materials[mat_index].map_Pr);
                else if (token[5] == 'm') process_mtl_texture_option(token += 6, materials[mat_index].map_Pm);
                else if (token[5] == 's') process_mtl_texture_option(token += 6, materials[mat_index].map_Ps);
            }
        }
        else if (strncmp(token, "bump", 4) == 0) process_mtl_texture_option(token += 5, materials[mat_index].map_bump);
        else if (strncmp(token, "disp", 4) == 0) process_mtl_texture_option(token += 5, materials[mat_index].disp);
        else if (strncmp(token, "decal", 5) == 0) process_mtl_texture_option(token += 6, materials[mat_index].decal);
        else if (token[0] == 'P' || token[0] == 'p') /// PBR workflow
        {
            if (token[1] == 'r') acul::stof(token += 3, materials[mat_index].pr);
            else if (token[1] == 'm') acul::stof(token += 3, materials[mat_index].pm);
            else if (token[1] == 's') acul::stof(token += 3, materials[mat_index].ps);
            else if (token[1] == 'c')
            {
                if (acul::is_space(token[2])) acul::stof(token += 3, materials[mat_index].pc);
                else if (token[2] == 'r') acul::stof(token += 4, materials[mat_index].pcr);
            }
        }
        else if (strncmp(token, "aniso", 5) == 0)
        {
            if (acul::is_space(token[5])) acul::stof(token += 6, materials[mat_index].aniso);
            else if (token[5] == 'r') acul::stof(token += 7, materials[mat_index].anisor);
        }
        else if (strncmp(token, "norm", 4) == 0) process_mtl_texture_option(token += 5, materials[mat_index].norm);
    }

} // namespace aecl::scene::obj