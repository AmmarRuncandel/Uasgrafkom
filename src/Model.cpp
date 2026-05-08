#include "Model.h"
#include "Shader.h"

#include <glad/gl.h>

// STB Image hanya boleh di-define SEKALI di seluruh proyek.
// Definisi ini ada di sini agar Model.cpp menjadi "translation unit" yang memuat implementasi stb.
#include <stb_image.h>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <iostream>
#include <utility>

// =============================================================================
// Model.cpp — Implementasi ModelLoader berbasis Assimp
// Alur kerja:
//   1. Assimp::Importer membaca file .obj
//   2. Scene graph diproses rekursif (processNode)
//   3. Tiap aiMesh dikonversi ke Mesh kita (processMesh)
//   4. Tekstur material dimuat dari disk via stb_image (loadTextureFromFile)
//   5. Setiap Mesh membangun VAO/VBO/EBO-nya sendiri (setupMesh)
// =============================================================================

// ============================================================================
// Implementasi Mesh
// ============================================================================

Mesh::Mesh(std::vector<Vertex> vertices,
           std::vector<GLuint> indices,
           std::vector<Texture> textures)
    : vertices(std::move(vertices))
    , indices(std::move(indices))
    , textures(std::move(textures))
{
    setupMesh();
}

Mesh::~Mesh() {
    // Bebaskan resource OpenGL jika VAO masih valid.
    if (vao != 0) {
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ebo);
    }
}

Mesh::Mesh(Mesh&& other) noexcept
    : vertices(std::move(other.vertices))
    , indices(std::move(other.indices))
    , textures(std::move(other.textures))
    , vao(other.vao), vbo(other.vbo), ebo(other.ebo)
{
    // Nol-kan ID di objek sumber agar destruktornya tidak double-free.
    other.vao = other.vbo = other.ebo = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    if (this != &other) {
        if (vao != 0) {
            glDeleteVertexArrays(1, &vao);
            glDeleteBuffers(1, &vbo);
            glDeleteBuffers(1, &ebo);
        }
        vertices = std::move(other.vertices);
        indices  = std::move(other.indices);
        textures = std::move(other.textures);
        vao = other.vao; vbo = other.vbo; ebo = other.ebo;
        other.vao = other.vbo = other.ebo = 0;
    }
    return *this;
}

// setupMesh: menginisialisasi VAO, VBO, EBO dengan data vertex mesh.
// Layout atribut vertex harus sesuai dengan deklarasi "location" di shader:
//   location 0 = position (vec3)
//   location 1 = normal   (vec3)
//   location 2 = texCoords(vec2)
void Mesh::setupMesh() {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);

    // Upload data vertex ke VBO.
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(),
                 GL_STATIC_DRAW);

    // Upload data indeks ke EBO (Element Buffer Object).
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)),
                 indices.data(),
                 GL_STATIC_DRAW);

    // Atribut 0: position (offset 0 dalam struct Vertex).
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, position)));

    // Atribut 1: normal (offset setelah position = 12 byte).
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, normal)));

    // Atribut 2: texCoords (offset setelah position+normal = 24 byte).
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, texCoords)));

    glBindVertexArray(0);
}

// draw: mengikat tekstur ke unit tekstur yang sesuai lalu merender mesh.
// Konvensi penamaan uniform di shader:
//   texture_diffuse1, texture_diffuse2, ...
//   texture_specular1, texture_specular2, ...
void Mesh::draw(const Shader& shader) const {
    unsigned int diffuseIdx  = 1;
    unsigned int specularIdx = 1;

    for (unsigned int i = 0; i < textures.size(); ++i) {
        // Aktifkan unit tekstur ke-i sebelum binding.
        glActiveTexture(GL_TEXTURE0 + i);

        // Bangun nama uniform, misal: "texture_diffuse1"
        std::string uniformName;
        const std::string& type = textures[i].type;
        if (type == "texture_diffuse") {
            uniformName = type + std::to_string(diffuseIdx++);
        } else if (type == "texture_specular") {
            uniformName = type + std::to_string(specularIdx++);
        }

        // Kirim indeks unit tekstur ke shader.
        shader.setInt(uniformName, static_cast<int>(i));
        glBindTexture(GL_TEXTURE_2D, textures[i].id);
    }

    // Render semua segitiga mesh menggunakan EBO.
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES,
                   static_cast<GLsizei>(indices.size()),
                   GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);

    // Kembalikan ke unit tekstur 0 sebagai kebiasaan bersih.
    glActiveTexture(GL_TEXTURE0);
}

// ============================================================================
// Implementasi Model
// ============================================================================

Model::Model(const std::filesystem::path& path) {
    Assimp::Importer importer;

    // Flag post-processing Assimp:
    //   aiProcess_Triangulate      : pastikan semua face adalah segitiga
    //   aiProcess_FlipUVs          : flip UV-Y agar sesuai dengan OpenGL (Y=0 di bawah)
    //   aiProcess_CalcTangentSpace : hitung tangent untuk normal mapping (opsional, disiapkan)
    //   aiProcess_GenNormals       : generate normal jika model tidak memilikinya
    const aiScene* scene = importer.ReadFile(
        path.string(),
        aiProcess_Triangulate |
        aiProcess_FlipUVs     |
        aiProcess_GenNormals
    );

    // Validasi: pastikan scene berhasil dimuat dan tidak ada flag error.
    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
        std::cerr << "[Model] Assimp error: " << importer.GetErrorString() << "\n";
        return;
    }

    // Simpan direktori model untuk resolve path tekstur relatif.
    directory_ = path.parent_path();

    // Mulai traversal rekursif dari root node.
    processNode(scene->mRootNode, scene);
    loaded_ = true;
}

