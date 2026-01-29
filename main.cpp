#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <sstream>
// ---------- Math ----------
struct Vec3 {
    float x, y, z;
};

struct Mat3 {
    float m[3][3];
};

Mat3 rotationMatrixXYZ(float rx, float ry, float rz)
{
    float cx = cos(rx), sx = sin(rx);
    float cy = cos(ry), sy = sin(ry);
    float cz = cos(rz), sz = sin(rz);

    Mat3 mat;
    mat.m[0][0] = cy * cz;
    mat.m[0][1] = -cy * sz;
    mat.m[0][2] = sy;

    mat.m[1][0] = sx * sy * cz + cx * sz;
    mat.m[1][1] = -sx * sy * sz + cx * cz;
    mat.m[1][2] = -sx * cy;

    mat.m[2][0] = -cx * sy * cz + sx * sz;
    mat.m[2][1] = cx * sy * sz + sx * cz;
    mat.m[2][2] = cx * cy;

    return mat;
}

struct Mat4 {
    float m[16];
};

Mat4 ortho(float l, float r, float b, float t, float n, float f)
{
    Mat4 M = {};
    M.m[0]  = 2.0f / (r - l);
    M.m[5]  = 2.0f / (t - b);
    M.m[10] = -2.0f / (f - n);
    M.m[12] = -(r + l) / (r - l);
    M.m[13] = -(t + b) / (t - b);
    M.m[14] = -(f + n) / (f - n);
    M.m[15] = 1.0f;
    return M;
}

Mat4 mat4FromMat3(const Mat3& r)
{
    Mat4 M = {};
    M.m[0] = r.m[0][0]; M.m[4] = r.m[0][1]; M.m[8]  = r.m[0][2];
    M.m[1] = r.m[1][0]; M.m[5] = r.m[1][1]; M.m[9]  = r.m[1][2];
    M.m[2] = r.m[2][0]; M.m[6] = r.m[2][1]; M.m[10] = r.m[2][2];
    M.m[15] = 1.0f;
    return M;
}

Mat4 multiply(const Mat4& A, const Mat4& B)
{
    Mat4 R = {};
    for (int c = 0; c < 4; c++)
        for (int r = 0; r < 4; r++)
            for (int k = 0; k < 4; k++)
                R.m[c*4 + r] += A.m[k*4 + r] * B.m[c*4 + k];
    return R;
}
// ---------- Vertex Shader ----------

const char* vertexShaderSource = R"(
#version 330 core
layout(location = 0) in vec3 aPos;

uniform mat4 uMVP;
out float vHeight;

void main()
{
    vHeight = aPos.z;
    gl_Position = uMVP * vec4(aPos, 1.0);
}
)";

// ---------- Fragment Shader ----------
const char* fragmentShaderSource = R"(
#version 330 core
in float vHeight;
out vec4 FragColor;

void main()
{
    // Normalize height (adjust range to your data)
    float h = clamp(vHeight * 10.0, 0.0, 1.0);

    vec3 low  = vec3(0.0, 0.2, 1.0); // blue
    vec3 mid  = vec3(0.0, 1.0, 0.0); // green
    vec3 high = vec3(1.0, 0.0, 0.0); // red

    vec3 color =
        h < 0.5
        ? mix(low, mid, h * 2.0)
        : mix(mid, high, (h - 0.5) * 2.0);

    FragColor = vec4(color, 1.0);
}
)";

// ---------- Compile Shader ----------
unsigned int compileShader(unsigned int type, const char* source)
{
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cout << infoLog << std::endl;
    }
    return shader;
}

// ---------- Map ----------
// const int ROWS = 21;
// const int COLS = 39;

// int map[ROWS][COLS] =
// {
//     {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
//     {0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0},
//     {0,1,3,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,3,1,0,0,0},
//     {0,1,3,5,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,5,3,1,0,0,0},
//     {0,1,3,5,7,5,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,5,7,5,3,1,0,0,0},
//     {0,1,3,5,7,9,7,5,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,5,7,9,7,5,3,1,0,0,0,0},
//     {0,1,3,5,7,5,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,5,7,5,3,1,0,0,0,0,0,0,0},
//     {0,1,3,5,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,5,3,1,0,0,0,0,0,0,0,0,0,0},
//     {0,1,3,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,3,1,0,0,0,0,0,0,0,0,0,0,0,0},
//     {0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0},
    
//     {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    
//     {0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0},
//     {0,1,3,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,3,1,0,0,0},
//     {0,1,3,5,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,5,3,1,0,0,0},
//     {0,1,3,5,7,5,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,5,7,5,3,1,0,0,0},
//     {0,1,3,5,7,9,7,5,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,5,7,9,7,5,3,1,0,0,0,0},
//     {0,1,3,5,7,5,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,5,7,5,3,1,0,0,0,0,0,0,0},
//     {0,1,3,5,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,5,3,1,0,0,0,0,0,0,0,0,0,0},
//     {0,1,3,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,3,1,0,0,0,0,0,0,0,0,0,0,0,0},
//     {0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0},
//     {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
// };

