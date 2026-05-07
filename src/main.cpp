#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {

struct Camera {
    glm::vec3 position{0.0f, 0.0f, 3.0f};
    glm::vec3 front{0.0f, 0.0f, -1.0f};
    glm::vec3 up{0.0f, 1.0f, 0.0f};
    glm::vec3 right{1.0f, 0.0f, 0.0f};
    glm::vec3 worldUp{0.0f, 1.0f, 0.0f};
    float yaw = -90.0f;
    float pitch = 0.0f;
    float fov = 45.0f;

    void updateVectors() {
        glm::vec3 newFront;
        newFront.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        newFront.y = sin(glm::radians(pitch));
        newFront.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        front = glm::normalize(newFront);
        right = glm::normalize(glm::cross(front, worldUp));
        up = glm::normalize(glm::cross(right, front));
    }
};

struct AppState {
    Camera camera;
    float lastX = 400.0f;
    float lastY = 300.0f;
    bool firstMouse = true;
    float deltaTime = 0.0f;
    float lastFrame = 0.0f;
};

std::string readTextFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::in);
    if (!file.is_open()) {
        return {};
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

std::filesystem::path resolveShaderPath(const std::string& relativePath) {
    std::filesystem::path candidates[] = {
        std::filesystem::path(relativePath),
        std::filesystem::path("../") / relativePath,
        std::filesystem::path("../../") / relativePath
    };
    for (const auto& path : candidates) {
        if (std::filesystem::exists(path)) {
            return path;
        }
    }
    return {};
}

GLuint compileShader(GLenum type, const std::string& source) {
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compilation failed: " << infoLog << "\n";
    }
    return shader;
}

GLuint createProgram(const std::string& vertSource, const std::string& fragSource) {
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragSource);

    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::cerr << "Program linking failed: " << infoLog << "\n";
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

void framebufferSizeCallback(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    auto* state = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!state) {
        return;
    }

    float x = static_cast<float>(xpos);
    float y = static_cast<float>(ypos);

    if (state->firstMouse) {
        state->lastX = x;
        state->lastY = y;
        state->firstMouse = false;
    }

    float xoffset = x - state->lastX;
    float yoffset = state->lastY - y;
    state->lastX = x;
    state->lastY = y;

    const float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    state->camera.yaw += xoffset;
    state->camera.pitch += yoffset;

    if (state->camera.pitch > 89.0f) {
        state->camera.pitch = 89.0f;
    }
    if (state->camera.pitch < -89.0f) {
        state->camera.pitch = -89.0f;
    }

    state->camera.updateVectors();
}

void scrollCallback(GLFWwindow* window, double, double yoffset) {
    auto* state = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!state) {
        return;
    }

    state->camera.fov -= static_cast<float>(yoffset);
    if (state->camera.fov < 20.0f) {
        state->camera.fov = 20.0f;
    }
    if (state->camera.fov > 70.0f) {
        state->camera.fov = 70.0f;
    }
}

// Menangani input dasar agar aplikasi bisa ditutup dengan ESC.
void processInput(GLFWwindow* window, AppState& state) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }

    const float speed = 2.5f * state.deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        state.camera.position += state.camera.front * speed;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        state.camera.position -= state.camera.front * speed;
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        state.camera.position -= state.camera.right * speed;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        state.camera.position += state.camera.right * speed;
    }
}

}  // namespace

