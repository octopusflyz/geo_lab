#include "gl_env.h"
#include "config.h"

#include <stb_image.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "learnopengl/shader.h"
#include "learnopengl/camera.h"
#include "learnopengl/mesh.h"
#include "learnopengl/model.h"
#include "texture_image.h"

#include <imgui/imgui.h>
#include <imgui/imgui_impl_glfw.h>
#include <imgui/imgui_impl_opengl3.h>

#include <iostream>
#include <cmath>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// HSV 转 RGB 函数
glm::vec3 hsvToRgb(float h, float s, float v) {
    float c = v * s;
    float x = c * (1.0f - std::abs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;
    
    float r = 0.0f, g = 0.0f, b = 0.0f;
    
    if (h >= 0.0f && h < 60.0f) {
        r = c; g = x; b = 0.0f;
    } else if (h >= 60.0f && h < 120.0f) {
        r = x; g = c; b = 0.0f;
    } else if (h >= 120.0f && h < 180.0f) {
        r = 0.0f; g = c; b = x;
    } else if (h >= 180.0f && h < 240.0f) {
        r = 0.0f; g = x; b = c;
    } else if (h >= 240.0f && h < 300.0f) {
        r = x; g = 0.0f; b = c;
    } else if (h >= 300.0f && h < 360.0f) {
        r = c; g = 0.0f; b = x;
    }
    
    return glm::vec3(r + m, g + m, b + m);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);
void drawImGuiUI();

// 生成球体几何
std::vector<Vertex> generateSphere(float radius, int segments) {
    std::vector<Vertex> vertices;
    
    for (int i = 0; i <= segments; ++i) {
        float theta = i * M_PI / segments;  // 0 到 PI
        float sinTheta = sin(theta);
        float cosTheta = cos(theta);
        
        for (int j = 0; j <= segments; ++j) {
            float phi = j * 2.0f * M_PI / segments;  // 0 到 2*PI
            float sinPhi = sin(phi);
            float cosPhi = cos(phi);
            
            // 顶点位置
            glm::vec3 position;
            position.x = radius * sinTheta * cosPhi;
            position.y = radius * cosTheta;
            position.z = radius * sinTheta * sinPhi;
            
            // 法线（从中心指向顶点）
            glm::vec3 normal = glm::normalize(position);
            
            // 纹理坐标
            glm::vec2 texCoords;
            texCoords.x = (float)j / segments;
            texCoords.y = (float)i / segments;
            
            Vertex vertex;
            vertex.Position = position;
            vertex.Normal = normal;
            vertex.TexCoords = texCoords;
            
            vertices.push_back(vertex);
        }
    }
    
    // 生成索引来创建三角形
    std::vector<unsigned int> indices;
    for (int i = 0; i < segments; ++i) {
        for (int j = 0; j < segments; ++j) {
            int first = i * (segments + 1) + j;
            int second = first + segments + 1;
            
            // 第一个三角形
            indices.push_back(first);
            indices.push_back(second);
            indices.push_back(first + 1);
            
            // 第二个三角形
            indices.push_back(second);
            indices.push_back(second + 1);
            indices.push_back(first + 1);
        }
    }
    
    // 将索引转换为顶点（因为Mesh类使用glDrawArrays）
    std::vector<Vertex> finalVertices;
    for (unsigned int idx : indices) {
        finalVertices.push_back(vertices[idx]);
    }
    
    return finalVertices;
}

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// camera
// 初始相机位置会在main函数中根据UIControls的默认值设置
Camera camera(glm::vec3(0.0f, 0.0f, 200.0f));
float lastX = (float)SCR_WIDTH / 2.0;
float lastY = (float)SCR_HEIGHT / 2.0;
bool firstMouse = true;
bool cameraMouseControl = false; // 是否启用鼠标控制视角，按L键切换

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

    // UI控制参数
    struct UIControls {
        // Camera controls
        float fieldOfView = 45.0f;
        float pitch = 0.0f;  // 0度 = 水平，-90度 = 向下，90度 = 向上
        float yaw = 0.0f;     // 0度 = 指向+z方向，90度 = 指向+x方向
        float focusHeight = 20.0f;
        float distance = 200.0f;
    
    // Color controls
    float bgColor[3] = {0.1f, 0.1f, 0.1f};
    
    // Light controls
    float lightPos[3] = {0.0f, 0.0f, 0.0f};  // 初始化为场景中心，所有行星围绕的中心
    float lightColor[3] = {1.0f, 1.0f, 1.0f};
    float lightIntensity = 1.0f;
    
    // Asteroid controls
    float asteroidRotationSpeed = 2.0f;
    unsigned int asteroidCount = 10000;  // 小行星数量，最多15000
    float asteroidRadius = 90.0f;     // 绕中心旋转半径
} uiControls;

int main() {
    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation
    // --------------------
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // 初始状态：鼠标可见，可以操作ImGui
    // 按L键可以切换鼠标控制视角模式
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    // glew: load all OpenGL function pointers
    // ---------------------------------------
    if (glewInit() != GLEW_OK) {
        std::cout << "Failed to initialize GLEW" << std::endl;
        return -1;
    }
    
    // Setup ImGui
    // -----------
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    
    // Setup Platform/Renderer backends
    // 注意：install_callbacks=false 避免ImGui覆盖我们的回调
    ImGui_ImplGlfw_InitForOpenGL(window, false);
    const char* glsl_version = "#version 330";
    ImGui_ImplOpenGL3_Init(glsl_version);

    // configure global opengl state
    // -----------------------------
    glEnable(GL_DEPTH_TEST);

    // build and compile shaders
    // -------------------------
    // shader directory: data/shader/
    Shader asteroidShader(SHADER_DIR"/10.3.asteroids.vs", SHADER_DIR"/10.3.asteroids.fs");
    Shader lightVisualizationShader(SHADER_DIR"/light_visualization.vs", SHADER_DIR"/light_visualization.fs");
    Shader starShader(SHADER_DIR"/star.vs", SHADER_DIR"/star.fs");
    Shader glowShader(SHADER_DIR"/glow.vs", SHADER_DIR"/glow.fs");
    Shader skyboxShader(SHADER_DIR"/skybox.vs", SHADER_DIR"/skybox.fs");

    // load models
    // -----------
    Model rock(DATA_DIR"/rock/cube.obj");

    // generate a large list of semi-random model transformation matrices
    // ------------------------------------------------------------------
    unsigned int amount = uiControls.asteroidCount;
    glm::mat4* modelMatrices;
    modelMatrices = new glm::mat4[15000]; // 分配最大可能的内存
    
    // 保存每个小行星的初始信息，用于旋转计算
    struct AsteroidInfo {
        float initialAngle;      // 初始角度
        float distance;          // 到中心的距离
        float y;                 // Y坐标
        float scale;             // 缩放
        float rotAngle;         // 初始旋转角度
    };
    AsteroidInfo* asteroidInfos = new AsteroidInfo[15000]; // 分配最大可能的内存
    
    // 函数：生成小行星数据
    auto generateAsteroids = [&](unsigned int count, float radius) {
        // 每次重新生成时使用新的随机种子，确保分布不同
        srand(static_cast<unsigned int>(glfwGetTime() * 1000.0) + count);
    float offset = 25.0f;
        for (unsigned int i = 0; i < count; i++) {
        glm::mat4 model = glm::mat4(1.0f);
        // 1. translation: displace along circle with 'radius' in range [-offset, offset]
            float angle = (float)i / (float)count * 360.0f;  // 角度（度）
            float angleRad = glm::radians(angle);  // 转换为弧度
        float displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
            float x = sin(angleRad) * radius + displacement;
        displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
        float y = displacement * 0.4f; // keep height of asteroid field smaller compared to width of x and z
        displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
            float z = cos(angleRad) * radius + displacement;
            
            // 保存初始信息（保存度数，方便后续计算）
            asteroidInfos[i].initialAngle = angle;
            asteroidInfos[i].distance = glm::length(glm::vec2(x, z));
            asteroidInfos[i].y = y;
            
        model = glm::translate(model, glm::vec3(x, y, z));

        // 2. scale: Scale between 0.05 and 0.25f
        float scale = static_cast<float>((rand() % 20) / 100.0 + 0.05);
            asteroidInfos[i].scale = scale;
        model = glm::scale(model, glm::vec3(scale));

        // 3. rotation: add random rotation around a (semi)randomly picked rotation axis vector
            float rotAngle = static_cast<float>((rand() % 360));  // 度数
            asteroidInfos[i].rotAngle = rotAngle;
            model = glm::rotate(model, glm::radians(rotAngle), glm::vec3(0.4f, 0.6f, 0.8f));

        // 4. now add to list of matrices
        modelMatrices[i] = model;
    }
    };
    
    // 初始生成小行星
    generateAsteroids(amount, uiControls.asteroidRadius);

    // configure instanced array
    // -------------------------
    unsigned int buffer;
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    // 改为GL_DYNAMIC_DRAW，因为每帧都需要更新小行星的变换矩阵以实现旋转
    // 分配最大可能的内存（15000个小行星）
    glBufferData(GL_ARRAY_BUFFER, 15000 * sizeof(glm::mat4), nullptr, GL_DYNAMIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, amount * sizeof(glm::mat4), &modelMatrices[0]);

    // set transformation matrices as an instance vertex attribute (with divisor 1)
    // note: we're cheating a little by taking the, now publicly declared, VAO of the model's mesh(es) and adding new vertexAttribPointers
    // normally you'd want to do this in a more organized fashion, but for learning purposes this will do.
    // -----------------------------------------------------------------------------------------------------------------------------------
    for (unsigned int i = 0; i < rock.meshes.size(); i++) {
        unsigned int VAO = rock.meshes[i].VAO;
        glBindVertexArray(VAO);
        // set attribute pointers for matrix (4 times vec4)
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)0);
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(sizeof(glm::vec4)));
        glEnableVertexAttribArray(5);
        glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(2 * sizeof(glm::vec4)));
        glEnableVertexAttribArray(6);
        glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(3 * sizeof(glm::vec4)));

        glVertexAttribDivisor(3, 1);
        glVertexAttribDivisor(4, 1);
        glVertexAttribDivisor(5, 1);
        glVertexAttribDivisor(6, 1);

        glBindVertexArray(0);
    }

    // 初始化UI控制参数
    // 使用UIControls结构体中的默认值，不需要从camera读取
    // 但需要将UIControls的值同步到camera
    uiControls.fieldOfView = 45.0f;  // 确保使用默认值
    
    // 初始化光源可视化资源 - 生成球体（用于核心）
    Mesh starMesh(generateSphere(1.0f, 32));  // 半径为1，32段
    
    // 初始化天空盒
    unsigned int skyboxVAO, skyboxVBO, skyboxEBO;
    {
        // Cube vertices for skybox (positions only)
        const std::vector<GLfloat> skyboxVertices = {
            // Front face
            -1.0f,  1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
            // Back face
            -1.0f,  1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
            // Left face
            -1.0f,  1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
            // Right face
             1.0f,  1.0f,  1.0f,
             1.0f, -1.0f,  1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
            // Top face
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f, -1.0f,
            // Bottom face
            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f,  1.0f,
             1.0f, -1.0f, -1.0f
        };

        const std::vector<GLuint> skyboxIndices = {
            // Front face
            0, 1, 2, 2, 3, 0,
            // Back face
            4, 5, 6, 6, 7, 4,
            // Left face
            8, 9, 10, 10, 11, 8,
            // Right face
            12, 13, 14, 14, 15, 12,
            // Top face
            16, 17, 18, 18, 19, 16,
            // Bottom face
            20, 21, 22, 22, 23, 20
        };

        glGenVertexArrays(1, &skyboxVAO);
        glGenBuffers(1, &skyboxVBO);
        glGenBuffers(1, &skyboxEBO);

        glBindVertexArray(skyboxVAO);

        glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
        glBufferData(GL_ARRAY_BUFFER, skyboxVertices.size() * sizeof(GLfloat), skyboxVertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, skyboxEBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, skyboxIndices.size() * sizeof(GLuint), skyboxIndices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (void*)0);
        glEnableVertexAttribArray(0);

        glBindVertexArray(0);
    }

    // 加载天空盒 HDR 纹理
    TextureImage::Texture &skyboxTexture = TextureImage::Texture::loadHDRTexture("skybox_hdr", DATA_DIR"/qwantani_moon_noon_puresky_4k.exr");
    if (!skyboxTexture.bind(0)) {
        std::cout << "Failed to load skybox HDR texture" << std::endl;
    }
    
    // 初始化光晕billboard（用于丁达尔效应）
    unsigned int glowVAO, glowVBO;
    {
        // 创建一个简单的quad（用于billboard）
        // 位置使用vec2（x, y），范围从-1到1
        float quadVertices[] = {
            // 位置 (x, y)    纹理坐标
            -1.0f, -1.0f,     0.0f, 0.0f,
             1.0f, -1.0f,     1.0f, 0.0f,
            -1.0f,  1.0f,     0.0f, 1.0f,
             1.0f,  1.0f,     1.0f, 1.0f,
        };
        
        glGenVertexArrays(1, &glowVAO);
        glGenBuffers(1, &glowVBO);
        glBindVertexArray(glowVAO);
        glBindBuffer(GL_ARRAY_BUFFER, glowVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
        
        // 位置属性（vec2）
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        // 纹理坐标属性
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);
        
        glBindVertexArray(0);
    }
    
    // 设置初始相机参数（使用UIControls中的默认值）
    // 这些值已经在UIControls结构体中初始化了
    // 但需要同步到相机对象
    // 确保pitch值在合理范围内（防止异常值）
    if (uiControls.pitch < -90.0f || uiControls.pitch > 90.0f) {
        uiControls.pitch = -45.0f;  // 重置为默认值
    }
    camera.Pitch = uiControls.pitch;
    camera.Yaw = uiControls.yaw;
    camera.Zoom = uiControls.fieldOfView;

    // 根据distance和focusHeight计算相机位置
    // 使用标准的球坐标系统：
    // pitch: 从xz平面向上/向下的角度（仰角/俯角），-90度向下，90度向上
    // yaw: 在xz平面内的旋转角度（方位角），0度指向+z方向，90度指向+x方向
    float pitchRad = glm::radians(uiControls.pitch);
    float yawRad = glm::radians(uiControls.yaw);
    float distance = uiControls.distance;
    
    // 标准球坐标转换，将pitch限制在-90到90度范围内：
    // x = r * cos(pitch) * sin(yaw)
    // y = r * sin(pitch)
    // z = r * cos(pitch) * cos(yaw)
    // 这样当pitch=90度时，y=distance，相机在正上方
    // 当pitch=-90度时，y=-distance，相机在正下方
    float clampedPitch = uiControls.pitch;
    if (clampedPitch > 90.0f) clampedPitch = 90.0f;
    if (clampedPitch < -90.0f) clampedPitch = -90.0f;
    
    float clampedPitchRad = glm::radians(clampedPitch);
    float x = distance * cos(clampedPitchRad) * sin(yawRad);
    float y = distance * sin(clampedPitchRad);
    float z = distance * cos(clampedPitchRad) * cos(yawRad);
    
    glm::vec3 focusPoint(0.0f, uiControls.focusHeight, 0.0f);
    camera.Position = focusPoint + glm::vec3(x, y, z);

    // 直接更新相机向量，确保pitch变化能正确反映
    // Front向量应该指向焦点（从相机位置指向焦点）
    camera.Front = glm::normalize(focusPoint - camera.Position);
    camera.Right = glm::normalize(glm::cross(camera.Front, camera.WorldUp));
    camera.Up = glm::normalize(glm::cross(camera.Right, camera.Front));

    // render loop
    // -----------
    while (!glfwWindowShouldClose(window)) {
        // per-frame time logic
        // --------------------
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Poll events first
        glfwPollEvents();
        
        // Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        
        // 检查ImGui是否想要捕获鼠标/键盘
        bool imguiWantCaptureMouse = ImGui::GetIO().WantCaptureMouse;
        bool imguiWantCaptureKeyboard = ImGui::GetIO().WantCaptureKeyboard;
        
        // 根据cameraMouseControl和ImGui状态设置鼠标模式
        // 优先级：ImGui > cameraMouseControl
        // 如果ImGui想要捕获鼠标，或者没有启用相机鼠标控制，则显示鼠标
        // 只有当启用相机鼠标控制且ImGui不想要捕获鼠标时，才隐藏鼠标
        bool shouldHideMouse = cameraMouseControl && !imguiWantCaptureMouse;
        
        static bool lastShouldHideMouse = false;
        if (shouldHideMouse != lastShouldHideMouse) {
            if (shouldHideMouse) {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                // 重置firstMouse，避免鼠标位置跳跃
                firstMouse = true;
            } else {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            }
            lastShouldHideMouse = shouldHideMouse;
        }

        // input
        // -----
        // 只有在ImGui不想要捕获键盘时才处理输入
        // 注意：即使启用了相机鼠标控制，键盘输入也应该可用（WASD移动）
        if (!imguiWantCaptureKeyboard) {
        processInput(window);
        }

        // 更新相机参数（从UI控制）
        static float lastYaw = uiControls.yaw;
        static float lastPitch = uiControls.pitch;
        static float lastDistance = uiControls.distance;
        static float lastFocusHeight = uiControls.focusHeight;
        static float lastFOV = uiControls.fieldOfView;
        
        // 决定使用哪个pitch和yaw值
        // 如果鼠标控制激活，将camera.Pitch和camera.Yaw映射到-180到180度范围显示在ImGui中
        // 但是计算相机位置时仍然使用实际的camera.Pitch和camera.Yaw值（可能是大值，允许超过90度）
        if (cameraMouseControl) {
            // 将camera.Pitch映射到-180到180度范围（用于ImGui显示）
            // 使用模运算：将角度映射到等效的-180到180度范围
            float mappedPitch = camera.Pitch;
            while (mappedPitch > 180.0f) mappedPitch -= 360.0f;
            while (mappedPitch < -180.0f) mappedPitch += 360.0f;
            
            // 同步映射后的值到uiControls.pitch（用于ImGui显示）
            uiControls.pitch = mappedPitch;
            
            // 将camera.Yaw映射到-180到180度范围（用于ImGui显示）
            float mappedYaw = camera.Yaw;
            while (mappedYaw > 180.0f) mappedYaw -= 360.0f;
            while (mappedYaw < -180.0f) mappedYaw += 360.0f;
            
            // 同步映射后的值到uiControls.yaw（用于ImGui显示）
            uiControls.yaw = mappedYaw;
        }
        
        // 计算相机位置时，如果鼠标控制激活，使用实际的camera.Pitch（可能是大值，允许超过90度）
        // 否则使用uiControls.pitch（-180到180度范围）
        float currentPitch = cameraMouseControl ? camera.Pitch : uiControls.pitch;
        float currentYaw = cameraMouseControl ? camera.Yaw : uiControls.yaw;
        
        // 如果UI参数改变，更新相机
        bool needUpdateCamera = false;
        
        // 如果UI slider被拖动，更新camera的pitch和yaw
        // 无论是鼠标控制还是UI控制，都要检测UI slider的变化
        // 不再限制pitch值范围，允许-5000到5000度的大范围
        
        // 检测pitch和yaw的变化（使用浮点数比较，允许小的误差）
        if (std::abs(lastPitch - uiControls.pitch) > 0.001f) {
            // 如果鼠标控制激活，用户调整ImGui slider时，需要将-180到180度的值转换回实际角度
            // 找到与当前camera.Pitch最接近的等效角度，避免视角突然跳跃
            if (cameraMouseControl) {
                float targetPitch = uiControls.pitch;
                float currentActualPitch = camera.Pitch;
                
                // 将currentActualPitch映射到-180到180度范围
                float normalizedCurrent = currentActualPitch;
                while (normalizedCurrent > 180.0f) normalizedCurrent -= 360.0f;
                while (normalizedCurrent < -180.0f) normalizedCurrent += 360.0f;
                
                // 找到与normalizedCurrent最接近的targetPitch的等效角度
                float diff1 = targetPitch - normalizedCurrent;
                float diff2 = (targetPitch + 360.0f) - normalizedCurrent;
                float diff3 = (targetPitch - 360.0f) - normalizedCurrent;
                
                float minDiff = std::min(std::abs(diff1), std::min(std::abs(diff2), std::abs(diff3)));
                if (std::abs(diff2) == minDiff) {
                    targetPitch += 360.0f;
                } else if (std::abs(diff3) == minDiff) {
                    targetPitch -= 360.0f;
                }
                
                // 保持与原始camera.Pitch相同的"圈数"
                int cycles = static_cast<int>((currentActualPitch - normalizedCurrent) / 360.0f);
                camera.Pitch = targetPitch + cycles * 360.0f;
            } else {
                // 非鼠标控制模式，直接使用uiControls.pitch
                camera.Pitch = uiControls.pitch;
            }
            currentPitch = cameraMouseControl ? camera.Pitch : uiControls.pitch;
            needUpdateCamera = true;
        }
        // 检测yaw的变化（使用浮点数比较，允许小的误差）
        if (std::abs(lastYaw - uiControls.yaw) > 0.001f) {
            // 如果鼠标控制激活，用户调整ImGui slider时，需要将-180到180度的值转换回实际角度
            // 找到与当前camera.Yaw最接近的等效角度，避免视角突然跳跃
            if (cameraMouseControl) {
                float targetYaw = uiControls.yaw;
                float currentActualYaw = camera.Yaw;
                
                // 将currentActualYaw映射到-180到180度范围
                float normalizedCurrent = currentActualYaw;
                while (normalizedCurrent > 180.0f) normalizedCurrent -= 360.0f;
                while (normalizedCurrent < -180.0f) normalizedCurrent += 360.0f;
                
                // 找到与normalizedCurrent最接近的targetYaw的等效角度
                float diff1 = targetYaw - normalizedCurrent;
                float diff2 = (targetYaw + 360.0f) - normalizedCurrent;
                float diff3 = (targetYaw - 360.0f) - normalizedCurrent;
                
                float minDiff = std::min(std::abs(diff1), std::min(std::abs(diff2), std::abs(diff3)));
                if (std::abs(diff2) == minDiff) {
                    targetYaw += 360.0f;
                } else if (std::abs(diff3) == minDiff) {
                    targetYaw -= 360.0f;
                }
                
                // 保持与原始camera.Yaw相同的"圈数"
                int cycles = static_cast<int>((currentActualYaw - normalizedCurrent) / 360.0f);
                camera.Yaw = targetYaw + cycles * 360.0f;
            } else {
                // 非鼠标控制模式，直接使用uiControls.yaw
                camera.Yaw = uiControls.yaw;
            }
            currentYaw = cameraMouseControl ? camera.Yaw : uiControls.yaw;
            needUpdateCamera = true;
        }
        
        // 如果distance、focusHeight或FOV改变，需要更新相机位置
        if (lastDistance != uiControls.distance || 
            lastFocusHeight != uiControls.focusHeight ||
            lastFOV != uiControls.fieldOfView) {
            needUpdateCamera = true;
        }
        
        // 如果鼠标控制激活，每帧都需要更新相机位置（因为pitch/yaw可能被鼠标改变）
        if (cameraMouseControl || needUpdateCamera) {
            camera.Zoom = uiControls.fieldOfView;
            
            // 根据distance和focusHeight更新相机位置
            // 使用当前有效的pitch和yaw值（可能是鼠标控制的，也可能是UI控制的）
            // 使用标准的球坐标系统，但将pitch限制在-90到90度范围内
            // pitch: 从xz平面向上/向下的角度（仰角/俯角），限制在-90到90度
            // yaw: 在xz平面内的旋转角度（方位角），0度指向+z方向，90度指向+x方向
            float clampedPitch = currentPitch;
            if (clampedPitch > 90.0f) clampedPitch = 90.0f;
            if (clampedPitch < -90.0f) clampedPitch = -90.0f;
            
            float pitchRad = glm::radians(clampedPitch);
            float yawRad = glm::radians(currentYaw);
            float distance = uiControls.distance;

            // 标准球坐标转换，pitch被限制在-90到90度范围内：
            // x = r * cos(pitch) * sin(yaw)
            // y = r * sin(pitch)
            // z = r * cos(pitch) * cos(yaw)
            // 这样当pitch=90度时，y=distance，相机在正上方
            // 当pitch=-90度时，y=-distance，相机在正下方
            float x = distance * cos(pitchRad) * sin(yawRad);
            float y = distance * sin(pitchRad);
            float z = distance * cos(pitchRad) * cos(yawRad);

            // 焦点在(0, focusHeight, 0)，相机位置 = 焦点 + 方向向量
            glm::vec3 focusPoint(0.0f, uiControls.focusHeight, 0.0f);
            camera.Position = focusPoint + glm::vec3(x, y, z);

            // 直接更新相机向量（因为Camera类的updateCameraVectors是private的）
            // 我们手动计算并设置Front、Right、Up向量，确保pitch变化能正确反映
            // Front向量应该指向焦点（从相机位置指向焦点）
            camera.Front = glm::normalize(focusPoint - camera.Position);
            camera.Right = glm::normalize(glm::cross(camera.Front, camera.WorldUp));
            camera.Up = glm::normalize(glm::cross(camera.Right, camera.Front));
        }
        
        // 更新last值（在检测到变化并更新相机之后）
        // 在鼠标控制模式下，使用映射后的值更新lastPitch和lastYaw
        // 在非鼠标控制模式下，直接使用uiControls的值
        lastYaw = uiControls.yaw;
        lastPitch = uiControls.pitch;
        lastDistance = uiControls.distance;
        lastFocusHeight = uiControls.focusHeight;
        lastFOV = uiControls.fieldOfView;

        // render
        // ------
        glClearColor(uiControls.bgColor[0], uiControls.bgColor[1], uiControls.bgColor[2], 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // configure transformation matrices
        // 获取当前窗口大小
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        float aspect = (float)width / (float)height;
        glm::mat4 projection = glm::perspective(glm::radians(uiControls.fieldOfView), aspect, 0.1f, 1000.0f);
        glm::mat4 view = camera.GetViewMatrix();
        
        // Render skybox first (before everything else)
        glDepthFunc(GL_LEQUAL);  // Change depth function so depth test passes when values are equal to depth buffer's content
        skyboxShader.use();
        // Remove translation from view matrix for skybox
        glm::mat4 viewNoTranslation = glm::mat4(glm::mat3(view));
        skyboxShader.setMat4("u_view", viewNoTranslation);
        skyboxShader.setMat4("u_projection", projection);
        
        // Bind skybox texture
        TextureImage::Texture::getTexture("skybox_hdr").bind(0);
        skyboxShader.setInt("u_hdrTexture", 0);
        
        // Render skybox
        glBindVertexArray(skyboxVAO);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
        
        glDepthFunc(GL_LESS);  // Set depth function back to default
        
        // 检查小行星数量和半径是否改变，如果改变则重新生成
        static unsigned int lastAsteroidCount = uiControls.asteroidCount;
        static float lastAsteroidRadius = uiControls.asteroidRadius;
        if (uiControls.asteroidCount != lastAsteroidCount || 
            uiControls.asteroidRadius != lastAsteroidRadius) {
            // 限制数量在合理范围内
            if (uiControls.asteroidCount > 15000) uiControls.asteroidCount = 15000;
            if (uiControls.asteroidCount < 1) uiControls.asteroidCount = 1;
            
            amount = uiControls.asteroidCount;
            generateAsteroids(amount, uiControls.asteroidRadius);
            
            // 更新VBO
            glBindBuffer(GL_ARRAY_BUFFER, buffer);
            glBufferSubData(GL_ARRAY_BUFFER, 0, amount * sizeof(glm::mat4), &modelMatrices[0]);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            
            lastAsteroidCount = uiControls.asteroidCount;
            lastAsteroidRadius = uiControls.asteroidRadius;
        }
        
        // update asteroid rotation - 让小行星围绕中心旋转
        // 每帧更新小行星的变换矩阵，实现公转效果
        static float asteroidRotationAngle = 0.0f;
        asteroidRotationAngle += deltaTime * uiControls.asteroidRotationSpeed;  // 公转速度（度/秒），可以调整
        
        // 更新每个小行星的变换矩阵
        for (unsigned int i = 0; i < amount; i++) {
            // 基于保存的初始信息计算新位置
            // initialAngle已经是度数，直接加上旋转角度
            float newAngle = asteroidInfos[i].initialAngle + asteroidRotationAngle;
            float radians = glm::radians(newAngle);
            
            // 计算新位置（保持原有距离）
            float x = sin(radians) * asteroidInfos[i].distance;
            float z = cos(radians) * asteroidInfos[i].distance;
            
            // 重新构建变换矩阵
            glm::mat4 model = glm::mat4(1.0f);
            // 1. 平移：新位置
            model = glm::translate(model, glm::vec3(x, asteroidInfos[i].y, z));
            
            // 2. 缩放：保持原有缩放
            model = glm::scale(model, glm::vec3(asteroidInfos[i].scale));
            
            // 3. 旋转：保持原有旋转，并添加自转
            float rotAngle = asteroidInfos[i].rotAngle + asteroidRotationAngle * 2.0f;  // 自转速度
            model = glm::rotate(model, glm::radians(rotAngle), glm::vec3(0.4f, 0.6f, 0.8f));
            
            modelMatrices[i] = model;
        }
        
        // 更新VBO数据
        glBindBuffer(GL_ARRAY_BUFFER, buffer);
        glBufferSubData(GL_ARRAY_BUFFER, 0, amount * sizeof(glm::mat4), &modelMatrices[0]);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        
        // Draw ImGui UI
        drawImGuiUI();
        
        // 获取当前时间（用于彩虹颜色和星核闪烁效果）
        float currentTime = static_cast<float>(glfwGetTime());
        
        // 计算彩虹颜色（低饱和度）
        float hue = std::fmod(currentTime * 60.0f, 360.0f);  // 60度/秒的循环速度
        float saturation = 0.5f;  // 低饱和度
        float value = 1.0f;  // 最大亮度
        glm::vec3 rainbowColor = hsvToRgb(hue, saturation, value);
        
        // 更新光源颜色为彩虹色
        uiControls.lightColor[0] = rainbowColor.r;
        uiControls.lightColor[1] = rainbowColor.g;
        uiControls.lightColor[2] = rainbowColor.b;
        
        // draw asteroids
        asteroidShader.use();
        asteroidShader.setMat4("projection", projection);
        asteroidShader.setMat4("view", view);
        // 光源位置可由imgui中的光照控制参数调整
        // 传递光照参数
        asteroidShader.setVec3("lightPos", 
            uiControls.lightPos[0], 
            uiControls.lightPos[1], 
            uiControls.lightPos[2]);
        asteroidShader.setVec3("lightColor", 
            uiControls.lightColor[0], 
            uiControls.lightColor[1], 
            uiControls.lightColor[2]);
        asteroidShader.setFloat("lightIntensity", uiControls.lightIntensity);
        
        // 传递相机位置（用于计算镜面反射）
        asteroidShader.setVec3("viewPos", 
            camera.Position.x, 
            camera.Position.y, 
            camera.Position.z);
        
        // 设置材质参数（可以根据需要调整）
        asteroidShader.setVec3("materialAmbient", 0.2f, 0.2f, 0.2f);  // 环境光系数
        asteroidShader.setVec3("materialDiffuse", 0.6f, 0.6f, 0.6f);  // 漫反射系数
        asteroidShader.setVec3("materialSpecular", 0.3f, 0.3f, 0.3f); // 镜面反射系数
        asteroidShader.setFloat("materialShininess", 32.0f);          // 高光指数
        
        for (unsigned int i = 0; i < rock.meshes.size(); i++) {
            glBindVertexArray(rock.meshes[i].VAO);
            glDrawArraysInstanced(GL_TRIANGLES, 0, static_cast<unsigned int>(rock.meshes[i].vertices.size()), amount);
            glBindVertexArray(0);
        }

        // 渲染光源可视化 - 丁达尔效应光晕
        // -----------------
        glm::vec3 lightPosition = glm::vec3(
            uiControls.lightPos[0],
            uiControls.lightPos[1],
            uiControls.lightPos[2]
        );
        
        // 启用混合，实现光晕效果
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);  // 加法混合，让光晕更亮
        glDisable(GL_DEPTH_TEST);  // 禁用深度测试，让光晕能正确叠加
        glDepthMask(GL_FALSE);  // 禁用深度写入
        
        // 渲染多层光晕billboard（从大到小，模拟丁达尔效应）
        glowShader.use();
        glowShader.setMat4("projection", projection);
        glowShader.setMat4("view", view);
        glowShader.setVec3("lightPos", lightPosition.x, lightPosition.y, lightPosition.z);
        glowShader.setVec3("lightColor", 
            uiControls.lightColor[0],
            uiControls.lightColor[1],
            uiControls.lightColor[2]);
        
        // 渲染多层光晕（从外到内，逐渐变小变亮）
        // 外层光晕（最大，最透明）
        glowShader.setFloat("glowSize", 30.0f);
        glowShader.setFloat("glowIntensity", 0.3f);
        glBindVertexArray(glowVAO);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        
        // 中层光晕
        glowShader.setFloat("glowSize", 20.0f);
        glowShader.setFloat("glowIntensity", 0.5f);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        
        // 内层光晕
        glowShader.setFloat("glowSize", 12.0f);
        glowShader.setFloat("glowIntensity", 0.7f);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        
        glBindVertexArray(0);
        
        // 渲染核心球体（不透明，较小）
        starShader.use();
        starShader.setMat4("projection", projection);
        starShader.setMat4("view", view);
        
        starShader.setFloat("time", currentTime);
        starShader.setVec3("lightColor", 
            uiControls.lightColor[0],
            uiControls.lightColor[1],
            uiControls.lightColor[2]);
        starShader.setVec3("viewPos", 
            camera.Position.x, 
            camera.Position.y, 
            camera.Position.z);
        
        glm::mat4 lightModel = glm::mat4(1.0f);
        lightModel = glm::translate(lightModel, lightPosition);
        lightModel = glm::scale(lightModel, glm::vec3(4.0f));  // 核心大小
        starShader.setMat4("model", lightModel);
        
        // 核心球体使用不透明渲染
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        starMesh.Draw(starShader);
        
        // 恢复设置
        glDisable(GL_BLEND);

        // Render ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        
        // glfw: swap buffers
        // -------------------------------------------------------------------------------
        glfwSwapBuffers(window);
    }
    
    // Cleanup ImGui
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    // 清理资源
    delete[] modelMatrices;
    delete[] asteroidInfos;
    glDeleteBuffers(1, &buffer);
    
    // 清理天空盒资源
    glDeleteVertexArrays(1, &skyboxVAO);
    glDeleteBuffers(1, &skyboxVBO);
    glDeleteBuffers(1, &skyboxEBO);
    
    // starMesh会在析构时自动清理
    // 清理光晕billboard资源
    glDeleteVertexArrays(1, &glowVAO);
    glDeleteBuffers(1, &glowVBO);

    glfwTerminate();
    return 0;
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // 按L键切换鼠标控制视角模式
    // 参考hand项目的实现：按L键锁定/解锁相机
    static bool lKeyPressed = false;
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS && !lKeyPressed) {
        cameraMouseControl = !cameraMouseControl;
        lKeyPressed = true;
        std::cout << "Camera mouse control: " << (cameraMouseControl ? "ON" : "OFF") << std::endl;
    } else if (glfwGetKey(window, GLFW_KEY_L) == GLFW_RELEASE) {
        lKeyPressed = false;
    }

    // 实现WASD键控制相机移动
    // 参考hand项目的键盘控制逻辑，但使用Camera类的ProcessKeyboard方法
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);
    
    // 不同步UI控制参数，保持ImGui slider的值固定
    // 这样过键盘控制相机移动，而UI参数保持不变
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}

