#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in mat4 aInstanceMatrix;

out vec2 TexCoords;
out vec3 FragPos;
out vec3 Normal;

uniform mat4 projection;
uniform mat4 view;

void main()
{
    TexCoords = aTexCoords;
    
    // 计算世界空间位置
    vec4 worldPos = aInstanceMatrix * vec4(aPos, 1.0f);
    FragPos = worldPos.xyz;
    
    // 计算世界空间法线（需要考虑非均匀缩放）
    // 使用法线矩阵的逆转置
    mat3 normalMatrix = mat3(transpose(inverse(aInstanceMatrix)));
    Normal = normalize(normalMatrix * aNormal);
    
    gl_Position = projection * view * worldPos;
}