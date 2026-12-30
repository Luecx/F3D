#include "shader_program.h"

#include "../logging/logging.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace {

void delete_program(GLuint id) {
    glDeleteProgram(id);
}

std::string shader_log(GLuint shader) {
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    std::vector<char> text(static_cast<std::size_t>(length) + 1, '\0');
    glGetShaderInfoLog(shader, length, nullptr, text.data());
    return text.data();
}

std::string program_log(GLuint program) {
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    std::vector<char> text(static_cast<std::size_t>(length) + 1, '\0');
    glGetProgramInfoLog(program, length, nullptr, text.data());
    return text.data();
}

}    // namespace

ShaderProgram::ShaderProgram()
    : GLData(glCreateProgram(), delete_program) {}

ShaderProgram& ShaderProgram::vertex_file(const std::string& file) {
    files_[GL_VERTEX_SHADER] = file;
    return *this;
}

ShaderProgram& ShaderProgram::fragment_file(const std::string& file) {
    files_[GL_FRAGMENT_SHADER] = file;
    return *this;
}

ShaderProgram& ShaderProgram::geometry_file(const std::string& file) {
    files_[GL_GEOMETRY_SHADER] = file;
    return *this;
}

ShaderProgram& ShaderProgram::tess_control_file(const std::string& file) {
    files_[GL_TESS_CONTROL_SHADER] = file;
    return *this;
}

ShaderProgram& ShaderProgram::tess_eval_file(const std::string& file) {
    files_[GL_TESS_EVALUATION_SHADER] = file;
    return *this;
}

ShaderProgram& ShaderProgram::compute_file(const std::string& file) {
    files_[GL_COMPUTE_SHADER] = file;
    return *this;
}

ShaderProgram& ShaderProgram::define(const std::string& name, int value) {
    defines_[name] = std::to_string(value);
    return *this;
}

ShaderProgram& ShaderProgram::compile() {
    if (created_) {
        return *this;
    }

    std::vector<GLuint> shaders;
    bool                compiled = true;
    for (const auto& [type, file] : files_) {
        const GLuint shader = load_shader(type, file);
        if (shader == 0) {
            compiled = false;
        } else {
            glAttachShader(id(), shader);
            shaders.push_back(shader);
        }
    }

    if (compiled) {
        bind_attributes();
        glLinkProgram(id());

        GLint linked = GL_FALSE;
        glGetProgramiv(id(), GL_LINK_STATUS, &linked);
        created_ = linked == GL_TRUE;
        if (!created_) {
            logging::log(logging::RENDER, logging::ERROR, "Failed to link shader " + files_.begin()->second + ":\n" + program_log(id()));
        }
    }

    // The linked program keeps what it needs.
    for (const GLuint shader : shaders) {
        glDetachShader(id(), shader);
        glDeleteShader(shader);
    }

    if (created_) {
        get_all_uniform_locations();
        start();
        connect_all_texture_units();
        stop();
    }
    return *this;
}

void ShaderProgram::bind() const {
    glUseProgram(created_ ? id() : 0);
}

void ShaderProgram::unbind() const {
    glUseProgram(0);
}

void ShaderProgram::dispatch(int groups) const {
    glDispatchCompute(static_cast<GLuint>(groups), 1, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

int ShaderProgram::get_uniform_location(const std::string& name) const {
    const int location = glGetUniformLocation(id(), name.c_str());
    if (location == -1) {
        logging::log(logging::RENDER, logging::WARNING, "Uniform " + name + " is unused or missing");
    }
    return location;
}

void ShaderProgram::load_float(int location, float value) const {
    glProgramUniform1f(id(), location, value);
}

void ShaderProgram::load_int(int location, int value) const {
    glProgramUniform1i(id(), location, value);
}

void ShaderProgram::load_bool(int location, bool value) const {
    glProgramUniform1i(id(), location, value ? 1 : 0);
}

void ShaderProgram::load_vector(int location, const Vec2f& vector) const {
    glProgramUniform2fv(id(), location, 1, vector.value_ptr());
}

void ShaderProgram::load_vector(int location, const Vec3f& vector) const {
    glProgramUniform3fv(id(), location, 1, vector.value_ptr());
}

void ShaderProgram::load_vector(int location, const Vec4f& vector) const {
    glProgramUniform4fv(id(), location, 1, vector.value_ptr());
}

void ShaderProgram::load_matrix(int location, const Mat4f& matrix) const {
    // Mat4f is stored row by row, OpenGL expects columns
    glProgramUniformMatrix4fv(id(), location, 1, GL_TRUE, matrix.value_ptr());
}

void ShaderProgram::load_texture(int location, const TextureData& texture) const {
    glProgramUniformHandleui64ARB(id(), location, texture.handle());
}

GLuint ShaderProgram::load_shader(GLenum type, const std::string& file) const {
    std::unordered_set<std::string> visited;
    bool                            ok     = true;
    const std::string               source = insert_defines(read_source(file, visited, ok));
    if (!ok) {
        return 0;
    }

    const char*  text   = source.c_str();
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        logging::log(logging::RENDER, logging::ERROR, "Failed to compile shader " + file + ":\n" + shader_log(shader));
        glDeleteShader(shader);
        return 0;
    }
    logging::log(logging::RENDER, logging::INFO, "Compiled shader " + file);
    return shader;
}

std::string ShaderProgram::read_source(const std::string& file, std::unordered_set<std::string>& visited, bool& ok) const {
    namespace fs        = std::filesystem;
    const fs::path path = fs::weakly_canonical(file);
    if (!visited.insert(path.string()).second) {
        return "";
    }

    std::ifstream stream(path);
    if (!stream) {
        logging::log(logging::RENDER, logging::ERROR, "Shader file not found: " + path.string());
        ok = false;
        return "";
    }

    std::ostringstream result;
    std::string        line;
    while (std::getline(stream, line)) {
        if (line.rfind("#include", 0) != 0) {
            result << line << '\n';
            continue;
        }
        const auto begin = line.find_first_of("\"<");
        const auto end   = line.find_last_of("\">");
        if (begin == std::string::npos || end <= begin) {
            logging::log(logging::RENDER, logging::ERROR, "Malformed include in " + path.string() + ": " + line);
            ok = false;
            continue;
        }
        result << read_source((path.parent_path() / line.substr(begin + 1, end - begin - 1)).string(), visited, ok);
    }
    return result.str();
}

std::string ShaderProgram::insert_defines(const std::string& source) const {
    // #version must stay the first directive
    const auto version  = source.find("#version");
    const auto line_end = version == std::string::npos ? std::string::npos : source.find('\n', version);
    if (line_end == std::string::npos) {
        return source;
    }
    std::string defines;
    for (const auto& [name, value] : defines_) {
        defines += "#define " + name + " " + value + "\n";
    }
    return source.substr(0, line_end + 1) + defines + source.substr(line_end + 1);
}
