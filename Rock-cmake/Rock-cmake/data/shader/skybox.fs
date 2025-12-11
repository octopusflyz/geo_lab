#version 330 core
in vec3 texCoord;

out vec4 out_color;

uniform sampler2D u_hdrTexture;

const float PI = 3.14159265359;

void main() {
    vec3 dir = normalize(texCoord);
    
    // Equirectangular projection coordinate calculation
    float phi = atan(dir.z, dir.x);
    float theta = asin(dir.y);
    
    float u = 0.5 + 0.5 * phi / PI;  // phi from [-PI, PI] to [0, 1]
    float v = 0.5 - theta / PI;       // theta from [-PI/2, PI/2] to [0, 1]
    // Ensure coordinates are in valid range
    u = clamp(u, 0.0, 1.0);
    v = clamp(v, 0.0, 1.0);

    out_color = texture(u_hdrTexture, vec2(u, v));
}

