#include <iostream>
#include <cmath>
#include <vector>
#include <string>

// Для M_PI в Windows
#define _USE_MATH_DEFINES
#include <cmath>

// OpenGL заголовки
#include <GL/glew.h>
#include <GLFW/glfw3.h>

// Размеры окна
const int WINDOW_WIDTH = 1200;
const int WINDOW_HEIGHT = 800;

// Структура вершины
struct Vertex {
    GLfloat x, y;     // Позиция
    GLfloat r, g, b;  // Цвет
};

// Глобальные переменные
GLuint Program = 0;
GLuint VBO = 0;
GLuint VAO = 0;  // Добавим VAO для современного OpenGL

// Вершинный шейдер
const char* VertexShaderSource = R"(
    #version 330 core
    layout(location = 0) in vec2 position;
    layout(location = 1) in vec3 color;
    out vec3 fragColor;
    
    void main() {
        gl_Position = vec4(position, 0.0, 1.0);
        fragColor = color;
    }
)";

// Фрагментный шейдер для uniform цвета
const char* FragShaderUniformSource = R"(
    #version 330 core
    uniform vec3 uColor;
    out vec4 FragColor;
    
    void main() {
        FragColor = vec4(uColor, 1.0);
    }
)";

// Фрагментный шейдер для градиентного закрашивания
const char* FragShaderGradientSource = R"(
    #version 330 core
    in vec3 fragColor;
    out vec4 FragColor;
    
    void main() {
        FragColor = vec4(fragColor, 1.0);
    }
)";

// Функция для проверки ошибок OpenGL
void CheckOpenGLError(const char* function) {
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        std::cerr << "OpenGL error in " << function << ": " << error << std::endl;
    }
}

// Компиляция шейдера
GLuint CompileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compilation error:\n" << infoLog << std::endl;
    }

    return shader;
}

// Инициализация шейдеров
GLuint InitShader(bool useGradient) {
    GLuint shaderProgram;

    // Компилируем шейдеры
    GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, VertexShaderSource);
    GLuint fragmentShader;

    if (useGradient) {
        fragmentShader = CompileShader(GL_FRAGMENT_SHADER, FragShaderGradientSource);
    }
    else {
        fragmentShader = CompileShader(GL_FRAGMENT_SHADER, FragShaderUniformSource);
    }

    // Создаем шейдерную программу
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    // Проверяем линковку
    GLint success;
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(shaderProgram, 512, nullptr, infoLog);
        std::cerr << "Program linking error:\n" << infoLog << std::endl;
    }

    // Удаляем шейдеры после линковки
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    CheckOpenGLError("InitShader");

    return shaderProgram;
}

// Генерация фигур
std::vector<Vertex> GenerateQuad(bool gradient) {
    std::vector<Vertex> vertices;

    if (gradient) {
        vertices = {
            { -0.5f, -0.5f, 1.0f, 0.0f, 0.0f },
            {  0.5f, -0.5f, 0.0f, 1.0f, 0.0f },
            {  0.5f,  0.5f, 0.0f, 0.0f, 1.0f },
            { -0.5f,  0.5f, 1.0f, 1.0f, 0.0f }
        };
    }
    else {
        GLfloat color[3] = { 0.0f, 0.5f, 1.0f };
        vertices = {
            { -0.5f, -0.5f, color[0], color[1], color[2] },
            {  0.5f, -0.5f, color[0], color[1], color[2] },
            {  0.5f,  0.5f, color[0], color[1], color[2] },
            { -0.5f,  0.5f, color[0], color[1], color[2] }
        };
    }

    return vertices;
}

std::vector<Vertex> GenerateFan(bool gradient) {
    std::vector<Vertex> vertices;
    int segments = 16; // Количество сегментов для полукруга
    float radius = 0.5f;

    // Центральная вершина внизу для верхнего полукруга
    float centerY = -0.2f;
    if (gradient) {
        vertices.push_back({ 0.0f, centerY, 1.0f, 1.0f, 1.0f });
    }
    else {
        vertices.push_back({ 0.0f, centerY, 0.0f, 1.0f, 0.0f });
    }

    // Верхняя половина круга (от 0 до 180 градусов)
    for (int i = 0; i <= segments; i++) {
        // Угол от 0 до π (от 0 до 180 градусов)
        float angle = static_cast<float>(M_PI) * i / segments;

        float x = cos(angle) * radius;
        float y = sin(angle) * radius;

        if (gradient) {
            float hue = static_cast<float>(i) / segments;
            // Цвет меняется по дуге
            vertices.push_back({
                x,
                y + centerY,
                1.0f - hue,     // Красный убывает
                hue,            // Зеленый возрастает
                0.5f            // Синий постоянный
                });
        }
        else {
            vertices.push_back({ x, y + centerY, 0.0f, 0.0f, 1.0f });
        }
    }

    return vertices;
}

std::vector<Vertex> GeneratePentagon(bool gradient) {
    std::vector<Vertex> vertices;
    int sides = 5;
    float radius = 0.5f;

    for (int i = 0; i < sides; i++) {
        float angle = 2.0f * static_cast<float>(M_PI) * i / sides - static_cast<float>(M_PI) / 2.0f;
        float x = cos(angle) * radius;
        float y = sin(angle) * radius;

        if (gradient) {
            float r = sin(angle) * 0.5f + 0.5f;
            float g = cos(angle) * 0.5f + 0.5f;
            float b = 0.5f;
            vertices.push_back({ x, y, r, g, b });
        }
        else {
            vertices.push_back({ x, y, 1.0f, 0.5f, 0.0f });
        }
    }

    return vertices;
}

