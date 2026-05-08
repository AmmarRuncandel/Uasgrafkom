#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

#include <filesystem>
#include <string>

// =============================================================================
// Shader.h
// Kelas pembantu untuk membaca, mengompilasi, dan mengelola program GLSL.
// Mendukung Vertex Shader dan Fragment Shader standar OpenGL 3.3 Core.
// =============================================================================

class Shader {
public:
    // ID program OpenGL yang dihasilkan setelah linking berhasil.
    GLuint id = 0;

    // Konstruktor: membaca file .vert dan .frag dari filesystem,
    // lalu mengompilasi dan me-link menjadi satu program shader.
    Shader(const std::filesystem::path& vertexPath,
           const std::filesystem::path& fragmentPath);

    // Destruktor: membebaskan resource OpenGL secara otomatis (anti memory leak).
    ~Shader();

    // Nonaktifkan copy agar resource OpenGL tidak ter-double-free.
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    // Izinkan move semantics agar bisa disimpan di std::vector/container.
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    // Mengaktifkan (bind) program shader ini untuk digunakan pada render call berikutnya.
    void use() const;

    // -------------------------------------------------------------------------
    // Metode-metode setter untuk Uniform Variables di GLSL.
    // Uniform adalah cara C++ mengirim data (matriks, vektor, dll.) ke GPU.
    // -------------------------------------------------------------------------
    void setBool(const std::string& name, bool value) const;
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setVec3(const std::string& name, float x, float y, float z) const;
    void setMat4(const std::string& name, const glm::mat4& mat) const;

private:
    // Fungsi internal: membaca isi file teks dari path yang diberikan.
    static std::string readFile(const std::filesystem::path& path);

    // Fungsi internal: mengompilasi satu shader (vertex atau fragment).
    // Mencetak error log ke stderr jika kompilasi gagal.
    static GLuint compileShader(GLenum type, const std::string& source);

    // Fungsi internal: memeriksa status linking program dan mencetak error.
    static void checkLinkErrors(GLuint program);
};
