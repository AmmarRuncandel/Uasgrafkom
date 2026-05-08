#include "Shader.h"

#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

// =============================================================================
// Shader.cpp
// Implementasi kelas Shader:
//   - Membaca file GLSL dari disk
//   - Mengompilasi Vertex dan Fragment Shader
//   - Meng-link keduanya menjadi satu program OpenGL
//   - Menyediakan metode setter untuk semua tipe uniform yang dipakai simulasi
// =============================================================================

// -----------------------------------------------------------------------------
// Konstruktor: baca file → kompilasi → link → hapus shader sementara
// -----------------------------------------------------------------------------
Shader::Shader(const std::filesystem::path& vertexPath,
               const std::filesystem::path& fragmentPath)
{
    // Langkah 1: Baca source code GLSL dari file.
    const std::string vertSource = readFile(vertexPath);
    const std::string fragSource = readFile(fragmentPath);

    if (vertSource.empty()) {
        std::cerr << "[Shader] GAGAL membaca vertex shader: "
                  << vertexPath.string() << "\n";
        return;
    }
    if (fragSource.empty()) {
        std::cerr << "[Shader] GAGAL membaca fragment shader: "
                  << fragmentPath.string() << "\n";
        return;
    }

    // Langkah 2: Kompilasi masing-masing shader stage.
    const GLuint vertex   = compileShader(GL_VERTEX_SHADER,   vertSource);
    const GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragSource);

    // Langkah 3: Link kedua shader menjadi satu program yang bisa dipakai GPU.
    id = glCreateProgram();
    glAttachShader(id, vertex);
    glAttachShader(id, fragment);
    glLinkProgram(id);
    checkLinkErrors(id);

    // Langkah 4: Setelah linking, shader stage individual tidak diperlukan lagi.
    // Hapus untuk menghindari memory leak di sisi driver GPU.
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

// -----------------------------------------------------------------------------
// Destruktor: hapus program OpenGL dari GPU saat objek dihancurkan.
// -----------------------------------------------------------------------------
Shader::~Shader() {
    if (id != 0) {
        glDeleteProgram(id);
        id = 0;
    }
}

// -----------------------------------------------------------------------------
// Move Constructor: transfer kepemilikan resource (id) ke objek baru,
// set id lama ke 0 agar destruktornya tidak menghapus program yang berpindah.
// -----------------------------------------------------------------------------
Shader::Shader(Shader&& other) noexcept : id(other.id) {
    other.id = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (id != 0) {
            glDeleteProgram(id);
        }
        id       = other.id;
        other.id = 0;
    }
    return *this;
}

// -----------------------------------------------------------------------------
// use(): aktifkan program ini agar semua draw call berikutnya menggunakannya.
// -----------------------------------------------------------------------------
void Shader::use() const {
    glUseProgram(id);
}

// -----------------------------------------------------------------------------
// Setter Uniform - setiap fungsi mencari lokasi uniform berdasarkan nama string.
// glGetUniformLocation mengembalikan -1 jika nama tidak ditemukan (bukan error fatal).
// -----------------------------------------------------------------------------

void Shader::setBool(const std::string& name, bool value) const {
    glUniform1i(glGetUniformLocation(id, name.c_str()), static_cast<int>(value));
}

void Shader::setInt(const std::string& name, int value) const {
    glUniform1i(glGetUniformLocation(id, name.c_str()), value);
}

void Shader::setFloat(const std::string& name, float value) const {
    glUniform1f(glGetUniformLocation(id, name.c_str()), value);
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const {
    glUniform3fv(glGetUniformLocation(id, name.c_str()), 1, glm::value_ptr(value));
}

void Shader::setVec3(const std::string& name, float x, float y, float z) const {
    glUniform3f(glGetUniformLocation(id, name.c_str()), x, y, z);
}

void Shader::setMat4(const std::string& name, const glm::mat4& mat) const {
    // GL_FALSE: matriks sudah dalam format column-major GLM, tidak perlu transpose.
    glUniformMatrix4fv(glGetUniformLocation(id, name.c_str()),
                       1, GL_FALSE, glm::value_ptr(mat));
}

// =============================================================================
// Fungsi-fungsi privat (utilitas internal)
// =============================================================================

// readFile: membuka file dan membaca seluruh isinya ke dalam std::string.
std::string Shader::readFile(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[Shader] Tidak bisa membuka file: " << path.string() << "\n";
        return {};
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

// compileShader: mengompilasi source GLSL dan melaporkan error jika ada.
GLuint Shader::compileShader(GLenum type, const std::string& source) {
    const GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    // Periksa status kompilasi.
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[1024];
        glGetShaderInfoLog(shader, sizeof(infoLog), nullptr, infoLog);
        const char* typeName = (type == GL_VERTEX_SHADER) ? "VERTEX" : "FRAGMENT";
        std::cerr << "[Shader] Kompilasi " << typeName << " gagal:\n"
                  << infoLog << "\n";
    }
    return shader;
}

// checkLinkErrors: memeriksa apakah proses linking program berhasil.
void Shader::checkLinkErrors(GLuint program) {
    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[1024];
        glGetProgramInfoLog(program, sizeof(infoLog), nullptr, infoLog);
        std::cerr << "[Shader] Linking program gagal:\n" << infoLog << "\n";
    }
}
