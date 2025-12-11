#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform vec3 lightColor;
uniform vec3 viewPos;
uniform float time;  // 用于动画效果

void main()
{
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    
    // 计算到球心的距离（在模型空间中，球心在原点）
    // 由于FragPos在世界空间，我们需要转换回模型空间
    // 但更简单的方法是：使用法线方向，因为球体法线指向外
    // 对于单位球体，从原点到表面的距离就是半径（1.0）
    // 但我们需要的是从表面到中心的相对位置
    
    // 使用菲涅尔效果来计算边缘亮度（边缘更亮）
    float fresnel = pow(1.0 - max(dot(viewDir, norm), 0.0), 1.5);
    
    // 基础颜色（光源颜色）
    vec3 baseColor = lightColor;
    
    // 核心亮度（中心区域更亮）
    // 使用法线与视角的夹角，中心区域（法线指向相机）更亮
    float viewDot = max(dot(viewDir, norm), 0.0);
    float coreIntensity = pow(viewDot, 0.3);  // 中心更亮
    
    // 边缘光晕（边缘更亮）
    float edgeGlow = fresnel;
    
    // 添加一些闪烁效果
    float flicker = 1.0 + sin(time * 2.0) * 0.05;
    
    // 计算alpha值（用于多层光晕效果）
    // 外层光晕应该更透明，内层更不透明
    // 使用菲涅尔效果：边缘（fresnel大）更透明，中心（fresnel小）更不透明
    // 调整alpha范围，让光晕更明显
    float alpha = 0.15 + fresnel * 0.25;  // 外层更透明（0.15-0.4），内层更不透明
    alpha = max(alpha, 0.1);  // 最小透明度，确保光晕可见
    
    // 最终颜色：基础颜色 + 核心亮度 + 边缘光晕
    vec3 finalColor = baseColor * (1.0 + coreIntensity * 1.0 + edgeGlow * 1.5) * flicker;
    
    // 确保颜色不会过曝
    finalColor = min(finalColor, vec3(5.0));
    
    FragColor = vec4(finalColor, alpha);
}
