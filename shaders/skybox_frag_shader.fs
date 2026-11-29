#version 430 core
out vec4 fragColor;

in vec3 texCoords;

uniform samplerCube skybox;
uniform float intensity = 1.0f;
uniform vec3 tint = vec3(1.0f);

void main() {
    fragColor = vec4(texture(skybox, texCoords).rgb * tint * intensity, 1.0);
}
