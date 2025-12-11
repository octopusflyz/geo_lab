#version 330 cor
// 粒子系统 - 片段着色器 (Fragment Shader)
// 功能：为每个粒子的每个像素计算最终颜色，实现圆形和光晕效====

// 输出：最终像素颜色
out vec4 FragColor;

// 输入：从顶点着色器传递过来的数据
in vec4 ParticleColor;  // 粒子颜色
in float ParticleSize;  // 粒子大小

void main() {
    // 步骤1：计算当前像素到点中心的距离
    // gl_PointCoord：GPU自动提供的点内坐标
    //   范围：(0,0) 到 (1,1)，(0.5, 0.5) 是中心
    //   左上角是(0,0)，右下角是(1,1)
    vec2 coord = gl_PointCoord - vec2(0.5);  // 将坐标中心移到(0,0)
    float dist = length(coord);               // 计算到中心的距离，范围[0, 0.707]
    
    // 步骤2：圆形裁剪（只渲染圆形区域内的像素）
    // 如果距离超过0.5（半径），丢弃这个像素
    // 效果：形成完美的圆形粒子，而不是方形点
    if (dist > 0.5) {
        discard;  // 丢弃当前片段，不渲染
    }
    
    // 步骤3：边缘衰减（实现边缘渐变透明效果）
    // smoothstep(0.3, 0.5, dist)：在0.3到0.5之间平滑插值
    //   - dist < 0.3: 返回0
    //   - dist > 0.5: 返回1
    //   - 0.3 < dist < 0.5: 平滑过渡
    // 1.0 - smoothstep：反转，中心为1，边缘为0
    float alpha = 1.0 - smoothstep(0.3, 0.5, dist);
    // 效果：中心完全不透明，边缘逐渐透明，形成柔和的圆形
    
    // 步骤4：内部光晕效果（让中心更亮）
    // smoothstep(0.0, 0.3, dist)：在中心区域(0-0.3)计算光晕强度
    //   - dist < 0.0: 返回0（中心）
    //   - dist > 0.3: 返回1（边缘）
    // 1.0 - smoothstep：反转，中心为1，边缘为0
    float innerGlow = 1.0 - smoothstep(0.0, 0.3, dist);
    // 效果：中心区域有额外的亮度，产生光晕
    
    // 步骤5：计算最终颜色
    // 基础颜色 + 光晕颜色
    // vec3(0.3, 0.3, 0.5) 是光晕的额外颜色（偏蓝白色）
    // innerGlow越大（越靠近中心），光晕越明显
    vec3 finalColor = ParticleColor.rgb + innerGlow * vec3(0.3, 0.3, 0.5);
    
    // 最终颜色 = (RGB + 光晕, 原始透明度 × 边缘衰减)
    // 边缘衰减让边缘透明，innerGlow让中心更亮
    FragColor = vec4(finalColor, ParticleColor.a * alpha);
}
