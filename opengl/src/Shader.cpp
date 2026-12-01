#include "Shader.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
std::string readFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Could not open shader: " + path);
    std::ostringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

GLuint compile(GLenum type, const std::string& source, const std::string& path)
{
    GLuint shader = glCreateShader(type);
    const char* text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<std::size_t>(length) + 1, '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("Shader compilation failed (" + path + "):\n" + log.data());
    }
    return shader;
}
}

Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath)
{
    const GLuint vertex = compile(GL_VERTEX_SHADER, readFile(vertexPath), vertexPath);
    GLuint fragment = 0;
    try {
        fragment = compile(GL_FRAGMENT_SHADER, readFile(fragmentPath), fragmentPath);
        program_ = glCreateProgram();
        glAttachShader(program_, vertex);
        glAttachShader(program_, fragment);
        glLinkProgram(program_);
        GLint ok = GL_FALSE;
        glGetProgramiv(program_, GL_LINK_STATUS, &ok);
        if (!ok) {
            GLint length = 0;
            glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &length);
            std::vector<char> log(static_cast<std::size_t>(length) + 1, '\0');
            glGetProgramInfoLog(program_, length, nullptr, log.data());
            throw std::runtime_error("Shader linking failed:\n" + std::string(log.data()));
        }
    } catch (...) {
        glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);
        if (program_) glDeleteProgram(program_);
        program_ = 0;
        throw;
    }
    glDetachShader(program_, vertex);
    glDetachShader(program_, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

Shader::~Shader() { if (program_) glDeleteProgram(program_); }
Shader::Shader(Shader&& other) noexcept : program_(other.program_) { other.program_ = 0; }
Shader& Shader::operator=(Shader&& other) noexcept
{
    if (this != &other) {
        if (program_) glDeleteProgram(program_);
        program_ = other.program_;
        other.program_ = 0;
    }
    return *this;
}
void Shader::use() const { glUseProgram(program_); }
GLint Shader::uniform(const char* name) const { return glGetUniformLocation(program_, name); }
