#version 330 core
out vec4 FragColor;

uniform vec3 lightColor;
// 实现片段着色器，实现光晕效果
void main()
{
    // 计算到点中心的距离
    vec2 coord = gl_PointCoord - vec2(0.5);
    float dist = length(coord);
    
    // 圆形裁剪
    if (dist > 0.5) {
        discard;
    }
    
    // 边缘衰减（让边缘更柔和）
    float alpha = 1.0 - smoothstep(0.3, 0.5, dist);
    
    // 内部光晕（让中心更亮）
    float innerGlow = 1.0 - smoothstep(0.0, 0.3, dist);
    
    // 最终颜色：光源颜色 + 白色光晕，增强亮度让光源更容易看到
    // 使用非常亮的颜色，确保光源明显可见
    vec3 color = lightColor * 3.0 + vec3(innerGlow * 2.0);
    // 确保alpha足够高，让光源可见
    float finalAlpha = max(alpha, 0.8);
    FragColor = vec4(color, finalAlpha);
}

