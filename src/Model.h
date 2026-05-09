#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <assimp/scene.h>

#include <filesystem>
#include <string>
#include <vector>

// Forward declaration agar tidak perlu include Shader.h di sini secara penuh.
class Shader;

// =============================================================================
// Model.h
// Kelas ModelLoader menggunakan pustaka Assimp untuk:
//   1. Membaca file .obj (dan format 3D lain yang didukung Assimp).
//   2. Memuat setiap Mesh beserta material/teksturnya ke dalam VBO/VAO OpenGL.
//   3. Menyediakan metode draw() untuk merender seluruh model dalam satu panggilan.
//
// Arsitektur:
//   Model (1) ---memiliki banyak---> Mesh (n) ---memiliki banyak---> Texture (m)
// =============================================================================

// -----------------------------------------------------------------------------
// Struktur data untuk satu verteks (posisi + normal + koordinat UV).
// Digunakan saat membangun VBO.
// -----------------------------------------------------------------------------
struct Vertex {
    glm::vec3 position;   // Koordinat XYZ di ruang objek
    glm::vec3 normal;     // Vektor normal untuk pencahayaan
    glm::vec2 texCoords;  // Koordinat UV untuk pemetaan tekstur
};

// -----------------------------------------------------------------------------
// Struktur data untuk satu tekstur yang sudah dimuat ke GPU.
// Menyimpan ID OpenGL dan tipe tekstur (diffuse, specular, dll.).
// -----------------------------------------------------------------------------
struct Texture {
    GLuint id;            // ID OpenGL yang dihasilkan glGenTextures
    std::string type;     // "texture_diffuse" atau "texture_specular"
    std::string path;     // Path file asli, dipakai untuk de-duplikasi
};

// -----------------------------------------------------------------------------
// Mesh: unit terkecil yang bisa di-render.
// Satu Model bisa terdiri dari banyak Mesh (misal: badan panci + gagang panci).
// -----------------------------------------------------------------------------
class Mesh {
public:
    std::vector<Vertex>   vertices;
    std::vector<GLuint>   indices;
    std::vector<Texture>  textures;

    // VAO, VBO, EBO untuk mesh ini. Dikelola secara internal.
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;

    Mesh(std::vector<Vertex>  vertices,
         std::vector<GLuint>  indices,
         std::vector<Texture> textures);

    // Destruktor membebaskan resource OpenGL.
    ~Mesh();

    // Nonaktifkan copy untuk mencegah double-free resource OpenGL.
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    // Izinkan move.
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    // Mengikat tekstur ke unit yang sesuai dan merender mesh ini.
    // Shader harus sudah di-bind (shader.use()) sebelum memanggil draw().
    void draw(const Shader& shader) const;

private:
    // Menginisialisasi VAO, VBO, EBO dengan data vertices dan indices.
    void setupMesh();
};

// -----------------------------------------------------------------------------
// Model: representasi lengkap satu file .obj.
// Memuat semua mesh dan mengelola cache tekstur agar tidak ada tekstur
// yang dimuat lebih dari sekali ke GPU.
// -----------------------------------------------------------------------------
class Model {
public:
    // Konstruktor: langsung memuat model dari path yang diberikan.
    // Jika file tidak ditemukan, mencetak error ke stderr.
    explicit Model(const std::filesystem::path& path);

    // Merender seluruh mesh yang terkandung dalam model.
    void draw(const Shader& shader) const;

    // Mengembalikan true jika model berhasil dimuat.
    bool isLoaded() const { return loaded_; }

    // Akses langsung ke kumpulan mesh (untuk render selektif, misal hanya mesh[0]).
    const std::vector<Mesh>& getMeshes() const { return meshes_; }

private:
    std::vector<Mesh>    meshes_;        // Kumpulan mesh hasil parsing Assimp
    std::filesystem::path directory_;    // Direktori file model, dipakai untuk resolve tekstur
    std::vector<Texture> texturesLoaded_; // Cache tekstur untuk menghindari duplikasi
    bool loaded_ = false;

    // Rekursif memproses setiap node di dalam scene graph Assimp.
    void processNode(aiNode* node, const aiScene* scene);

    // Mengonversi aiMesh Assimp menjadi objek Mesh kita.
    Mesh processMesh(aiMesh* mesh, const aiScene* scene);

    // Memuat tekstur dari material Assimp.
    // Mengecek cache texturesLoaded_ untuk menghindari upload duplikat ke GPU.
    std::vector<Texture> loadMaterialTextures(aiMaterial* mat,
                                              aiTextureType type,
                                              const std::string& typeName);

    // Fungsi utilitas: membaca file gambar via stb_image dan meng-upload ke GPU.
    // Mengembalikan ID tekstur OpenGL.
    static GLuint loadTextureFromFile(const std::filesystem::path& path);
};