// Создание и настройка буферов
void SetupBuffers(const std::vector<Vertex>& vertices) {
    // Удаляем старые буферы
    if (VBO != 0) glDeleteBuffers(1, &VBO);
    if (VAO != 0) glDeleteVertexArrays(1, &VAO);

    // Создаем VAO и VBO
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    // Копируем данные вершин в буфер
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    // Позиции (location = 0)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);

    // Цвета (location = 1)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(GLfloat)));
    glEnableVertexAttribArray(1);

    // Отвязываем буферы
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    CheckOpenGLError("SetupBuffers");
}

// Отрисовка фигуры
void DrawFigure(GLuint shaderProgram, GLenum mode, int vertexCount, bool useUniformColor = false,
    GLfloat r = 1.0f, GLfloat g = 0.0f, GLfloat b = 0.0f) {
    // Используем шейдерную программу
    glUseProgram(shaderProgram);

    // Устанавливаем uniform цвет, если нужно
    if (useUniformColor) {
        GLuint uniformLoc = glGetUniformLocation(shaderProgram, "uColor");
        if (uniformLoc != -1) {
            glUniform3f(uniformLoc, r, g, b);
        }
    }

    // Рисуем фигуру
    glBindVertexArray(VAO);
    glDrawArrays(mode, 0, vertexCount);
    glBindVertexArray(0);

    // Отключаем шейдер
    glUseProgram(0);

    CheckOpenGLError("DrawFigure");
}

int main() {
    // Инициализация GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    // Настройка OpenGL контекста
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Создание окна
    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT,
        "Lab 11: 2D Фигуры",
        nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    // Делаем контекст текущим
    glfwMakeContextCurrent(window);

    // Инициализация GLEW
    glewExperimental = GL_TRUE;  // Нужно для Core Profile
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        glfwTerminate();
        return -1;
    }

    // Очищаем ошибки от glewExperimental
    glGetError();

    // Выводим информацию о версии OpenGL
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GLSL Version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

    // Настройка OpenGL
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Создаем шейдерные программы
    GLuint shaderUniform = InitShader(false);  // Для uniform цвета
    GLuint shaderGradient = InitShader(true);  // Для градиента

    // Размеры ячейки
    int cellWidth = WINDOW_WIDTH / 3;
    int cellHeight = WINDOW_HEIGHT / 3;

    // Основной цикл рендеринга
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        glClear(GL_COLOR_BUFFER_BIT);

        // === РЯД 1: ЧЕТЫРЕХУГОЛЬНИК ===

        // 1. Uniform цвет (красный)
        SetupBuffers(GenerateQuad(false));
        glViewport(0, cellHeight * 2, cellWidth, cellHeight);
        DrawFigure(shaderUniform, GL_TRIANGLE_FAN, 4, true, 1.0f, 0.0f, 0.0f);

        // 2. Цвет из вершин (синий)
        glViewport(cellWidth, cellHeight * 2, cellWidth, cellHeight);
        DrawFigure(shaderUniform, GL_TRIANGLE_FAN, 4, false);

        // 3. Градиент
        SetupBuffers(GenerateQuad(true));
        glViewport(cellWidth * 2, cellHeight * 2, cellWidth, cellHeight);
        DrawFigure(shaderGradient, GL_TRIANGLE_FAN, 4);

        // === РЯД 2: ВЕЕР ===

        // 4. Uniform цвет (зеленый)
        SetupBuffers(GenerateFan(false));
        glViewport(0, cellHeight, cellWidth, cellHeight);
        DrawFigure(shaderUniform, GL_TRIANGLE_FAN, 10, true, 0.0f, 1.0f, 0.0f);

        // 5. Цвет из вершин (синий)
        glViewport(cellWidth, cellHeight, cellWidth, cellHeight);
        DrawFigure(shaderUniform, GL_TRIANGLE_FAN, 10, false);

        // 6. Градиент
        SetupBuffers(GenerateFan(true));
        glViewport(cellWidth * 2, cellHeight, cellWidth, cellHeight);
        DrawFigure(shaderGradient, GL_TRIANGLE_FAN, 10);

        // === РЯД 3: ПЯТИУГОЛЬНИК ===

        // 7. Uniform цвет (оранжевый)
        SetupBuffers(GeneratePentagon(false));
        glViewport(0, 0, cellWidth, cellHeight);
        DrawFigure(shaderUniform, GL_TRIANGLE_FAN, 5, true, 1.0f, 0.5f, 0.0f);

        // 8. Цвет из вершин (оранжевый)
        glViewport(cellWidth, 0, cellWidth, cellHeight);
        DrawFigure(shaderUniform, GL_TRIANGLE_FAN, 5, false);

        // 9. Градиент
        SetupBuffers(GeneratePentagon(true));
        glViewport(cellWidth * 2, 0, cellWidth, cellHeight);
        DrawFigure(shaderGradient, GL_TRIANGLE_FAN, 5);

        glfwSwapBuffers(window);
    }

    // Очистка ресурсов
    if (VBO != 0) glDeleteBuffers(1, &VBO);
    if (VAO != 0) glDeleteVertexArrays(1, &VAO);
    if (shaderUniform != 0) glDeleteProgram(shaderUniform);
    if (shaderGradient != 0) glDeleteProgram(shaderGradient);

    // Завершение работы GLFW
    glfwTerminate();

    std::cout << "Программа успешно завершена!" << std::endl;
    return 0;
}