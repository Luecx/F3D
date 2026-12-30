#pragma once

#include "../gldata/index_buffer_data.h"
#include "../gldata/vao_data.h"
#include "../gldata/vbo_data.h"
#include "draw_count.h"
#include "draw_range.h"
#include "mesh_geometry.h"

#include <cstdint>
#include <vector>

/** @brief All GL objects of a mesh. */
class MeshBuffers {
    public:
    static constexpr GLuint POSITION_ATTRIBUTE = 0;
    static constexpr GLuint NORMAL_ATTRIBUTE   = 1;
    static constexpr GLuint UV_ATTRIBUTE       = 2;
    static constexpr GLuint SLOT_ATTRIBUTE     = 3;
    static constexpr GLuint OCCLUSION_ATTRIBUTE = 4;

    MeshBuffers(const MeshGeometry& geometry, const std::vector<std::uint32_t>& indices);

    DrawCount draw(const DrawRange& range, int instance_count, Primitive primitive) const;

    private:
    VBOData         positions_;
    VBOData         normals_;
    VBOData         uvs_;
    VBOData         slots_;
    VBOData         occlusion_;
    IndexBufferData indices_;
    VAOData         vao_;
};
