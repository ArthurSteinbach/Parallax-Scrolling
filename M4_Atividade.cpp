#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "stb_image.h"

#include <iostream>
#include <string>
#include <stdio.h>
#include <stdlib.h>

const GLint WIDTH = 800, HEIGHT = 600;

// Variáveis do Jogador e Mundo
float playerX = WIDTH / 2.0f;
float playerY = HEIGHT / 2.0f;
float playerSpeed = 0.2f; // Valor 0.2 (mais lento, quanto maior mais rapido)
float cameraOffsetX = 0.0f;

float scaleFactor = 0.3f;
float rotationAngle = 0.0f;
int filterMode = 0;
bool flipHorizontal = false;
bool flipVertical = false;

bool load_texture(const char* file_name, GLuint* tex) {
    int x, y, n;
    int force_channels = 4;
    glEnable(GL_TEXTURE_2D);
    unsigned char* image_data = stbi_load(file_name, &x, &y, &n, force_channels);
    if (!image_data) {
        fprintf(stderr, "ERROR: could not load %s\n", file_name);
        return false;
    }

    glGenTextures(1, tex);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, *tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, x, y, 0, GL_RGBA, GL_UNSIGNED_BYTE, image_data);
    glGenerateMipmap(GL_TEXTURE_2D);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        
    return true;
}

