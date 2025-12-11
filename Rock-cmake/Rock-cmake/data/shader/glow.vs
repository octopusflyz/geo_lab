#version 330 core
layout (location = 0) in vec2 aPos;  // 只使用x和y
layout (location = 1) in vec2 aTexCoords;

out vec2 TexCoords;

uniform mat4 projection;
uniform mat4 view;
uniform vec3 lightPos;
uniform float glowSize;  // 光晕大小

void main()
{
    // Billboard技术：计算面向相机的quad
    // 从view矩阵中提取相机的右向量和上向量
    // view矩阵的逆矩阵的前3列是相机的右、上、前向量
    mat4 invView = inverse(view);
    vec3 cameraRight = normalize(vec3(invView[0][0], invView[1][0], invView[2][0]));
    vec3 cameraUp = normalize(vec3(invView[0][1], invView[1][1], invView[2][1]));
    
    // 根据quad的顶点位置计算世界空间位置
    vec3 pos = lightPos;
    pos += aPos.x * cameraRight * glowSize;
    pos += aPos.y * cameraUp * glowSize;
    
    gl_Position = projection * view * vec4(pos, 1.0);
    TexCoords = aTexCoords;
}

