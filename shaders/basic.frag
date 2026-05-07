#version 330 core

in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoord;

out vec4 FragColor;

uniform vec3 uLightPos;
uniform vec3 uViewPos;
uniform vec3 uLightColor;
uniform vec3 uObjectColor;
uniform bool uUseTexture;
uniform sampler2D uTexture;

void main()
{
    vec3 normal = normalize(vNormal);
    vec3 lightDir = normalize(uLightPos - vFragPos);
    float diff = max(dot(normal, lightDir), 0.0);

    vec3 viewDir = normalize(uViewPos - vFragPos);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);

    vec3 ambient = 0.15 * uLightColor;
    vec3 diffuse = diff * uLightColor;
    vec3 specular = 0.35 * spec * uLightColor;

    vec3 baseColor = uObjectColor;
    if (uUseTexture) {
        baseColor = texture(uTexture, vTexCoord).rgb;
    }
    vec3 color = (ambient + diffuse + specular) * baseColor;
    FragColor = vec4(color, 1.0);
}