void drawLayer(int shader_programme, GLuint texture, float parallaxFactor, float scaleY = 1.0f, float translateY = 0.0f) {
    glm::mat4 matrix = glm::mat4(1.0f);
    matrix = glm::translate(matrix, glm::vec3(0.0f, translateY, 0.0f));
    matrix = glm::scale(matrix, glm::vec3(1.0f, scaleY, 1.0f));
    glUniformMatrix4fv(glGetUniformLocation(shader_programme, "matrix"), 1, GL_FALSE, glm::value_ptr(matrix));
    
    // Calcula o deslocamento baseado no fator de parallax
    float offset = cameraOffsetX * parallaxFactor;
    glUniform1f(glGetUniformLocation(shader_programme, "texOffsetX"), offset);
    glUniform1i(glGetUniformLocation(shader_programme, "isAdesivo"), 0);

    glBindTexture(GL_TEXTURE_2D, texture);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GL_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    
    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "PARALLAX SCROLLING", nullptr, nullptr);
    if (window == nullptr) {
        std::cout << "Failed to create GLFW Window" << std::endl;
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD." << std::endl;
        return EXIT_FAILURE;
    }
    
    const char* vertex_shader =
        "#version 410\n"
        "layout ( location = 0 ) in vec3 vPosition;"
        "layout ( location = 1 ) in vec3 vColor;"
        "layout ( location = 2 ) in vec2 vTexture;"
        "uniform mat4 proj;"
        "uniform mat4 matrix;"
        "uniform float texOffsetX;"
        "out vec2 text_map;"
        "out vec3 color;"
        "void main() {"
        "    color = vColor;"
        "    text_map = vec2(vTexture.x + texOffsetX, vTexture.y);"
        "    gl_Position = proj * matrix * vec4 ( vPosition, 1.0);"
        "}";
    
    const char* fragment_shader =
        "#version 410\n"
        "in vec2 text_map;\n"
        "in vec3 color;\n"
        "uniform sampler2D basic_texture;\n"
        "uniform int filterMode;\n"
        "uniform bool flipHorizontal;\n"
        "uniform bool flipVertical;\n"
        "uniform bool isAdesivo;\n"
        "out vec4 frag_color;\n"
        "void main(){\n"
        "   vec2 finalCoords = text_map;\n"
        "   if(flipHorizontal) finalCoords.x = 1.0 - finalCoords.x;\n"
        "   if(flipVertical) finalCoords.y = 1.0 - finalCoords.y;\n"
        "   vec4 texColor = texture(basic_texture, finalCoords);\n"
        "   if(isAdesivo) {\n"
        "       if(texColor.a < 0.1 || (texColor.r > 0.9 && texColor.g > 0.9 && texColor.b > 0.9)) {\n"
        "           discard;\n"
        "       }\n"
        "   }\n"
        "   if(filterMode == 1) {\n"
        "       float gray = (texColor.r + texColor.g + texColor.b) / 3.0;\n"
        "       texColor = vec4(gray, gray, gray, texColor.a);\n"
        "   } else if (filterMode == 2) {\n"
        "       float tr = (texColor.r * 0.393) + (texColor.g * 0.769) + (texColor.b * 0.189);\n"
        "       float tg = (texColor.r * 0.349) + (texColor.g * 0.686) + (texColor.b * 0.168);\n"
        "       float tb = (texColor.r * 0.272) + (texColor.g * 0.534) + (texColor.b * 0.131);\n"
        "       texColor = vec4(tr, tg, tb, texColor.a);\n"
        "   }\n"
        "   frag_color = texColor;\n"
        "}\n";
    
    int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vertex_shader, NULL);
    glCompileShader(vs);
    int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fragment_shader, NULL);
    glCompileShader(fs);
    
    int shader_programme = glCreateProgram();
    glAttachShader(shader_programme, fs);
    glAttachShader(shader_programme, vs);
    glLinkProgram(shader_programme);
    
    GLfloat vertices[] = {
        0.0f,         0.0f,          0.0f,       1.0f, 1.0f, 1.0f,   0.0f, 0.0f,
        (float)WIDTH, 0.0f,          0.0f,       1.0f, 1.0f, 1.0f,   1.0f, 0.0f,
        0.0f,         (float)HEIGHT, 0.0f,       1.0f, 1.0f, 1.0f,   0.0f, 1.0f,
        
        (float)WIDTH, 0.0f,          0.0f,       1.0f, 1.0f, 1.0f,   1.0f, 0.0f,
        (float)WIDTH, (float)HEIGHT, 0.0f,       1.0f, 1.0f, 1.0f,   1.0f, 1.0f,
        0.0f,         (float)HEIGHT, 0.0f,       1.0f, 1.0f, 1.0f,   0.0f, 1.0f
    };

    glm::mat4 proj = glm::ortho(0.0f, (float)WIDTH, (float)HEIGHT, 0.0f, -1.0f, 1.0f);
    
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), (GLvoid*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), (GLvoid*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), (GLvoid*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);

    // Carregamento de Texturas
    GLuint tex_sky, tex_clouds1, tex_clouds2, tex_clouds3, tex_clouds4, tex_rocks1, tex_rocks2, tex_wall, tex_ground, tex_player;
    
    // Fundo do Craftpix
    load_texture("sky.png", &tex_sky);
    load_texture("clouds_1.png", &tex_clouds1);
    load_texture("clouds_2.png", &tex_clouds2);
    load_texture("clouds_3.png", &tex_clouds3);
    load_texture("clouds_4.png", &tex_clouds4);
    load_texture("rocks_1.png", &tex_rocks1);
    load_texture("rocks_2.png", &tex_rocks2);
    
    load_texture("wall.png", &tex_wall);         
    load_texture("ground.png", &tex_ground);     
    
    // Suarez (Personagem)
    load_texture("suarez2.png", &tex_player);
    
    glfwSwapInterval(1); 
    glEnable(GL_BLEND);  
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); 

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // Tratamento de Teclado para Movimentação
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
            playerX += playerSpeed;
            cameraOffsetX += 0.002f;
        }
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
            playerX -= playerSpeed;
            cameraOffsetX -= 0.002f;
        }
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) playerY -= playerSpeed;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) playerY += playerSpeed;
        
        // Mantém fechar no ESC
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        glClearColor(0.8f, 0.8f, 0.8f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        int screenWidth, screenHeight;
        glfwGetWindowSize(window, &screenWidth, &screenHeight);
        glViewport(0, 0, screenWidth, screenHeight);
        
        glUseProgram(shader_programme);
        glUniformMatrix4fv(glGetUniformLocation(shader_programme, "proj"), 1, GL_FALSE, glm::value_ptr(proj));

        glBindVertexArray(VAO);
        glActiveTexture(GL_TEXTURE0);
        glUniform1i(glGetUniformLocation(shader_programme, "basic_texture"), 0);

        drawLayer(shader_programme, tex_sky, 0.01f);       
        drawLayer(shader_programme, tex_clouds1, 0.03f);
        drawLayer(shader_programme, tex_clouds2, 0.06f);
        drawLayer(shader_programme, tex_clouds3, 0.1f);
        drawLayer(shader_programme, tex_clouds4, 0.15f);
        drawLayer(shader_programme, tex_rocks1, 0.25f);     
        drawLayer(shader_programme, tex_rocks2, 0.35f);     
        
        drawLayer(shader_programme, tex_wall, 0.6f, 0.15f, HEIGHT - 150.0f); 
        drawLayer(shader_programme, tex_ground, 0.8f, 0.10f, HEIGHT - 60.0f);

        glm::mat4 matriz_adesivo = glm::mat4(1.0f);
        matriz_adesivo = glm::translate(matriz_adesivo, glm::vec3(playerX, playerY, 0.0f));
        matriz_adesivo = glm::scale(matriz_adesivo, glm::vec3(scaleFactor, scaleFactor, 1.0f));
        matriz_adesivo = glm::translate(matriz_adesivo, glm::vec3(-WIDTH / 2.0f, -HEIGHT / 2.0f, 0.0f));
        
        glUniformMatrix4fv(glGetUniformLocation(shader_programme, "matrix"), 1, GL_FALSE, glm::value_ptr(matriz_adesivo));
        glUniform1f(glGetUniformLocation(shader_programme, "texOffsetX"), 0.0f); // Jogador não tem offset de textura
        glUniform1i(glGetUniformLocation(shader_programme, "isAdesivo"), 1);
        
        glBindTexture(GL_TEXTURE_2D, tex_player);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        
        glBindVertexArray(0);
        glfwSwapBuffers(window);
    }
    
    glfwTerminate();
    return EXIT_SUCCESS;
}