void Model::draw(const Shader& shader) const {
    for (const auto& mesh : meshes_) {
        mesh.draw(shader);
    }
}

// processNode: rekursif memproses setiap node di scene graph Assimp.
// Setiap node bisa memiliki banyak mesh dan banyak child node.
void Model::processNode(aiNode* node, const aiScene* scene) {
    // Proses semua mesh milik node ini.
    for (unsigned int i = 0; i < node->mNumMeshes; ++i) {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        meshes_.push_back(processMesh(mesh, scene));
    }
    // Rekursif ke semua child node.
    for (unsigned int i = 0; i < node->mNumChildren; ++i) {
        processNode(node->mChildren[i], scene);
    }
}

// processMesh: mengonversi aiMesh Assimp ke objek Mesh kita.
Mesh Model::processMesh(aiMesh* mesh, const aiScene* scene) {
    std::vector<Vertex>  vertices;
    std::vector<GLuint>  indices;
    std::vector<Texture> textures;

    vertices.reserve(mesh->mNumVertices);

    // Iterasi semua vertex: ambil posisi, normal, dan texCoord.
    for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
        Vertex vertex{};

        vertex.position = {
            mesh->mVertices[i].x,
            mesh->mVertices[i].y,
            mesh->mVertices[i].z
        };

        if (mesh->HasNormals()) {
            vertex.normal = {
                mesh->mNormals[i].x,
                mesh->mNormals[i].y,
                mesh->mNormals[i].z
            };
        }

        // Assimp mendukung hingga 8 set UV; kita hanya pakai set pertama (index 0).
        if (mesh->mTextureCoords[0]) {
            vertex.texCoords = {
                mesh->mTextureCoords[0][i].x,
                mesh->mTextureCoords[0][i].y
            };
        } else {
            vertex.texCoords = {0.0f, 0.0f};
        }

        vertices.push_back(vertex);
    }

    // Ambil indeks dari setiap face (dijamin segitiga karena aiProcess_Triangulate).
    for (unsigned int i = 0; i < mesh->mNumFaces; ++i) {
        const aiFace& face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; ++j) {
            indices.push_back(face.mIndices[j]);
        }
    }

    // Muat tekstur material jika ada.
    if (mesh->mMaterialIndex >= 0) {
        aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

        // Tekstur diffuse (warna dasar objek).
        auto diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
        textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

        // Tekstur specular (kilap pantulan cahaya).
        auto specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
        textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
    }

    return Mesh(std::move(vertices), std::move(indices), std::move(textures));
}

// loadMaterialTextures: iterasi semua tekstur material Assimp untuk tipe tertentu.
// Menggunakan cache texturesLoaded_ untuk menghindari upload duplikat ke GPU.
std::vector<Texture> Model::loadMaterialTextures(aiMaterial* mat,
                                                  aiTextureType type,
                                                  const std::string& typeName) {
    std::vector<Texture> textures;

    for (unsigned int i = 0; i < mat->GetTextureCount(type); ++i) {
        aiString str;
        mat->GetTexture(type, i, &str);
        const std::string texPath = str.C_Str();

        // Cek apakah tekstur ini sudah pernah dimuat (ada di cache).
        bool alreadyLoaded = false;
        for (const auto& loaded : texturesLoaded_) {
            if (loaded.path == texPath) {
                textures.push_back(loaded);
                alreadyLoaded = true;
                break;
            }
        }

        if (!alreadyLoaded) {
            // Path tekstur di .mtl bisa relatif terhadap direktori model.
            const std::filesystem::path fullPath = directory_ / texPath;
            Texture texture;
            texture.id   = loadTextureFromFile(fullPath);
            texture.type = typeName;
            texture.path = texPath;
            textures.push_back(texture);
            texturesLoaded_.push_back(texture); // Simpan ke cache
        }
    }
    return textures;
}

// loadTextureFromFile: baca file gambar via stb_image, upload ke GPU.
// Mengembalikan ID tekstur OpenGL yang siap dipakai.
GLuint Model::loadTextureFromFile(const std::filesystem::path& path) {
    GLuint textureID = 0;
    glGenTextures(1, &textureID);

    int width = 0, height = 0, nChannels = 0;
    // stb_image mem-flip UV-Y agar koordinat (0,0) ada di bawah-kiri (konvensi OpenGL).
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path.string().c_str(), &width, &height, &nChannels, 0);

    if (data) {
        // Tentukan format piksel berdasarkan jumlah channel.
        GLenum format = GL_RGB;
        if      (nChannels == 1) format = GL_RED;
        else if (nChannels == 3) format = GL_RGB;
        else if (nChannels == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        // Upload data piksel ke GPU.
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0,
                     format, GL_UNSIGNED_BYTE, data);
        // Generate mipmap untuk kualitas rendering pada jarak jauh.
        glGenerateMipmap(GL_TEXTURE_2D);

        // Parameter wrapping: ulangi tekstur jika UV melebihi [0,1].
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        // Parameter filtering: trilinear untuk kualitas terbaik.
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    } else {
        std::cerr << "[Model] Gagal memuat tekstur: " << path.string() << "\n";
    }

    stbi_image_free(data);
    return textureID;
}