// glfw: whenever the mouse moves, this callback is called
// -------------------------------------------------------
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    // 如果ImGui想要捕获鼠标，不处理鼠标移动
    if (ImGui::GetIO().WantCaptureMouse) {
        return;
    }
    
    // 只有在启用相机鼠标控制时才处理鼠标移动
    // 参考hand项目：只有当mouse_dragging && !camera_locked时才处理
    if (!cameraMouseControl) {
        // 更新lastX和lastY，避免下次启用时视角跳跃
        lastX = static_cast<float>(xposIn);
        lastY = static_cast<float>(yposIn);
        firstMouse = true;
        return;
    }
    
    // 参考hand项目的cursor_position_callback逻辑
    // 但适配到Rock-cmake的Camera类，使用ProcessMouseMovement方法
    
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    // 处理第一次鼠标输入，避免视角突然跳跃
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
        return; // 第一次只更新lastX和lastY，不处理移动
    }

    // 计算鼠标偏移量
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // 注意这里 reversed，因为y坐标是从底部往顶部递增的

    // 更新lastX和lastY
    lastX = xpos;
    lastY = ypos;

    // 调用Camera类的ProcessMouseMovement方法
    // Camera类内部会处理sensitivity（在camera.h中定义为0.1f）和pitch限制
    // 使用constrainPitch=false来允许pitch超过90度，继续旋转视角
    camera.ProcessMouseMovement(xoffset, yoffset, false);
    
    // 额外确保pitch值在合理范围内（防止累加导致异常值）
    // 虽然ProcessMouseMovement已经限制了，但为了安全起见，再次检查
    // 但是，允许pitch值超出-89到89度范围，因为会在主循环中归一化
    // 这样可以避免视角突然跳跃
    
    // 不同步UI控制参数，保持ImGui slider的值固定
    // 这通过鼠标控制视角，而UI参数保持不变
}


