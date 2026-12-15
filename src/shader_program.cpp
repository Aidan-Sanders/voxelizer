#include "shader_program.hpp"

#include <glad/gl.h> 
#include <fstream>
#include <iostream>
#include <sstream>

shader_program::shader_program() = default;

shader_program::shader_program(const std::string& vertexShader, const std::string& fragmentShader) {
    load_from_strings(vertexShader, fragmentShader);
}

shader_program::shader_program(const char* vertexShaderFile, const char* fragmentShaderFile) {
    load_from_files(vertexShaderFile, fragmentShaderFile);
}

shader_program::~shader_program() {
    if (program_) glDeleteProgram(program_);
}

shader_program::shader_program(shader_program&& other) noexcept : program_(other.program_) {
    other.program_ = 0;
}

shader_program& shader_program::operator=(shader_program&& other) noexcept {
    if (this != &other) {
        if (program_) glDeleteProgram(program_);
        program_ = other.program_;
        other.program_ = 0;
    }
    return *this;
}

bool shader_program::load_from_strings(const std::string& vertexShader, const std::string& fragmentShader) {
    GLuint vertexShaderHandle = compileShader(vertexShader, GL_VERTEX_SHADER);
    GLuint fragmentShaderHandle = compileShader(fragmentShader, GL_FRAGMENT_SHADER);
    if (!vertexShaderHandle || !fragmentShaderHandle) return false;

    program_ = linkProgram(vertexShaderHandle, fragmentShaderHandle);
    glDeleteShader(vertexShaderHandle);
    glDeleteShader(fragmentShaderHandle);
    return program_ != 0;
}

bool shader_program::load_from_files(const char* vertexShaderFile, const char* fragmentShaderFile) {
    auto vertexShader = read_file(vertexShaderFile);
    auto fragmentShader = read_file(fragmentShaderFile);
    if (vertexShader.empty() || fragmentShader.empty()) return false;
    return load_from_strings(vertexShader, fragmentShader);
}

void shader_program::reload_from_files(const char* vertexShaderFile, const char* fragmentShaderFile) {
    shader_program newProgram(vertexShaderFile, fragmentShaderFile);
    if (newProgram.program_) {
        if (program_) glDeleteProgram(program_);
        program_ = newProgram.program_;
        newProgram.program_ = 0;
    }
}

GLuint shader_program::get_handle() const {
    return program_;
}

void shader_program::use() const {
    glUseProgram(program_);
}

void shader_program::unuse() const {
    glUseProgram(0);
}

GLuint shader_program::compileShader(const std::string& source, GLenum shaderType) {
    GLuint shader = glCreateShader(shaderType);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint status;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status != GL_TRUE) {
        char log[2048];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "ERROR: Shader compilation failed (" << shaderType << ")\n" << log << std::endl;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint shader_program::linkProgram(GLuint vertexShader, GLuint fragmentShader) {
    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    GLint status;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    if (status != GL_TRUE) {
        char log[2048];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::cerr << "ERROR: Program linking failed\n" << log << std::endl;
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

std::string shader_program::read_file(const char* filename) {
    std::ifstream file(filename);
    if (!file) {
        std::cerr << "ERROR: Could not open file " << filename << std::endl;
        return "";
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}
