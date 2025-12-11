#include "particle_system.h"
#include <algorithm>
#include <cmath>
#include <limits>

// 构造函数：初始化粒子系统的所有资源
ParticleSystem::ParticleSystem(unsigned int maxParticles) 
    : maxParticles(maxParticles),        // 设置最大粒子数
      particleCount(maxParticles),       // 初始渲染所有粒子
      gen(std::random_device{}()),      // 使用硬件随机数生成器初始化随机引擎
      dis(0.0f, 1.0f),                  // 均匀分布范围[0.0, 1.0]
      timeAccumulator(0.0f),             // 时间累积器初始化为0
      rotationSpeed(1.5f) {              // 旋转速度设为1.5（加快旋转，更容易看到公转效果）
    

    // 步骤1：分配内存空间

    particles.resize(maxParticles);                    // 为maxParticles个粒子分配内存
    // 每个粒子需要8个float：位置(3) + 颜色(4) + 大小(1) = 8
    particleData.resize(maxParticles * 8);
    

    // 步骤2：创建OpenGL渲染对象

    glGenVertexArrays(1, &VAO);  // 生成一个顶点数组对象ID
    glGenBuffers(1, &VBO);        // 生成一个顶点缓冲对象ID
    
    // 绑定VAO，后续的VBO和属性配置都会记录在这个VAO中
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    
    // 分配VBO内存空间，使用GL_DYNAMIC_DRAW因为数据每帧都会更新
    // nullptr表示先不填充数据，后续用glBufferSubData更新
    glBufferData(GL_ARRAY_BUFFER, particleData.size() * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    

    // 步骤3：配置顶点属性（告诉GPU如何解析粒子数据）

    // 属性0：位置 (3个float，偏移0)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    // 参数说明：location=0, 3个分量, float类型, 不归一化,  stride=8*sizeof(float), offset=0
    
    // 属性1：颜色 (4个float，偏移3*sizeof(float))
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    
    // 属性2：大小 (1个float，偏移7*sizeof(float))
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(7 * sizeof(float)));
    
    // 解绑VAO，配置完成
    glBindVertexArray(0);
    

    // 步骤4：初始化所有粒子的初始状态

    initParticles();
}

// 析构函数：清理OpenGL资源
ParticleSystem::~ParticleSystem() {
    glDeleteVertexArrays(1, &VAO);  // 删除VAO，释放OpenGL资源
    glDeleteBuffers(1, &VBO);       // 删除VBO，释放GPU内存
    // particles和particleData是std::vector，会自动析构
}

// initParticles：初始化所有粒子的初始状态
// 功能：为系统中的每个粒子调用respawnParticle，设置随机初始属性
void ParticleSystem::initParticles() {
    glm::vec3 centerPos(0.0f, 0.0f, 0.0f);  // 中心位置设为全图中心(0,0,0)
    float radius = 50.0f;                    // 轨道半径50单位（围绕整个场景）
    
    // 遍历所有粒子，为每个粒子生成随机初始状态
    for (auto& particle : particles) {
        respawnParticle(particle, centerPos, radius);
    }
}

