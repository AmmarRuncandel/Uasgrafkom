#version 330 core

in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoords;
out vec4 FragColor;

uniform vec3      uLightPos;
uniform vec3      uViewPos;
uniform vec3      uLightColor;
uniform vec3      uObjectColor;
uniform bool      uUseTexture;
uniform sampler2D uTexture;
uniform sampler2D texture_diffuse1;
uniform bool      uUseAssimpTexture;

const float AMB  = 0.30;
const float SPEC = 0.35;
const float SHIN = 48.0;

void main()
{
    vec4 sampled;
    if (uUseAssimpTexture) {
        sampled = texture(texture_diffuse1, vTexCoords);
    } else if (uUseTexture) {
        sampled = texture(uTexture, vTexCoords);
    } else {
        sampled = vec4(uObjectColor, 1.0);
    }

    // Buang fragment hampir transparan (hilangkan kotak hitam PNG transparan)
    if (sampled.a < 0.05) discard;

    vec3 base = sampled.rgb;
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightPos - vFragPos);
    vec3 V = normalize(uViewPos  - vFragPos);
    vec3 H = normalize(L + V);

    vec3 ambient  = AMB  * uLightColor * base;
    vec3 diffuse  = max(dot(N,L), 0.0) * uLightColor * base;
    vec3 specular = SPEC * pow(max(dot(N,H),0.0), SHIN) * uLightColor;

    vec3 color = clamp(ambient + diffuse + specular, 0.0, 1.0);
    FragColor = vec4(color, sampled.a);
}
