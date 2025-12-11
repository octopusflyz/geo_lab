#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

uniform vec3 lightColor;
uniform float glowIntensity;

void main()
{
    // 计算到中心的距离（径向渐变）
    vec2 center = vec2(0.5, 0.5);
    vec2 coord = TexCoords - center;
    float dist = length(coord);
    
    // 丁达尔效应：从中心向外逐渐衰减
    // 使用平滑的衰减函数，模拟光线散射
    float glow = 1.0 - smoothstep(0.0, 0.7, dist);
    
    // 增强中心亮度，模拟光源核心
    float core = 1.0 - smoothstep(0.0, 0.2, dist);
    
    // 边缘柔化
    float edge = 1.0 - smoothstep(0.5, 0.7, dist);
    
    // 组合效果：核心亮 + 光晕衰减
    float finalGlow = core * 0.5 + glow * 0.5 + edge * 0.3;
    
    // 颜色：光源颜色，根据距离衰减
    vec3 color = lightColor * finalGlow * glowIntensity;
    
    // Alpha：从中心向外逐渐透明
    float alpha = glow * 0.6;  // 整体较透明，模拟光晕
    
    FragColor = vec4(color, alpha);
}

