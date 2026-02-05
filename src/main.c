#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#define WIDTH 800
#define HEIGHT 800

// Quad for full-screen shader
static const float quad_vertices[] = {
    -1.f, -1.f,
     1.f, -1.f,
     1.f,  1.f,
    -1.f,  1.f
};

static const unsigned int quad_indices[] = {
    0, 1, 2,
    2, 3, 0
};

// Camera
float camX = 0.0f, camY = 1.5f, camZ = 6.0f; // start behind BH, slightly above
float yaw = -90.0f, pitch = -10.0f;         // look slightly down
float lastX = WIDTH/2.0f, lastY = HEIGHT/2.0f;
float camSpeed = 0.1f;
int firstMouse = 1;

// Mouse callback
void mouse_callback(GLFWwindow* window, double xpos, double ypos){
    if(firstMouse){
        lastX = xpos;
        lastY = ypos;
        firstMouse = 0;
    }
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed y
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if(pitch > 89.0f) pitch = 89.0f;
    if(pitch < -89.0f) pitch = -89.0f;
}

// Input
void processInput(GLFWwindow* window){
    // Forward/back relative to view
    float dirX = cosf(yaw*M_PI/180.0f)*cosf(pitch*M_PI/180.0f);
    float dirY = sinf(pitch*M_PI/180.0f);
    float dirZ = sinf(yaw*M_PI/180.0f)*cosf(pitch*M_PI/180.0f);

    // Cross product for strafing (right vector)
    float rightX = -sinf(yaw*M_PI/180.0f);
    float rightY = 0.0f;
    float rightZ = cosf(yaw*M_PI/180.0f);

    if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS){
        camX += dirX*camSpeed;
        camY += dirY*camSpeed;
        camZ += dirZ*camSpeed;
    }
    if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS){
        camX -= dirX*camSpeed;
        camY -= dirY*camSpeed;
        camZ -= dirZ*camSpeed;
    }
    if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS){
        camX -= rightX*camSpeed;
        camY -= rightY*camSpeed;
        camZ -= rightZ*camSpeed;
    }
    if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS){
        camX += rightX*camSpeed;
        camY += rightY*camSpeed;
        camZ += rightZ*camSpeed;
    }
    if(glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) camY -= camSpeed;
    if(glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) camY += camSpeed;

    // Clamp distance from black hole at origin
    float maxDist = 20.0f;
    float dist = sqrtf(camX*camX + camY*camY + camZ*camZ);
    if(dist > maxDist){
        camX *= maxDist/dist;
        camY *= maxDist/dist;
        camZ *= maxDist/dist;
    }
}

// Load & compile shader
static char* load_file(const char* path){
    FILE* f = fopen(path,"rb");
    if(!f) return NULL;
    fseek(f,0,SEEK_END);
    long len = ftell(f);
    rewind(f);
    char* data = malloc(len+1);
    fread(data,1,len,f);
    data[len]=0;
    fclose(f);
    return data;
}

GLuint compile_shader(const char* path, GLenum type){
    char* src = load_file(path);
    if(!src){ printf("Failed to load shader: %s\n", path); exit(1); }

    GLuint s = glCreateShader(type);
    glShaderSource(s,1,(const char**)&src,NULL);
    glCompileShader(s);
    free(src);

    int ok;
    glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){
        char log[1024];
        glGetShaderInfoLog(s,1024,NULL,log);
        printf("Shader error:\n%s\n",log);
        exit(1);
    }
    return s;
}

int main(){
    if(!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WIDTH,HEIGHT,"Black Hole 3D",NULL,NULL);
    if(!window){ glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if(!gladLoadGL()) { printf("Failed to init GLAD\n"); return -1; }
    printf("OpenGL version: %s\n", glGetString(GL_VERSION));

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);

    // VAO/VBO setup
    GLuint vao,vbo,ebo;
    glGenVertexArrays(1,&vao);
    glGenBuffers(1,&vbo);
    glGenBuffers(1,&ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(quad_vertices),quad_vertices,GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(quad_indices),quad_indices,GL_STATIC_DRAW);

    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,2*sizeof(float),0);
    glEnableVertexAttribArray(0);

    // Shaders
    GLuint vs = compile_shader("shaders/bh3d.vert",GL_VERTEX_SHADER);
    GLuint fs = compile_shader("shaders/bh3d.frag",GL_FRAGMENT_SHADER);
    GLuint prog = glCreateProgram();
    glAttachShader(prog,vs);
    glAttachShader(prog,fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    while(!glfwWindowShouldClose(window)){
        processInput(window);
        glClearColor(0.0f,0.0f,0.0f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(prog);

        // Camera uniforms
        GLint locCam = glGetUniformLocation(prog,"u_camPos");
        glUniform3f(locCam,camX,camY,camZ);

        float dirX = cosf(yaw*M_PI/180.0f)*cosf(pitch*M_PI/180.0f);
        float dirY = sinf(pitch*M_PI/180.0f);
        float dirZ = sinf(yaw*M_PI/180.0f)*cosf(pitch*M_PI/180.0f);
        GLint locDir = glGetUniformLocation(prog,"u_camDir");
        glUniform3f(locDir,dirX,dirY,dirZ);

        GLint locTime = glGetUniformLocation(prog,"u_time");
        glUniform1f(locTime,(float)glfwGetTime());

        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES,6,GL_UNSIGNED_INT,0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