float rotX = 0.6f;
float rotY = 0.0f;
float rotZ = 0.8f;
float zoom = 1.0f;

void processInput(GLFWwindow* window)
{
    const float speed = 0.02f;
    const float zoomSpeed = 0.02f;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) rotX += speed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) rotX -= speed;

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) rotY += speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) rotY -= speed;

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) rotZ += speed;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) rotZ -= speed;

    // Zoom controls
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) zoom += zoomSpeed;    // zoom in
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) zoom -= zoomSpeed;  // zoom out

    // Clamp zoom to avoid negative or zero
    if (zoom < 0.1f) zoom = 0.1f;
    if (zoom > 5.0f) zoom = 5.0f;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

int main()
{
    std::ifstream file("map.txt");
    if (!file.is_open()) {
        std::cerr << "Failed to open file!\n";
        return 1;
    }

    std::vector<std::vector<int>> map;
    std::string line;

    while (std::getline(file, line)) {
        std::vector<int> row;
        std::stringstream ss(line);
        int value;
        while (ss >> value) {
            row.push_back(value);
        }
        map.push_back(row);
    }

    file.close();

    // Print map to verify
    // for (const auto& row : map) {
    //     for (int val : row) {
    //         std::cout << val << " ";
    //     }
    //     std::cout << "\n";
    // }

    int ROWS = map.size();
    int COLS = map[0].size();
    
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1400, 1000, "Rotated Isometric Grid", nullptr, nullptr);
    glfwMakeContextCurrent(window);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    // ---------- Build vertices ----------
    std::vector<float> vertices;

    const float tileW = 0.03f;
    const float tileH = 0.03f;
    float offsetX = (COLS - 1) * tileW * 0.5f;
    float offsetY = (ROWS - 1) * tileH * 0.5f;

    auto iso = [&](int c, int r)
    {
        float x = (c - r) * tileW;
        float y = (c + r) * tileH;
        return std::pair<float, float>(x, y);
    };

    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            // auto [x1, y1] = iso(c, r);
            float x1 = (c) * tileW - offsetX;
            float y1 = (r) * tileH - offsetY;
            float z1 = map[r][c] * 0.01f;

            // Connect right
            if (c + 1 < COLS)
            {
                // auto [x2, y2] = iso(c + 1, r);
                float x2 = (c + 1) * tileW - offsetX;
                float y2 = (r) * tileH - offsetY;
                float z2 = map[r][c + 1] * 0.01f;

                vertices.insert(vertices.end(), {
                    x1, y1, z1,
                    x2, y2, z2
                });
            }

            // Connect down
            if (r + 1 < ROWS)
            {
                // auto [x2, y2] = iso(c, r + 1);
                float x2 = (c) * tileW - offsetX;
                float y2 = (r + 1) * tileH - offsetY;
                float z2 = map[r + 1][c] * 0.01f;

                vertices.insert(vertices.end(), {
                    x1, y1, z1,
                    x2, y2, z2
                });
            }
        }
    }

    



    // ---------- VAO/VBO ----------
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // ---------- Shader program ----------
    unsigned int vs = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

    unsigned int program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    glDeleteShader(vs);
    glDeleteShader(fs);

    glUseProgram(program);
    int rotLoc = glGetUniformLocation(program, "uRotation");
    // int zoomLoc = glGetUniformLocation(shaderProgram, "uZoom");
    // glUniform1f(zoomLoc, zoom);
    int zoomLoc = glGetUniformLocation(program, "uZoom");


    glLineWidth(2.0f);

    

    // ---------- Render loop ----------
    while (!glfwWindowShouldClose(window))
    {
        processInput(window);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        // glEnable(GL_DEPTH_TEST);


        // Mat3 rot = rotationMatrixXYZ(rotX, rotY, rotZ);
        
        Mat3 rot3 = rotationMatrixXYZ(rotX, rotY, rotZ);
        Mat4 model = mat4FromMat3(rot3);

        // Zoom via projection, NOT scaling geometry
        float view = 1.2f / zoom;

        Mat4 proj = ortho(
            -view, view,
            -view, view,
            -50.0f, 50.0f   // Z NEVER CLIPS
        );

        Mat4 mvp = multiply(proj, model);

        glUseProgram(program);
        glUniformMatrix4fv(
            glGetUniformLocation(program, "uMVP"),
            1, GL_FALSE, mvp.m
        );


        // glUniform1f(zoomLoc, zoom);
        // glUniformMatrix3fv(rotLoc, 1, GL_FALSE, &rot.m[0][0]);
        // glUniformMatrix3fv(rotLoc, 1, GL_FALSE, &rot.m[0][0]);

        glBindVertexArray(VAO);
        glDrawArrays(GL_LINES, 0, vertices.size() / 3);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
