#version 330 core

// =============================================================================
// basic.vert — Vertex Shader OpenGL 3.3 Core
// Mendukung:
//   - Atribut posisi, normal, dan UV dari Assimp (VAO layout dari Mesh::setupMesh)
//   - Transformasi lengkap: Model → World → View → Clip space
//   - Normal Matrix untuk transformasi normal yang benar (non-uniform scale safe)
// =============================================================================

// --- Atribut Input dari VBO (harus cocok dengan glVertexAttribPointer di Mesh::setupMesh) ---
layout (location = 0) in vec3 aPos;       // Posisi vertex di ruang objek
layout (location = 1) in vec3 aNormal;    // Vektor normal vertex
layout (location = 2) in vec2 aTexCoords; // Koordinat tekstur UV

// --- Varyings: data yang dikirim ke Fragment Shader untuk setiap fragment ---
out vec3 vFragPos;     // Posisi fragment di ruang dunia (untuk kalkulasi cahaya)
out vec3 vNormal;      // Normal yang sudah ditransformasi ke ruang dunia
out vec2 vTexCoords;   // Koordinat UV untuk texture sampling

// --- Uniforms: nilai konstan selama satu draw call, dikirim dari CPU via Shader::setMat4 ---
uniform mat4 uModel;   // Matriks Model: ruang objek → ruang dunia
uniform mat4 uView;    // Matriks View : ruang dunia → ruang kamera
uniform mat4 uProj;    // Matriks Proj : ruang kamera → clip space (perspektif)

void main()
{
    // Hitung posisi vertex di ruang dunia untuk kalkulasi pencahayaan di frag shader.
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vFragPos = worldPos.xyz;

    // Normal Matrix = transpose(inverse(uModel)).
    // Diperlukan agar normal tetap tegak lurus permukaan saat model di-scale tidak seragam.
    // Contoh: scale X=2, Y=1 → tanpa normal matrix, normal akan miring.
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;

    // Teruskan UV langsung; Assimp sudah mem-flip Y via aiProcess_FlipUVs.
    vTexCoords = aTexCoords;

    // Posisi final vertex di clip space (hasil perkalian MVP).
    gl_Position = uProj * uView * worldPos;
}
