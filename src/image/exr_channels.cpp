#include <aecl/image/export.hpp>
#include <cstring>

namespace aecl::image::openexr
{
    bool save_channels(const acul::string &path, params &op, const acul::string &view,
                       const acul::hashmap<acul::string, acul::string> &attributes)
    {
        if (!op.composition || op.images.empty() || op.images.size() != op.composition->layers.size())
        {
            op.error = "Missing EXR channel layout";
            return false;
        }
        const auto &first = op.images.front();
        OIIO::ImageSpec spec;
        spec.width = spec.full_width = first.width;
        spec.height = spec.full_height = first.height;
        spec.format = OIIO::TypeDesc::FLOAT;
        spec.attribute("compression", "zip");
        for (const auto &[name, value] : attributes) spec.attribute(name.c_str(), value.c_str());
        size_t stride = 0;
        for (size_t i = 0; i < op.images.size(); ++i)
        {
            const auto &image = op.images[i];
            const auto &layer = op.composition->layers[i].name;
            const auto type = umbf_format_to_oiio(image.format);
            if (!image.pixels || !image.width || !image.height || image.width != first.width ||
                image.height != first.height || image.channels.empty() || layer.empty() ||
                (type != OIIO::TypeDesc::UINT && type != OIIO::TypeDesc::FLOAT && type != OIIO::TypeDesc::HALF))
            {
                op.error = "Invalid EXR layer extent or channel format";
                return false;
            }
            const auto prefix = view.empty() ? layer : view + "." + layer;
            for (const auto &channel : image.channels)
            {
                spec.channelnames.emplace_back((prefix + "." + channel).c_str());
                spec.channelformats.push_back(type);
                stride += type.size();
            }
        }
        spec.nchannels = int(spec.channelnames.size());
        auto file = OIIO::ImageOutput::create(path.c_str());
        if (!file || !file->open(path.c_str(), spec))
        {
            op.error = (file ? file->geterror() : OIIO::geterror()).c_str();
            return false;
        }
        // Keep only one interleaved row. Native writes preserve every UINT and FLOAT ID bit.
        acul::vector<u8> row;
        row.resize(stride * first.width);
        for (u32 y = 0; y < first.height; ++y)
        {
            size_t offset = 0;
            for (const auto &image : op.images)
            {
                const size_t bytes = image.channels.size() * image.format.bytes_per_channel;
                auto *src = static_cast<const u8 *>(image.pixels) + size_t(y) * first.width * bytes;
                for (u32 x = 0; x < first.width; ++x)
                    std::memcpy(row.data() + x * stride + offset, src + x * bytes, bytes);
                offset += bytes;
            }
            if (!file->write_scanline(y, 0, OIIO::TypeDesc::UNKNOWN, row.data()))
            {
                op.error = file->geterror().c_str();
                return false;
            }
        }
        if (file->close()) return true;
        op.error = file->geterror().c_str();
        return false;
    }
} // namespace aecl::image::openexr
