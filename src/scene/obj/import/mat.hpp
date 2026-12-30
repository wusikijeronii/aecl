#pragma once

#include <acul/string/string.hpp>
#include <acul/vector.hpp>
#include <amal/vector.hpp>

namespace aecl::scene::obj
{
    // MTL texture parameters
    struct texture_option
    {
        acul::string path; // path to the texture
        /**
         * @brief the blendu option turns texture blending in the horizontal direction
            (u direction) on or off.  the default is on.
        **/
        bool blendu{true};
        /**
         * @brief the blendv option turns texture blending in the vertical direction
         *  (v direction) on or off.  the default is on.
         */
        bool blendv{true};
        /**
         *  the boost option increases the sharpness, or clarity. if you render animations with boost,
         *you may experience some texture crawling.
         *
         * value is any non-negative f32ing point value representing the
         * degree of increased clarity; the greater the value, the greater the
         * clarity.  you should start with a boost value of no more than 1 or 2 and
         * increase the value as needed. note that larger values have more
         * potential to introduce texture crawling when animated.
         **/
        f32 boost{0};
        /**
         *  the mm option modifies the range over which scalar or color texture
         * values may vary.  this has an effect only during rendering and does not
         * change the file. it uses two values: base and gain.
         *
         *  "base" adds a base value to the texture values.  A positive value makes
         * everything brighter; a negative value makes everything dimmer.  the
         * default is 0; the range is unlimited.
         *
         *  "gain" expands the range of the texture values.  increasing the number
         * increases the contrast.  the default is 1; the range is unlimited.
         */
        amal::vec2 mm{0.0f, 1.0f};
        /**
         * the option offsets the position of the texture map on the surface by
         * shifting the position of the map origin.  the default is 0, 0, 0.
         *
         * "u" is the value for the horizontal direction of the texture
         *
         * "v" is an optional argument.
         * "v" is the value for the vertical direction of the texture.
         *
         * "w" is an optional argument.
         * "w" is the value used for the depth of a 3D texture.
         */
        amal::vec3 offset{0.0f, 0.0f, 0.0f};
        /**
         * the option scales the size of the texture pattern on the textured
         * surface by expanding or shrinking the pattern.  the default is 1, 1, 1.
         *
         * "u" is the value for the horizontal direction of the texture
         *
         * "v" is an optional argument.
         * "v" is the value for the vertical direction of the texture.
         *
         * "w" is an optional argument.
         * "w" is a value used for the depth of a 3D texture.
         * "w" is a value used for the amount of tessellation of the displacement map.
         */
        amal::vec3 scale{1.0f, 1.0f, 1.0f};
        /**
         * the option turns on turbulence for textures. adding turbulence to a
         * texture along a specified direction adds variance to the original image
         * and allows a simple image to be repeated over a larger area without
         * noticeable tiling effects.
         *
         * turbulence also lets you use a 2D image as if it were a solid texture,
         * similar to 3D procedural textures like marble and granite.
         *
         * "u" is the value for the horizontal direction of the texture
         * turbulence.
         *
         * "v" is an optional argument.
         * "v" is the value for the vertical direction of the texture turbulence.
         *
         * "w" is an optional argument.
         * "w" is a value used for the depth of the texture turbulence.
         *
         * by default, the turbulence for every texture map used in a material is
         * uvw = (0,0,0).  this means that no turbulence will be applied and the 2D
         * texture will behave normally.
         *
         * only when you raise the turbulence values above zero will you see the
         * effects of turbulence.
         */
        amal::vec3 turbulence{0.0f, 0.0f, 0.0f};
        /**
         * the option specifies the resolution of texture created when an
         * image is used.  the default texture size is the largest power of two
         * that does not exceed the original image size.
         *
         * if the source image is an exact power of 2, the texture cannot be built
         * any larger.  if the source image size is not an exact power of 2, you
         * can specify that the texture be built at the next power of 2 greater
         * than the source image size.
         *
         * the original image should be square, otherwise, it will be scaled to
         * fit the closest square size that is not larger than the original.
         * scaling reduces sharpness.
         */
        int resolution{0};
        /**
         * the -clamp option turns clamping on or off.  when clamping is on,
         * textures are restricted to 0-1 in the uvw range.  the default is off.
         *
         *  when clamping is turned on, one copy of the texture is mapped onto the
         * surface, rather than repeating copies of the original texture across the
         * surface of a polygon, which is the default.  outside of the origin
         * texture, the underlying material is unchanged.
         *
         *  A postage stamp on an envelope or a label on a can of soup is an
         * example of a texture with clamping turned on.  A tile floor or a
         * sidewalk is an example of a texture with clamping turned off.
         *
         * two-dimensional textures are clamped in the u and v dimensions; 3D
         * procedural textures are clamped in the u, v, and w dimensions.
         **/
        bool clamp{false};
        /**
         *  the option specifies a bump multiplier. you can use it only with
         *  the "bump" statement.  values stored with the texture or procedural
         *  texture file are multiplied by this value before they are applied to the
         *  surface.
         *
         *  the value can be positive or negative. extreme bump multipliers may cause odd visual results
         * because only the surface normal is perturbed and the surface position does not change. for
         * best results, use values between 0 and 1.
         */
        f32 bump_intensity{1.0f};
        /**
         * the imfchan option specifies the channel used to create a scalar or
         * bump texture.  scalar textures are applied to:
         *
         * transparency
         * specular exponent
         * decal
         * displacement
         *
         * the channel choices are:
         *
         * r specifies the red channel.
         * g specifies the green channel.
         * b specifies the blue channel.
         * m specifies the matte channel.
         * l specifies the luminance channel.
         * z specifies the z-depth channel.
         *
         * the default for bump and scalar textures is "l" (luminance), unless you
         * are building a decal.  in that case, the default is "m" (matte).
         **/
        char imfchan{0};