// respawnParticle：重新生成单个粒子的所有属性
// 功能：为粒子设置随机的位置、速度、颜色、大小等属性
// 参数：particle - 要重置的粒子引用
//      centerPos - 粒子围绕旋转的中心点
//      radius - 轨道半径
void ParticleSystem::respawnParticle(Particle& particle, const glm::vec3& centerPos, float radius) {

    // 步骤1：生成随机位置（在围绕中心点的圆形轨道上）

    float angle = dis(gen) * 2.0f * 3.14159f;  // 随机角度 [0, 2π]
    // 距离 = 半径 + 随机偏移，范围 [radius-5, radius+5]（围绕全图中心，范围更大）
    float distance = radius + (dis(gen) - 0.5f) * 10.0f;
    
    // 在XZ平面（水平面）上生成圆形分布
    particle.position.x = centerPos.x + cos(angle) * distance;
    particle.position.z = centerPos.z + sin(angle) * distance;
    // Y方向（垂直方向）添加较小的随机偏移，范围 [-3, 3]，保持主要在XZ平面旋转
    particle.position.y = centerPos.y + (dis(gen) - 0.5f) * 6.0f;
    

    // 步骤2：计算旋转速度（切向量方向）- 确保所有粒子同一方向旋转

    // 计算从粒子指向中心的归一化向量
    glm::vec3 toCenter = glm::normalize(centerPos - particle.position);
    
    // 通过叉乘计算切向量：Y轴(0,1,0) × toCenter = 切向量
    // 注意：使用固定的叉乘顺序确保所有粒子朝同一方向旋转（逆时针）
    // 如果要改为顺时针，可以交换叉乘顺序：toCenter × Y轴
    glm::vec3 tangent = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), toCenter);
    
    // 归一化切向量，确保方向一致
    // 注意：如果toCenter与Y轴平行，切向量可能为零，需要检查
    float tangentLength = glm::length(tangent);
    if (tangentLength > 0.001f) {  // 避免除零
        tangent = glm::normalize(tangent);
    } else {
        // 如果切向量为零（粒子在Y轴上），使用默认方向
        tangent = glm::vec3(1.0f, 0.0f, 0.0f);  // 默认X方向
    }
    
    // 速度 = 切向量方向 × 统一速度大小（所有粒子速度一致，确保同步旋转）
    // 使用统一速度确保所有粒子同步旋转，形成整齐的旋转效果
    // 速度与rotationSpeed保持一致，确保初始速度和更新速度相同
    particle.velocity = tangent * rotationSpeed;
    

    // 步骤3：设置生命周期和大小

    particle.life = dis(gen);                    // 随机初始生命周期 [0, 1]
    particle.size = 0.1f + dis(gen) * 0.2f;     // 随机大小 [0.1, 0.3]
    

    // 步骤4：设置颜色（蓝色到紫色的渐变）

    float t = dis(gen);  // 随机因子 [0, 1]，用于颜色插值
    particle.color = glm::vec4(
        0.2f + t * 0.3f,  // R: [0.2, 0.5] 红色分量
        0.3f + t * 0.2f,  // G: [0.3, 0.5] 绿色分量
        0.8f + t * 0.2f,  // B: [0.8, 1.0] 蓝色分量（主要）
        0.6f + t * 0.4f   // A: [0.6, 1.0] 透明度
    );
    // 效果：t=0时偏蓝，t=1时偏紫，产生渐变效果
}

// Update：每帧更新所有粒子的状态
// 功能：更新粒子的位置、生命周期、透明度，实现动态旋转和淡入淡出效果
// 参数：deltaTime - 上一帧到当前帧的时间差（秒）
//      centerPos - 粒子围绕旋转的中心点
//      radius - 轨道半径
void ParticleSystem::Update(float deltaTime, const glm::vec3& centerPos, float radius) {
    timeAccumulator += deltaTime;  // 累积时间（可用于时间相关效果）
    
    // 遍历更新每个粒子
    for (auto& particle : particles) {
        
        // 步骤1：更新生命周期（实现周期性淡入淡出）
        
        particle.life += deltaTime * 0.3f;  // 每秒增加0.3，约3.3秒一个周期
        if (particle.life > 1.0f) {
            particle.life -= 1.0f;  // 超过1.0时重置，形成循环
        }
        // 效果：粒子会周期性地从透明到不透明再到透明
        
        
        // 步骤2：更新位置（围绕中心旋转）
        
        // 重新计算从粒子到中心的归一化向量
        glm::vec3 toCenter = glm::normalize(centerPos - particle.position);
        
        // 计算切向量（旋转方向）：Y轴 × toCenter
        // 使用固定的叉乘顺序确保所有粒子朝同一方向旋转（逆时针）
        // 如果要改为顺时针，可以交换叉乘顺序：toCenter × Y轴
        glm::vec3 tangent = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), toCenter);
        
        // 归一化切向量，确保方向一致
        // 注意：如果toCenter与Y轴平行，切向量可能为零，需要检查
        float tangentLength = glm::length(tangent);
        if (tangentLength > 0.001f) {  // 避免除零
            tangent = glm::normalize(tangent);
        } else {
            // 如果切向量为零（粒子在Y轴上），使用默认方向
            tangent = glm::vec3(1.0f, 0.0f, 0.0f);  // 默认X方向
        }
        
        // 设置速度：切向量方向，大小固定为rotationSpeed(1.5)
        // 所有粒子使用相同的速度和方向，确保同步旋转
        particle.velocity = tangent * rotationSpeed;
        
        // 更新位置：位置 += 速度 × 时间 × 速度倍数
        // 增加速度倍数使旋转更明显，确保能看到公转效果
        // rotationSpeed=1.5, 速度倍数=20, 实际速度 = 1.5 * 20 = 30单位/秒
        particle.position += particle.velocity * deltaTime * 20.0f;
        // 20.0f是速度倍数，可以调整旋转速度
        
        
        // 步骤3：边界检测和重生
        
        float distance = glm::length(particle.position - centerPos);
        // 如果粒子离中心太远或太近，重新生成
        // 边界范围根据半径动态调整
        float boundaryOffset = radius * 0.3f;  // 边界偏移为半径的30%
        if (distance > radius + boundaryOffset || distance < radius - boundaryOffset) {
            respawnParticle(particle, centerPos, radius);
        }
        // 这样可以保持粒子始终在合理的轨道范围内
        
        
        // 步骤4：根据生命周期更新透明度
        
        // abs(particle.life - 0.5f) * 2.0f 的值：
        // - 当life=0.5时，值为0（最不透明）
        // - 当life=0或1时，值为1（最透明）
        // 1.0f - 这个值：life=0.5时=1.0，life=0或1时=0.0
        float alpha = 0.3f + 0.7f * (1.0f - abs(particle.life - 0.5f) * 2.0f);
        particle.color.a = alpha;
        // 效果：透明度在life=0.5时最高(1.0)，在life=0或1时最低(0.3)
        // 形成淡入淡出的视觉效果
    }
}

