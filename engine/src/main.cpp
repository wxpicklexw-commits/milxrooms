#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {
constexpr int WIDTH = 1280;
constexpr int HEIGHT = 720;

const char* vertexShader = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPosition;
uniform float uAspect;
uniform float uTime;
out vec3 vColor;
void main() {
    float c = cos(uTime * 0.35), s = sin(uTime * 0.35);
    mat2 r = mat2(c,-s,s,c);
    vec2 p = r * aPosition.xy;
    p.x /= max(uAspect, 0.001);
    gl_Position = vec4(p, aPosition.z, 1.0);
    vColor = vec3(0.18 + aPosition.y*0.12, 0.68 + aPosition.x*0.08, 0.78);
})GLSL";

const char* fragmentShader = R"GLSL(
#version 330 core
in vec3 vColor;
out vec4 color;
void main() { color = vec4(vColor, 1.0); }
)GLSL";

GLuint compile(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Shader compile failed:\n%s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint makeProgram() {
    GLuint vs = compile(GL_VERTEX_SHADER, vertexShader);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fragmentShader);
    if (!vs || !fs) return 0;
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096]{};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Program link failed:\n%s\n", log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

void framebufferSize(GLFWwindow*, int w, int h) {
    glViewport(0, 0, w, h);
}
}

int main() {
    if (!glfwInit()) {
        std::fprintf(stderr, "MILX Engine: GLFW initialization failed. Check the graphics driver and GLFW package.\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "MILX Engine | Editor Shell", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "MILX Engine: Could not create an OpenGL 3.3 window. Update the GPU driver or check OpenGL support.\n");
        glfwTerminate();
        return 2;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, framebufferSize);

    glewExperimental = GL_TRUE;
    GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK) {
        std::fprintf(stderr, "MILX Engine: GLEW initialization failed: %s\n", glewGetErrorString(glewStatus));
        glfwDestroyWindow(window);
        glfwTerminate();
        return 3;
    }
    glGetError(); // Clear GLEW's harmless core-profile probe error.

    GLuint program = makeProgram();
    if (!program) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 4;
    }

    const float vertices[] = {
         0.0f,  0.62f, 0.0f,
        -0.52f, -0.38f, 0.0f,
         0.52f, -0.38f, 0.0f
    };
    GLuint vao = 0, vbo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    const GLint aspectLoc = glGetUniformLocation(program, "uAspect");
    const GLint timeLoc = glGetUniformLocation(program, "uTime");
    while (!glfwWindowShouldClose(window)) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GLFW_TRUE);

        int w = 0, h = 0;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.018f, 0.023f, 0.032f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(program);
        glUniform1f(aspectLoc, h > 0 ? static_cast<float>(w) / static_cast<float>(h) : 1.0f);
        glUniform1f(timeLoc, static_cast<float>(glfwGetTime()));
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
