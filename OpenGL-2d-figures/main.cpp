#include <GL/glew.h>
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <iostream>
#include <vector>
#include <optional>
#include <cmath>

// ID шейдерных программ
GLuint Quadrilateral_program; // четырехугольник
GLuint Fan_program;           // веер
GLuint Pentagon_program;      // правильный пятиугольник

// ID вершинного атрибута
GLint Attrib_vertex = -1;

// ID Vertex Buffer Object
GLuint Quadrilateral_VBO = 0;
GLuint Fan_VBO = 0;
GLuint Pentagon_VBO = 0;

struct Vertex {
    GLfloat x;
    GLfloat y;
};

// Вершинный шейдер
const char* VertexShaderSource = R"(
 #version 330 core
 in vec2 coord;
 void main() {
     gl_Position = vec4(coord.x/2, coord.y/2, 0.0, 1.0);
 }
)";

// Фрагментный шейдер
const char* FragShaderSource = R"(
 #version 330 core
 out vec4 color;
 void main() {
     color = vec4(0, 1, 0, 1);
 }
)";

void ShaderLog(unsigned int shader)
{
    int infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1)
    {
        int charsWritten = 0;
        std::vector<char> infoLog(infologLen);
        glGetShaderInfoLog(shader, infologLen, &charsWritten, infoLog.data());
        std::cout << "InfoLog: " << infoLog.data() << std::endl;
    }
}

const char* getGLErrorString(GLenum error) {
    switch (error) {
    case GL_NO_ERROR:                      return "GL_NO_ERROR: Нет ошибок";
    case GL_INVALID_ENUM:                  return "GL_INVALID_ENUM: Недопустимое значение перечисления (enum)";
    case GL_INVALID_VALUE:                 return "GL_INVALID_VALUE: Числовое значение выходит за пределы допустимого диапазона";
    case GL_INVALID_OPERATION:             return "GL_INVALID_OPERATION: Операция недопустима в текущем состоянии";
    case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION: Операция с фреймбуфером недопустима";
    case GL_OUT_OF_MEMORY:                 return "GL_OUT_OF_MEMORY: Недостаточно памяти для выполнения команды";
    default:                               return "Неизвестная ошибка OpenGL";
    }
}

void checkOpenGLerror() {
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cerr << "[OpenGL Error] " << getGLErrorString(err)
            << " (Код: 0x" << std::hex << err << std::dec << ")" << std::endl;
    }
}


void InitShader(GLuint& Program) {
    GLuint vShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vShader, 1, &VertexShaderSource, NULL);
    glCompileShader(vShader);
    std::cout << "vertex shader \n";
    ShaderLog(vShader);

    GLuint fShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fShader, 1, &FragShaderSource, NULL);
    glCompileShader(fShader);
    std::cout << "fragment shader \n";
    ShaderLog(fShader);

    Program = glCreateProgram();
    glAttachShader(Program, vShader);
    glAttachShader(Program, fShader);
    glLinkProgram(Program);

    glDeleteShader(vShader);
    glDeleteShader(fShader);

    int link_ok = 0;
    glGetProgramiv(Program, GL_LINK_STATUS, &link_ok);
    if (!link_ok) {
        std::cout << "error attach shaders \n";
        glDeleteProgram(Program);
        Program = 0;
        return;
    }

    const char* attr_name = "coord";
    Attrib_vertex = glGetAttribLocation(Program, attr_name);
    if (Attrib_vertex == -1) {
        std::cout << "could not bind attrib " << attr_name << std::endl;
        glDeleteProgram(Program);
        Program = 0;
        return;
    }
    checkOpenGLerror();
}