// Render：渲染所有粒子到屏幕
// 功能：将粒子数据上传到GPU，设置渲染状态，绘制粒子
// 参数：shader - 粒子着色器程序（非const因为需要调用use()方法）
//      projection - 投影矩阵（世界坐标->屏幕坐标）
//      view - 视图矩阵（世界坐标->相机坐标）
void ParticleSystem::Render(Shader& shader, const glm::mat4& projection, const glm::mat4& view) {

    // 步骤1：准备粒子数据（打包成连续的内存块）

    particleData.clear();  // 清空上一帧的数据
    // 只渲染particleCount个粒子（可动态调整，用于性能控制）
    unsigned int renderCount = std::min(particleCount, maxParticles);
    
    // 将每个粒子的8个属性打包成float数组
    for (unsigned int i = 0; i < renderCount; ++i) {
        const auto& p = particles[i];
        
        // 位置：3个float (x, y, z)
        particleData.push_back(p.position.x);
        particleData.push_back(p.position.y);
        particleData.push_back(p.position.z);
        
        // 颜色：4个float (r, g, b, a)
        particleData.push_back(p.color.r);
        particleData.push_back(p.color.g);
        particleData.push_back(p.color.b);
        particleData.push_back(p.color.a);
        
        // 大小：1个float
        particleData.push_back(p.size);
    }
    // 现在particleData包含 renderCount * 8 个float
    

    // 步骤2：更新VBO（将数据上传到GPU）

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    // 使用glBufferSubData更新缓冲区（比glBufferData重新分配更快）
    // 参数：目标缓冲区，偏移量(0=从头开始)，数据大小，数据指针
    glBufferSubData(GL_ARRAY_BUFFER, 0, particleData.size() * sizeof(float), particleData.data());
    glBindBuffer(GL_ARRAY_BUFFER, 0);  // 解绑
    

    // 步骤3：设置着色器和变换矩阵

    shader.use();  // 激活粒子着色器程序
    shader.setMat4("projection", projection);  // 传递投影矩阵给shader
    shader.setMat4("view", view);              // 传递视图矩阵给shader
    

    // 步骤4：设置OpenGL渲染状态（实现光晕和叠加效果）

    glEnable(GL_BLEND);  // 启用混合，让粒子可以半透明
    // GL_SRC_ALPHA, GL_ONE：加法混合模式
    // 新颜色 = 源颜色 * 源alpha + 目标颜色 * 1.0
    // 效果：多个粒子叠加时会产生光晕效果，越叠加越亮
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    
    // 禁用深度写入，让粒子不写入深度缓冲
    // 效果：粒子可以相互叠加，不会被深度测试遮挡
    glDepthMask(GL_FALSE);
    

    // 步骤5：绘制粒子

    glBindVertexArray(VAO);  // 绑定VAO（包含所有顶点属性配置）
    // GL_POINTS：每个粒子渲染为一个点
    // 参数：渲染模式，起始索引，顶点数量
    glDrawArrays(GL_POINTS, 0, renderCount);
    glBindVertexArray(0);    // 解绑
    

    // 步骤6：恢复OpenGL状态（避免影响其他物体的渲染）

    glDepthMask(GL_TRUE);   // 恢复深度写入
    glDisable(GL_BLEND);    // 禁用混合
}

// SetParticleCount：动态设置渲染的粒子数量
// 功能：允许运行时调整粒子数量，用于性能优化或视觉效果调整
// 参数：count - 要渲染的粒子数量
void ParticleSystem::SetParticleCount(unsigned int count) {
    // 限制在最大粒子数以内，防止越界
    particleCount = std::min(count, maxParticles);
    // 注意：只影响渲染数量，不改变particles数组大小
    // 减少粒子数时，只是不渲染后面的粒子，内存不释放
}

// Reset：重置所有粒子到初始状态
// 功能：重新初始化所有粒子，可用于重新开始特效
void ParticleSystem::Reset() {
    initParticles();  // 调用初始化函数，重新生成所有粒子的随机属性
}