int main() {
    AppState state;
    state.camera.updateVectors();

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(800, 600, "Simulasi 3D Memasak Indomie", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetWindowUserPointer(window, &state);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGL(glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    const std::filesystem::path vertPath = resolveShaderPath("shaders/basic.vert");
    const std::filesystem::path fragPath = resolveShaderPath("shaders/basic.frag");
    const std::string vertSource = readTextFile(vertPath);
    const std::string fragSource = readTextFile(fragPath);
    if (vertSource.empty() || fragSource.empty()) {
        std::cerr << "Failed to load shader sources.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    GLuint program = createProgram(vertSource, fragSource);

    float vertices[] = {
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,

        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
         0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,

        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,

         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,

        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f
    };

    GLuint vao = 0;
    GLuint vbo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Loop render utama: membersihkan framebuffer dengan warna gelap dan memproses input.
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = static_cast<float>(glfwGetTime());
        state.deltaTime = currentFrame - state.lastFrame;
        state.lastFrame = currentFrame;

        processInput(window, state);

        glClearColor(0.12f, 0.12f, 0.14f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(program);

        glm::mat4 view = glm::lookAt(state.camera.position, state.camera.position + state.camera.front, state.camera.up);
        glm::mat4 proj = glm::perspective(glm::radians(state.camera.fov), 800.0f / 600.0f, 0.1f, 100.0f);

        glUniformMatrix4fv(glGetUniformLocation(program, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(program, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));

        glm::vec3 lightPos(2.0f, 2.0f, 2.0f);
        glUniform3fv(glGetUniformLocation(program, "uLightPos"), 1, glm::value_ptr(lightPos));
        glUniform3fv(glGetUniformLocation(program, "uViewPos"), 1, glm::value_ptr(state.camera.position));
        glUniform3f(glGetUniformLocation(program, "uLightColor"), 1.0f, 1.0f, 1.0f);

        auto drawCube = [&](const glm::mat4& model, const glm::vec3& color) {
            glUniformMatrix4fv(glGetUniformLocation(program, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
            glUniform3fv(glGetUniformLocation(program, "uObjectColor"), 1, glm::value_ptr(color));
            glBindVertexArray(vao);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        };

        glm::mat4 floorModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.6f, 0.0f));
        floorModel = glm::scale(floorModel, glm::vec3(6.0f, 0.2f, 6.0f));
        drawCube(floorModel, glm::vec3(0.4f, 0.4f, 0.45f));

        glm::mat4 stoveModel = glm::translate(glm::mat4(1.0f), glm::vec3(-0.8f, -0.1f, 0.0f));
        stoveModel = glm::scale(stoveModel, glm::vec3(1.2f, 0.4f, 1.2f));
        drawCube(stoveModel, glm::vec3(0.15f, 0.15f, 0.18f));

        glm::mat4 burnerModel = glm::translate(glm::mat4(1.0f), glm::vec3(-0.8f, 0.15f, 0.0f));
        burnerModel = glm::scale(burnerModel, glm::vec3(0.7f, 0.08f, 0.7f));
        drawCube(burnerModel, glm::vec3(0.08f, 0.08f, 0.1f));

        glm::mat4 knobLeft = glm::translate(glm::mat4(1.0f), glm::vec3(-1.2f, -0.05f, 0.55f));
        knobLeft = glm::scale(knobLeft, glm::vec3(0.15f, 0.08f, 0.15f));
        drawCube(knobLeft, glm::vec3(0.25f, 0.25f, 0.28f));

        glm::mat4 knobRight = glm::translate(glm::mat4(1.0f), glm::vec3(-0.4f, -0.05f, 0.55f));
        knobRight = glm::scale(knobRight, glm::vec3(0.15f, 0.08f, 0.15f));
        drawCube(knobRight, glm::vec3(0.25f, 0.25f, 0.28f));

        glm::mat4 potModel = glm::translate(glm::mat4(1.0f), glm::vec3(-0.8f, 0.35f, 0.0f));
        potModel = glm::scale(potModel, glm::vec3(0.6f, 0.5f, 0.6f));
        drawCube(potModel, glm::vec3(0.6f, 0.6f, 0.62f));

        glm::mat4 potLid = glm::translate(glm::mat4(1.0f), glm::vec3(-0.8f, 0.65f, 0.0f));
        potLid = glm::scale(potLid, glm::vec3(0.62f, 0.08f, 0.62f));
        drawCube(potLid, glm::vec3(0.55f, 0.55f, 0.58f));

        glm::mat4 handleLeft = glm::translate(glm::mat4(1.0f), glm::vec3(-1.15f, 0.38f, 0.0f));
        handleLeft = glm::scale(handleLeft, glm::vec3(0.2f, 0.08f, 0.1f));
        drawCube(handleLeft, glm::vec3(0.2f, 0.2f, 0.22f));

        glm::mat4 handleRight = glm::translate(glm::mat4(1.0f), glm::vec3(-0.45f, 0.38f, 0.0f));
        handleRight = glm::scale(handleRight, glm::vec3(0.2f, 0.08f, 0.1f));
        drawCube(handleRight, glm::vec3(0.2f, 0.2f, 0.22f));

        glm::mat4 waterModel = glm::translate(glm::mat4(1.0f), glm::vec3(-0.8f, 0.45f, 0.0f));
        waterModel = glm::scale(waterModel, glm::vec3(0.5f, 0.1f, 0.5f));
        drawCube(waterModel, glm::vec3(0.15f, 0.35f, 0.55f));

        glm::mat4 noodleModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.9f, 0.0f, -0.4f));
        noodleModel = glm::rotate(noodleModel, currentFrame * glm::radians(20.0f), glm::vec3(0.3f, 1.0f, 0.0f));
        noodleModel = glm::scale(noodleModel, glm::vec3(0.45f, 0.2f, 0.8f));
        drawCube(noodleModel, glm::vec3(0.95f, 0.75f, 0.35f));

        glm::mat4 bowlModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.9f, -0.15f, 0.6f));
        bowlModel = glm::scale(bowlModel, glm::vec3(0.6f, 0.18f, 0.6f));
        drawCube(bowlModel, glm::vec3(0.85f, 0.85f, 0.88f));

        glm::mat4 bowlRim = glm::translate(glm::mat4(1.0f), glm::vec3(0.9f, -0.02f, 0.6f));
        bowlRim = glm::scale(bowlRim, glm::vec3(0.65f, 0.06f, 0.65f));
        drawCube(bowlRim, glm::vec3(0.9f, 0.9f, 0.92f));

        glm::mat4 noodleCooked = glm::translate(glm::mat4(1.0f), glm::vec3(0.9f, 0.08f, 0.6f));
        noodleCooked = glm::scale(noodleCooked, glm::vec3(0.5f, 0.08f, 0.5f));
        drawCube(noodleCooked, glm::vec3(0.95f, 0.78f, 0.38f));

        glm::mat4 packModel = glm::translate(glm::mat4(1.0f), glm::vec3(1.6f, -0.05f, -0.5f));
        packModel = glm::rotate(packModel, glm::radians(15.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        packModel = glm::scale(packModel, glm::vec3(0.6f, 0.2f, 0.35f));
        drawCube(packModel, glm::vec3(0.9f, 0.1f, 0.1f));

        glm::mat4 seasoningModel = glm::translate(glm::mat4(1.0f), glm::vec3(1.4f, 0.02f, -0.1f));
        seasoningModel = glm::rotate(seasoningModel, glm::radians(-10.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        seasoningModel = glm::scale(seasoningModel, glm::vec3(0.35f, 0.05f, 0.2f));
        drawCube(seasoningModel, glm::vec3(0.95f, 0.9f, 0.2f));

        glm::mat4 spoonHandle = glm::translate(glm::mat4(1.0f), glm::vec3(0.2f, -0.1f, 1.2f));
        spoonHandle = glm::rotate(spoonHandle, glm::radians(20.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        spoonHandle = glm::scale(spoonHandle, glm::vec3(0.5f, 0.05f, 0.08f));
        drawCube(spoonHandle, glm::vec3(0.75f, 0.75f, 0.8f));

        glm::mat4 spoonHead = glm::translate(glm::mat4(1.0f), glm::vec3(0.55f, -0.08f, 1.25f));
        spoonHead = glm::scale(spoonHead, glm::vec3(0.18f, 0.04f, 0.22f));
        drawCube(spoonHead, glm::vec3(0.78f, 0.78f, 0.82f));

        glm::mat4 forkHandle = glm::translate(glm::mat4(1.0f), glm::vec3(-0.1f, -0.1f, 1.1f));
        forkHandle = glm::rotate(forkHandle, glm::radians(-15.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        forkHandle = glm::scale(forkHandle, glm::vec3(0.5f, 0.05f, 0.08f));
        drawCube(forkHandle, glm::vec3(0.7f, 0.7f, 0.75f));

        glm::mat4 forkHead = glm::translate(glm::mat4(1.0f), glm::vec3(-0.45f, -0.08f, 1.25f));
        forkHead = glm::scale(forkHead, glm::vec3(0.2f, 0.04f, 0.2f));
        drawCube(forkHead, glm::vec3(0.75f, 0.75f, 0.78f));

        glm::mat4 wallBack = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 1.2f, -3.0f));
        wallBack = glm::scale(wallBack, glm::vec3(8.0f, 3.0f, 0.2f));
        drawCube(wallBack, glm::vec3(0.2f, 0.2f, 0.23f));

        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
