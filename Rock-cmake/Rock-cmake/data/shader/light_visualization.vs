#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;
// 实现顶点着色
void main()
{
    vec4 worldPos = model * vec4(aPos, 1.0f);
    vec4 viewPos = view * worldPos;
    
    // 设置点的大小（使用固定大小，确保可见）
    // 使用较大的固定大小，让光源更容易看到
    gl_PointSize = 100.0;  // 固定100像素大小
    
    gl_Position = projection * viewPos;
}

