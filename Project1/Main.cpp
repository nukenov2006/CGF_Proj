#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>

struct Segment {
    float x, y;
};

static const char* vs_src = R"(#version 330 core
layout (location = 0) in vec2 aPos;
uniform vec2 offset;
void main() {
    gl_Position = vec4(aPos + offset, 0.0, 1.0);
}
)";

static const char* fs_src = R"(#version 330 core
out vec4 FragColor;
void main() {
    vec2 uv = gl_PointCoord - vec2(0.5);
    float r = length(uv);
    if (r > 0.5) discard;
    FragColor = vec4(0.2, 1.0, 0.2, 1.0);
}
)";

GLuint compileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(s, 512, nullptr, log);
        std::cerr << "Shader error:\n" << log << std::endl;
    }
    return s;
}

GLuint createProgram(const char* vs, const char* fs) {
    GLuint v = compileShader(GL_VERTEX_SHADER, vs);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v);
    glDeleteShader(f);
    return p;
}

float angle = 0.0f;
float speed = 0.005f;
float turnSpeed = 0.05f;
float segDist = 0.12f;
float moveTimer = 0.0f;
float moveDelay = 0.015f;

std::vector<Segment> worm = {
    {0.0f, 0.0f},
    {-0.12f, 0.0f},
    {-0.24f, 0.0f},
    {-0.36f, 0.0f}
};

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        angle += turnSpeed;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        angle -= turnSpeed;
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 600, "1234", NULL, NULL);
    if (!window) return -1;
    glfwMakeContextCurrent(window);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    GLuint prog = createProgram(vs_src, fs_src);

    float verts[] = { 0.0f, 0.0f };
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glUseProgram(prog);
    glEnable(GL_PROGRAM_POINT_SIZE);

    double lastTime = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        double current = glfwGetTime();
        float delta = float(current - lastTime);
        lastTime = current;
        moveTimer += delta;

        processInput(window);

        if (moveTimer >= moveDelay) {
            moveTimer = 0.0f;
            worm[0].x += cos(angle) * speed;
            worm[0].y += sin(angle) * speed;
            for (size_t i = 1; i < worm.size(); ++i) {
                float dx = worm[i - 1].x - worm[i].x;
                float dy = worm[i - 1].y - worm[i].y;
                float dist = sqrt(dx * dx + dy * dy);
                float diff = dist - segDist;
                if (fabs(diff) > 0.0001f) {
                    worm[i].x += (dx / dist) * diff;
                    worm[i].y += (dy / dist) * diff;
                }
            }
        }

        glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(prog);
        glBindVertexArray(VAO);

        for (size_t i = 0; i < worm.size(); ++i) {
            glUniform2f(glGetUniformLocation(prog, "offset"), worm[i].x, worm[i].y);
            glPointSize(80.0f - i * 10.0f);
            glDrawArrays(GL_POINTS, 0, 1);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
