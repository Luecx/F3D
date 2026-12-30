#pragma once

#include "../math/mat.h"
#include "gl_data.h"
#include "texture_data.h"

#include <map>
#include <string>
#include <unordered_set>

/**
 * @brief Shader program that is built from files.
 *
 * Usage: `vertex_file(...).fragment_file(...).compile()`, then check is_created(). Files may use
 * `#include "other.glsl"`, relative to their own directory. Every file is included at most once.
 * Concrete shaders derive from this class and offer functions for their uniforms.
 */
class ShaderProgram : public GLData {
    public:
    ShaderProgram();

    ShaderProgram& vertex_file(const std::string& file);
    ShaderProgram& fragment_file(const std::string& file);
    ShaderProgram& geometry_file(const std::string& file);
    ShaderProgram& tess_control_file(const std::string& file);
    ShaderProgram& tess_eval_file(const std::string& file);

    /// Has to be the only file of its program.
    ShaderProgram& compute_file(const std::string& file);

    /// Adds `#define name value` to all files, so that C++ and GLSL share one constant.
    ShaderProgram& define(const std::string& name, int value);

    /// Compiles and links all files. Errors are logged, see is_created().
    ShaderProgram& compile();

    /// True once compiling and linking succeeded.
    bool is_created() const {
        return created_;
    }

    void start() const {
        bind();
    }
    void stop() const {
        unbind();
    }

    void bind() const override;
    void unbind() const override;

    /// Starts groups of the active compute shader. Everything after it sees what they write into storage buffers.
    void dispatch(int groups) const;

    protected:
    /// Called after linking. Override it to look up uniforms.
    virtual void get_all_uniform_locations() {}

    /// Called before linking. Override it to bind attributes.
    virtual void bind_attributes() {}

    /// Called after linking while the program is active. Override it to assign texture units.
    virtual void connect_all_texture_units() {}

    int          get_uniform_location(const std::string& name) const;

    void         load_float(int location, float value) const;
    void         load_int(int location, int value) const;
    void         load_bool(int location, bool value) const;
    void         load_vector(int location, const Vec2f& vector) const;
    void         load_vector(int location, const Vec3f& vector) const;
    void         load_vector(int location, const Vec4f& vector) const;
    void         load_matrix(int location, const Mat4f& matrix) const;

    /// Sets a sampler that is declared with `layout(bindless_sampler)`.
    void load_texture(int location, const TextureData& texture) const;

    private:
    GLuint                             load_shader(GLenum type, const std::string& file) const;
    std::string                        read_source(const std::string& file, std::unordered_set<std::string>& visited, bool& ok) const;
    std::string                        insert_defines(const std::string& source) const;

    std::map<GLenum, std::string>      files_;
    std::map<std::string, std::string> defines_;
    bool                               created_ {false};
};
