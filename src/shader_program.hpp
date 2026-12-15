#ifndef SHADER_PROGRAM_HPP
#define SHADER_PROGRAM_HPP

//using GLuint = unsigned int;
#include <glad/gl.h>
#include <string>

class shader_program {
public:
    shader_program();
    shader_program(const std::string& vertexShader, const std::string& fragmentShader);
    shader_program(const char* vertexShaderFile, const char* fragmentShaderFile);
    ~shader_program();

    shader_program(const shader_program&) = delete;
    shader_program& operator=(const shader_program&) = delete;
    shader_program(shader_program&& other) noexcept;
    shader_program& operator=(shader_program&& other) noexcept;

    bool load_from_strings(const std::string& vertexShader, const std::string& fragmentShader);
    bool load_from_files(const char* vertexShaderFile, const char* fragmentShaderFile);
    void reload_from_files(const char* vertexShaderFile, const char* fragmentShaderFile);

    GLuint get_handle() const;
    void use() const;
    void unuse() const;

private:
    GLuint program_ = 0;

    static GLuint compileShader(const std::string& source, GLenum shaderType);
    static GLuint linkProgram(GLuint vertexShader, GLuint fragmentShader);
    static std::string read_file(const char* filename);
};

#endif // SHADER_PROGRAM_HPP
