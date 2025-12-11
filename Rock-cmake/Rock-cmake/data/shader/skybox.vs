#version 330 core
layout(location = 0) in vec3 in_position;

out vec3 texCoord;

uniform mat4 u_view;
uniform mat4 u_projection;

void main() {
    texCoord = in_position;
    
    // Remove translation from view matrix, so skybox follows camera rotation but not movement
    mat4 viewWithoutTranslation = mat4(mat3(u_view));
    vec4 pos = u_projection * viewWithoutTranslation * vec4(in_position, 1.0);
    
    gl_Position = pos.xyww; // Use w as depth value
}

