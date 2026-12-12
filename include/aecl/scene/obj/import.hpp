#pragma once

#include <aecl/symbol_export.h>
#include <oneapi/tbb/concurrent_vector.h>
#include "../import.hpp"


namespace aecl::scene::obj
{
    /**
     * @brief load the scene
     * @return read state result
     **/
    class AECL_CLASS_EXPORT importer : public loader
    {
    public:
        importer(const acul::string &filename) : loader(filename) {};

        AECL_EXPORT ~importer();
        AECL_EXPORT virtual acul::op_result read_source() override;
        AECL_EXPORT virtual void build_geometry() override;
        AECL_EXPORT virtual acul::op_result load_materials() override;

    private:
        struct import_ctx *_ctx;
    };
} // namespace aecl::scene::obj
