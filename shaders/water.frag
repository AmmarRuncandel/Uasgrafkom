#version 330 core

// =============================================================================
// water.frag — Fragment Shader Air Mendidih (Tahap 5)
// Menghasilkan warna air semi-transparan kebiruan dengan efek riak prosedural
// menggunakan Noise berbasis sinus bertumpuk (Fractional Brownian Motion ringan).
//
// IZIN KHUSUS VFX (Blueprint): efek air dibuat PROCEDURAL MURNI,
// tidak memerlukan file tekstur eksternal.
// =============================================================================

in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoords;

out vec4 FragColor;

uniform vec3  uLightPos;
uniform vec3  uViewPos;
uniform vec3  uLightColor;
uniform float uTime;

// Fungsi noise sederhana berbasis sinus 2D untuk pola riak permukaan air
float rippleNoise(vec2 uv, float t) {
    // Lapisan 1: riak besar lambat
    float r1 = sin(uv.x * 4.0 + t * 1.2) * sin(uv.y * 4.0 + t * 0.9);
    // Lapisan 2: riak kecil cepat (gelembung mendidih)
    float r2 = sin(uv.x * 12.0 + t * 3.5) * sin(uv.y * 11.0 + t * 3.0) * 0.3;
    // Lapisan 3: diagonal, menambah kekacauan visual
    float r3 = sin((uv.x + uv.y) * 7.0 + t * 2.0) * 0.2;
    return (r1 + r2 + r3) * 0.5 + 0.5; // remap ke [0, 1]
}

void main()
{
    // =====================================================================
    // Warna dasar air: biru-putih semi-transparan
    // Gunakan noise untuk membuat variasi warna lokal (efek riak cahaya)
    // =====================================================================
    float noise = rippleNoise(vTexCoords, uTime);

    // Interpolasi antara biru tua (air dalam) dan biru-putih (permukaan berbuih)
    vec3 deepWater    = vec3(0.05f, 0.25f, 0.60f);
    vec3 surfaceWater = vec3(0.60f, 0.85f, 1.00f);
    vec3 baseColor    = mix(deepWater, surfaceWater, noise * 0.6 + 0.2);

    // =====================================================================
    // Blinn-Phong ringan untuk permukaan air
    // =====================================================================
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightPos - vFragPos);
    vec3 V = normalize(uViewPos  - vFragPos);
    vec3 H = normalize(L + V);

    float ambient  = 0.30;
    float diff     = max(dot(N, L), 0.0);
    float spec     = pow(max(dot(N, H), 0.0), 128.0); // specular tajam = efek kilap air

    vec3 color = (ambient + diff * 0.7) * uLightColor * baseColor
               + spec * 0.8 * uLightColor; // highlight putih terang di permukaan

    // =====================================================================
    // Alpha semi-transparan: air terlihat tembus pandang (0.65)
    // Membutuhkan glEnable(GL_BLEND) di main.cpp sebelum draw call ini.
    // =====================================================================
    float alpha = 0.65 + noise * 0.15; // sedikit fluktuasi alpha untuk efek mendidih

    FragColor = vec4(clamp(color, 0.0, 1.0), clamp(alpha, 0.0, 1.0));
}