// glfw: whenever the mouse scroll wheel scrolls, this callback is called
// ----------------------------------------------------------------------
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    // 如果ImGui想要捕获鼠标，不处理滚轮
    if (ImGui::GetIO().WantCaptureMouse) {
        return;
    }
    // 始终允许滚轮缩放（无论是否启用鼠标控制视角）
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
    // 不同步UI控制参数，保持ImGui slider的值固定
    // 这样通过滚轮控制FOV，而UI参数保持不变
}

// Draw ImGui UI
void drawImGuiUI() {
    // Create control window
    ImGui::Begin("Control Panel");
    
    // Camera controls
    if (ImGui::CollapsingHeader("Camera Control", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("Field of View", &uiControls.fieldOfView, 1.0f, 120.0f);

        // 显示pitch slider（无论是鼠标控制还是UI控制，都使用uiControls.pitch）
        // 当鼠标控制激活时，uiControls.pitch会在主循环中被同步为camera.Pitch（可能很大，如5000度）
        // 使用SliderFloat，范围限制在-180到180度
        ImGui::SliderFloat("Pitch (degrees)", &uiControls.pitch, -180.0f, 180.0f);
        
        // 如果鼠标控制激活，显示提示信息
        if (cameraMouseControl) {
            ImGui::SameLine();
            ImGui::Text("(Mouse Control Active)");
        }

        ImGui::SliderAngle("Yaw", &uiControls.yaw);
        ImGui::SliderFloat("Focus Height", &uiControls.focusHeight, -50.0f, 50.0f);
        ImGui::SliderFloat("Distance", &uiControls.distance, 10.0f, 500.0f);
    }
    
    // Color controls
    if (ImGui::CollapsingHeader("Color Control")) {
        ImGui::ColorEdit3("Background Color", uiControls.bgColor);
    }
    
    // Light controls
    if (ImGui::CollapsingHeader("Lighting Control")) {
        ImGui::SliderFloat3("Light Position", uiControls.lightPos, -100.0f, 100.0f);
        ImGui::ColorEdit3("Light Color", uiControls.lightColor);
        ImGui::SliderFloat("Light Intensity", &uiControls.lightIntensity, 0.0f, 5.0f);
    }
    
    // Asteroid controls
    if (ImGui::CollapsingHeader("Asteroid Control", ImGuiTreeNodeFlags_DefaultOpen)) {
        int asteroidCount = static_cast<int>(uiControls.asteroidCount);
        ImGui::SliderInt("Asteroid Count", &asteroidCount, 1, 15000);
        uiControls.asteroidCount = static_cast<unsigned int>(asteroidCount);
        
        ImGui::SliderFloat("Orbit Radius", &uiControls.asteroidRadius, 50.0f, 300.0f);
        ImGui::SliderFloat("Rotation Speed", &uiControls.asteroidRotationSpeed, 0.0f, 50.0f);
    }
    
    // Display FPS and mouse control status
    ImGui::Separator();
    ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
    ImGui::Text("Mouse Control: %s (Press L to toggle)", cameraMouseControl ? "ON" : "OFF");
    ImGui::Text("Tip: Press L to toggle mouse control mode");
    
    ImGui::End();
}