        acul::string type;
    };

    struct color_option
    {
        enum class type
        {
            rgb,
            xyz
        };
        enum type type
        {
            type::rgb
        };
        amal::vec3 value{1.0f, 1.0f, 1.0f};
    };

    // OBJ material in accoring MTL file format specification
    struct material
    {
        /**
         * @brief material name
         */
        acul::string name;

        /**
         * @brief specifies ambient color, to account for light that is scattered about
         * the entire scene using values between 0 and 1 for the RGB components
         */
        color_option ka;
        /**
         * @brief specifies diffuse color, which typically contributes most of the color
         * to an object
         */
        color_option kd;
        // specifies specular color, the color seen where the surface is shiny and mirror-like
        color_option ks;
        /**
         * @brief specifies diffuse color, which typically contributes most of the color defines the
         * focus of specular highlights in the material. ns values normally range from 0 to 1000, with a
         * high value resulting in a tight, concentrated highlight.
         */
        f32 ns = 0.0f;
        /**
         * @brief defines the optical density (aka index of refraction) in the current material.
         * the values can range from 0.001 to 10. A value of 1.0 means that light does not
         * bend as it passes through an object.
         */
        f32 ni = 1.5f;
        /**
         * @brief specifies a factor for dissolve, how much this material dissolves into the background.
         * A factor of 1.0 is fully opaque. A factor of 0.0 is completely transparent.
         */
        f32 d = -1.0f;
        /**
         * @brief specifies the transparency of the material as a value between 0.0 and 1.0.
         * tr euqals: 1.0 - d
         */
        f32 tr{0.0f};

        /**
         * the tf statement specifies the transmission filter using RGB/XYZ values.
         *
         * "r g b" are the values for the red, green, and blue components of the
         * atmosphere.  the g and b arguments are optional.  if only r is
         * specified, then g, and b are assumed to be equal to r.  the r g b values
         * are normally in the range of 0.0 to 1.0.  values outside this range
         * increase or decrease the relectivity accordingly.
         *
         */
        color_option tf;
        /**
         * specifies an illumination model, using a numeric value.
         * the value 0 represents the simplest illumination model,
         * relying on the kd for the material modified by a texture map specified in a map_Kd statement
         * if present. the compilers of this resource believe that the choice of illumination model is
         * irrelevant for 3D printing use and is ignored on import by some software applications. for
         * example, the MTL loader in the threejs javascript library appears to ignore illum statements.
         *
         * possible values:
         * 0. color on and ambient off
         * 1. color on and ambient on
         * 2. highlight on
         * 3. reflection on and ray trace on
         * 4. transparency: glass on, reflection: ray trace on
         * 5. reflection: fresnel on and ray trace on
         * 6. transparency: refraction on, reflection: fresnel off and ray trace on
         * 7. transparency: refraction on, reflection: fresnel on and ray trace on
         * 8. reflection on and ray trace off
         * 9. transparency: glass on, reflection: ray trace off
         * 10. casts shadows onto invisible surfaces
         */
        int illum = 2;

        /// PBR workflow
        f32 pr = -1.0f;
        f32 pm = 0.0f;
        f32 ps = 0.0f;
        color_option ke{color_option::type::rgb, amal::vec3(0.0f)};
        bool has_emission = false;
        f32 pc = 0.0f;
        f32 pcr = 0.1f;
        f32 aniso;
        f32 anisor;

        /// textures

        texture_option map_Ka;
        texture_option map_Kd;
        texture_option map_Ks;
        texture_option map_Ns;
        texture_option map_d;
        texture_option map_Tr;
        texture_option map_bump;
        texture_option disp;
        texture_option decal;
        texture_option refl;

        /// PBR workflow
        texture_option map_Pr;
        texture_option map_Pm;
        texture_option map_Ps;
        texture_option map_Ke;
        texture_option norm;
    };

    void parse_mtl_line(const acul::string_view &line, acul::vector<material> &materials, int &mat_index,
                        int line_index);
} // namespace aecl::scene::obj
