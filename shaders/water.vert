#version 330 core

// =============================================================================
// water.vert — Vertex Shader Air Mendidih (Tahap 5)
// Mensimulasikan permukaan air bergelombang di dalam panci menggunakan
// fungsi sinus untuk mendistorsi posisi Y vertex berdasarkan waktu.
//
// Teknik: Vertex displacement pada sumbu Y
//   pos.y += sin(time * freq + pos.x * scale) * amplitude
//           + sin(time * freq * 0.7 + pos.z * scale) * amplitude * 0.6
// Dua gelombang dengan frekuensi berbeda menghasilkan pola yang lebih natural.
// =============================================================================

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 vFragPos;
out vec3 vNormal;
out vec2 vTexCoords;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;
uniform float uTime; // waktu dari glfwGetTime(), dikirim tiap frame

void main()
{
    vec3 pos = aPos;

    // Gelombang primer: frekuensi 2.5 Hz, amplitudo 0.04 unit
    float wave1 = sin(uTime * 2.5 + pos.x * 3.0) * 0.04;
    // Gelombang sekunder: frekuensi 1.8 Hz, arah Z, amplitudo lebih kecil
    float wave2 = sin(uTime * 1.8 + pos.z * 3.5) * 0.025;
    // Gabungkan kedua gelombang untuk efek riak yang lebih organic
    pos.y += wave1 + wave2;

    vec4 worldPos = uModel * vec4(pos, 1.0);
    vFragPos   = worldPos.xyz;
    // Normal disederhanakan: selalu menghadap atas (+Y) untuk permukaan air datar
    vNormal    = mat3(transpose(inverse(uModel))) * aNormal;
    vTexCoords = aTexCoords;

    gl_Position = uProj * uView * worldPos;
}
