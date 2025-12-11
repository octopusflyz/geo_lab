#ifndef PARTICLE_SYSTEM_H
#define PARTICLE_SYSTEM_H




#include "../gl_env.h"
#include "shader.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <random>
#include <algorithm>


// 单个粒子的所有属性

struct Particle {
    glm::vec3 position;    // 粒子的3D世界坐标位置 (x, y, z)
    glm::vec3 velocity;    // 粒子的速度向量，决定粒子的移动方向和速度
    float life;            // 生命周期，范围0.0-1.0，用于控制粒子的淡入淡出效果
    float size;            // 粒子的大小，影响渲染时点的显示大小
    glm::vec4 color;       // 粒子的颜色，包含RGBA四个分量
};



// 功能：管理大量粒子的生成、更新和渲染

class ParticleSystem {
public:
    // 构造函数：初始化粒子系统，分配资源
    // 参数：maxParticles - 系统支持的最大粒子数量
    ParticleSystem(unsigned int maxParticles = 1000);
    
    // 析构函数：清理OpenGL资源，防止内存泄漏
    ~ParticleSystem();
    
    // 更新函数：每帧调用，更新所有粒子的状态
    // 参数：deltaTime - 上一帧到当前帧的时间差（秒）
    //      centerPos - 粒子围绕旋转的中心点位置
    //      radius - 粒子轨道的半径
    void Update(float deltaTime, const glm::vec3& centerPos, float radius);
    
    // 渲染函数：将粒子渲染到屏幕
    // 参数：shader - 粒子着色器程序（非const因为需要调用use()方法）
    //      projection - 投影矩阵
    //      view - 视图矩阵
    void Render(Shader& shader, const glm::mat4& projection, const glm::mat4& view);
    
    // 设置渲染的粒子数量（可动态调整）
    // 参数：count - 要渲染的粒子数量
    void SetParticleCount(unsigned int count);
    
    // 获取当前渲染的粒子数量
    unsigned int GetParticleCount() const { return particleCount; }
    
    // 重置所有粒子到初始状态
    void Reset();

private:
    // 初始化所有粒子到随机初始状态
    void initParticles();
    
    // 重新生成单个粒子的属性（用于初始化和边界重生）
    // 参数：particle - 要重置的粒子引用
    //      centerPos - 中心位置
    //      radius - 轨道半径
    void respawnParticle(Particle& particle, const glm::vec3& centerPos, float radius);
    

    unsigned int maxParticles;      // 系统支持的最大粒子数（内存预分配）
    unsigned int particleCount;     // 当前实际渲染的粒子数（可动态调整）
    std::vector<Particle> particles; // 存储所有粒子的容器
    
    // OpenGL渲染对象
    unsigned int VAO;               // 顶点数组对象，存储顶点属性配置
    unsigned int VBO;               // 顶点缓冲对象，存储粒子数据
    std::vector<float> particleData; // 临时存储要上传到GPU的粒子数据（每帧更新）
    
    // 随机数生成器
    std::mt19937 gen;                              // Mersenne Twister随机数引擎
    std::uniform_real_distribution<float> dis;     // 均匀分布，范围[0.0, 1.0]
    
    // 系统参数
    float timeAccumulator;  // 时间累积器（当前未使用，可扩展用于时间相关效果）
    float rotationSpeed;    // 粒子围绕中心旋转的速度系数
};

#endif
