#version 330 core
// 粒子系统 - 顶点着色器 (Vertex Shader)
// 功能：处理每个粒子的位置变换和点大小计算

// 输入属性：从VBO读取的粒子数据
layout (location = 0) in vec3 aPos;    // 粒子位置 (x, y, z)
layout (location = 1) in vec4 aColor;  // 粒子颜色 (r, g, b, a)
layout (location = 2) in float aSize;  // 粒子大小

// 输出变量：传递给片段着色器的数据
out vec4 ParticleColor;  // 粒子颜色
out float ParticleSize;  // 粒子大小

// 统一变量：从CPU传递的变换矩阵
uniform mat4 projection;  // 投影矩阵：将3D坐标投影到2D屏幕
uniform mat4 view;        // 视图矩阵：将世界坐标转换为相机坐标

void main() {

    // 步骤1：坐标变换（世界空间 -> 视图空间 -> 屏幕空间）

    // 将3D位置转换为齐次坐标 (x, y, z, 1.0)
    vec4 worldPos = vec4(aPos, 1.0);
    
    // 应用视图矩阵：世界坐标 -> 相机坐标
    // viewPos.z 是深度值（距离相机的距离，通常为负值）
    vec4 viewPos = view * worldPos;
    

    // 步骤2：动态计算点的大小（根据距离相机远近调整）

    // gl_PointSize：设置渲染点的大小（像素）
    // aSize * 100.0：基础大小乘以100（放大系数）
    // / -viewPos.z：除以深度（取负因为viewPos.z通常是负值）
    // 效果：距离越远，点越小；距离越近，点越大
    // 这样可以让粒子在屏幕上保持相对恒定的视觉大小
    gl_PointSize = aSize * 100.0 / -viewPos.z;
    

    // 步骤3：最终屏幕坐标

    // 应用投影矩阵：相机坐标 -> 屏幕坐标（NDC空间）
    gl_Position = projection * viewPos;
    

    // 步骤4：传递数据给片段着色器

    ParticleColor = aColor;  // 传递颜色
    ParticleSize = aSize;    // 传递大小
}
