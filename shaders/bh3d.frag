#version 430 core
out vec4 FragColor;

in vec2 vUV;

uniform vec3 u_camPos;
uniform vec3 u_camDir;
uniform float u_time;

// Constants
const float BH_RADIUS = 0.5;      // Schwarzschild radius
const float LIGHT_SPEED = 1.0;
const int MAX_STEPS = 200;
const float MAX_DIST = 50.0;
const float EPSILON = 0.001;

// Accretion disk
vec3 diskColor(vec3 p){
    float r = length(p.xz);
    float t = atan(p.z,p.x)/3.1415 + 0.5;
    float intensity = smoothstep(1.2,3.0, r);
    return vec3(1.0,0.6,0.2) * intensity;
}

// Simple ray marching with lensing
vec3 traceRay(vec3 ro, vec3 rd){
    vec3 color = vec3(0.0);
    float t = 0.0;

    for(int i=0;i<MAX_STEPS;i++){
        vec3 pos = ro + rd * t;
        float r = length(pos);

        // Event horizon
        if(r < BH_RADIUS){
            color = vec3(0.0);
            break;
        }

        // Simple lensing: bend rays near BH
        vec3 dirToCenter = normalize(-pos);
        float bend = 0.05/r; // tweak strength
        rd = normalize(rd + bend * dirToCenter);

        // Accretion disk color
        if(abs(pos.y)<0.05 && r>1.2 && r<4.0){
            color += diskColor(pos);
        }

        t += 0.05;
        if(t > MAX_DIST) break;
    }
    return color;
}

void main(){
    // Compute ray direction from camera
    vec3 forward = normalize(u_camDir);
    vec3 right = normalize(cross(forward, vec3(0,1,0)));
    vec3 up = cross(right, forward);

    // Screen coordinates
    float aspect = 1.0; // already square
    vec2 uv = (vUV - 0.5) * 2.0;
    uv.x *= aspect;

    vec3 rd = normalize(forward + uv.x*right + uv.y*up);

    vec3 col = traceRay(u_camPos, rd);

    // Simple gamma
    FragColor = vec4(pow(col, vec3(0.4545)),1.0);
}