void regularPentagon(GLfloat centerX, GLfloat centerY,
    GLfloat R,
    GLfloat startAngleDeg, Vertex* pentagon)
{
    constexpr GLint N = 5;
    constexpr GLfloat PI = 3.14159265358979323846f;

    GLfloat startRad = startAngleDeg * PI / 180.0f;
    for (GLint i = 0; i < N; ++i) {
        GLfloat angle = startRad + i * (2.0f * PI / N);
        pentagon[i] = { centerX + R * std::cos(angle),
                        centerY + R * std::sin(angle) };
    }
}

void InitVBO(GLuint& VBO, const Vertex* data, GLsizei vertexCount) {
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER,
        vertexCount * sizeof(Vertex),
        data,
        GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    checkOpenGLerror();
}

void Init(GLuint& Program, GLuint& VBO,
    const Vertex* data, GLsizei vertexCount) {
    InitShader(Program);
    InitVBO(VBO, data, vertexCount);
}

void Draw(GLuint Program, GLuint VBO, GLenum mode, GLsizei count) {
    if (Program == 0 || VBO == 0) return;

    glUseProgram(Program);
    glEnableVertexAttribArray(Attrib_vertex);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glVertexAttribPointer(Attrib_vertex, 2, GL_FLOAT, GL_FALSE,
        sizeof(Vertex), (void*)0);
    glDrawArrays(mode, 0, count);          
    glBindBuffer(GL_ARRAY_BUFFER, 0);      
    glDisableVertexAttribArray(Attrib_vertex);
    glUseProgram(0);

    checkOpenGLerror();
}

void ReleaseVBO(GLuint& VBO) {
    if (VBO != 0) {
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }
}

void ReleaseShader(GLuint& Program) {
    if (Program != 0) {
        glUseProgram(0);
        glDeleteProgram(Program);
        Program = 0;
    }
}

void Release(GLuint& Program, GLuint& VBO) {
    ReleaseShader(Program);
    ReleaseVBO(VBO);
}

int main() {
    sf::ContextSettings settings;
    settings.depthBits = 24;

    sf::Window window(
        sf::VideoMode({ 600, 600 }),
        "My OpenGL window",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );

    window.setVerticalSyncEnabled(true);
    window.setActive(true);


    glewExperimental = GL_TRUE;
    GLenum glewErr = glewInit();
    if (glewErr != GLEW_OK) {
        std::cerr << "glewInit failed: " << glewGetErrorString(glewErr) << std::endl;
        return 1;
    }

    while (glGetError() != GL_NO_ERROR) {}

    glViewport(0, 0, 600, 600);

    Vertex quadrilateral[4] = {
        { 0.2f, 0.2f },
        { 1.8f, 0.2f },
        { 0.2f, 1.8f },
        { 1.8f, 1.8f }
    };

    Vertex fan[8] = {
        { 0.0f, -1.9f },
        { -1.9f, -1.4f },
        { -1.5f, -0.8f },
        { -0.8f, -0.3f },
        { 0.0f, -0.1f },
        { 0.8f, -0.3f },
        { 1.5f, -0.8f },
        { 1.9f, -1.4f }
    };

    Vertex pentagon[5];
    regularPentagon(-1.0f, 1.0f, 0.8f, 90.0f, &pentagon[0]);

    Init(Quadrilateral_program, Quadrilateral_VBO, quadrilateral, 4);
    Init(Fan_program, Fan_VBO, fan, 8);
    Init(Pentagon_program, Pentagon_VBO, pentagon, 5);

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                glViewport(0, 0, resized->size.x, resized->size.y);
            }
        }

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        Draw(Quadrilateral_program, Quadrilateral_VBO, GL_TRIANGLE_STRIP, 4);
        Draw(Fan_program, Fan_VBO, GL_TRIANGLE_FAN, 8);
        Draw(Pentagon_program, Pentagon_VBO, GL_POLYGON, 5);

        window.display();
    }

    Release(Quadrilateral_program, Quadrilateral_VBO);
    Release(Fan_program, Fan_VBO);
    Release(Pentagon_program, Pentagon_VBO);

    return 0;
}