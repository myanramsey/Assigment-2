// Based on templates from learnopengl.com
#include <GL/glew.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

// Own Classes 
#include "vector3.h"
#include "ray.h"
#include "sphere.h"
#include "camera.h"
#include "tetrahedron.h"

#include <iostream>
#include <vector>
#include <cmath>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow *window);

// settings (screen size)
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 800;

// Camera Control Globals
Raytracer::Camera camera;
bool eKeyPressed = false;
float deltaTime = 0.0f; // Time between current frame and last frame
float lastFrame = 0.0f;

// Light Controls 
vector3 lightPos(0.0f, 3.0f, 0.0f); 
vector3 lightColor(1.0f, 1.0f, 1.0f); // White Light
vector3 ambientIntensity(0.2f, 0.2f, 0.2f); // Low Ambient Light


const char *vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec3 aColor;\n"
    "layout (location = 2) in vec2 aTexCoord;\n"
    "out vec3 ourColor;\n"
    "out vec2 TexCoord;\n"
    "void main()\n"
    "{\n"
    "gl_Position = vec4(aPos, 1.0);\n"
    "ourColor = aColor;\n"
    "TexCoord = vec2(aTexCoord.x, aTexCoord.y);\n"
    "}\0";

const char *fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec3 ourColor;\n"
    "in vec2 TexCoord;\n"
    "uniform sampler2D texture1;\n"
    "void main()\n"
    "{\n"
    "   FragColor = texture(texture1, TexCoord);\n"
    "}\n\0";




// Helper Function: Intersect a cylinder aligned with X, Y, or Z axis 
// axis: 0=X, 1=Y, 2=Z
// center: The 3D position where the axes cross
bool intersectAxis(const ray& r, int axis, const vector3& center, float radius, float& t_closest) {
    // 1. Shift ray to local coordinates of the axes
    vector3 localOrigin = r.origin - center;
    
    // 2. Define quadratic coefficients (A, B, C) based on the axis
    float A, B, C;
    
    if (axis == 0) { // X-Axis (Tube along X, so check Y and Z distance)
        A = r.direction.y * r.direction.y + r.direction.z * r.direction.z;
        B = 2.0f * (localOrigin.y * r.direction.y + localOrigin.z * r.direction.z);
        C = (localOrigin.y * localOrigin.y + localOrigin.z * localOrigin.z) - (radius * radius);
    } else if (axis == 1) { // Y-Axis (Tube along Y, check X and Z)
        A = r.direction.x * r.direction.x + r.direction.z * r.direction.z;
        B = 2.0f * (localOrigin.x * r.direction.x + localOrigin.z * r.direction.z);
        C = (localOrigin.x * localOrigin.x + localOrigin.z * localOrigin.z) - (radius * radius);
    } else { // Z-Axis (Tube along Z, check X and Y)
        A = r.direction.x * r.direction.x + r.direction.y * r.direction.y;
        B = 2.0f * (localOrigin.x * r.direction.x + localOrigin.y * r.direction.y);
        C = (localOrigin.x * localOrigin.x + localOrigin.y * localOrigin.y) - (radius * radius);
    }

    // Solve Quadratic
    float discriminant = B * B - 4.0f * A * C;
    if (discriminant < 0) return false;

    float t = (-B - std::sqrt(discriminant)) / (2.0f * A);
    
    // 4. Check if valid intersection
    if (t > 0.001f && t < t_closest) {
        t_closest = t;
        return true;
    }
    return false;
}

int main()
{
    // ------------------------------------------------------------------
    // 1. Setup (Window, Shaders, Buffers) - RUNS ONCE
    // ------------------------------------------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Display RGB Array", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    glewInit();

    // --- Shader Compilation ---
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // --- Vertex Data Setup ---
    float vertices[] = {
         0.75f,  0.75f, 0.0f,   1.0f, 0.0f, 0.0f,   1.0f, 1.0f, // top right
         0.75f, -0.75f, 0.0f,   0.0f, 1.0f, 0.0f,   1.0f, 0.0f, // bottom right
        -0.75f, -0.75f, 0.0f,   0.0f, 0.0f, 1.0f,   0.0f, 0.0f, // bottom left
        -0.75f,  0.75f, 0.0f,   1.0f, 1.0f, 0.0f,   0.0f, 1.0f  // top left 
    };
    unsigned int indices[] = {  
        0, 1, 3, // first triangle
        1, 2, 3  // second triangle
    };
    unsigned int VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    // --- Texture Setup ---
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // Changed to GL_Nearest to allow realtime change with 
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    // --- Ray Tracer Setup ---
    const int width  = 200; 
    const int height = 200; 
    unsigned char* image = new unsigned char[width * height * 3]; 

    // Axis Setup 
    vector3 axisCenter(0.0f, 0.0f, 0.0f);
    float axisWidth = 0.02f;

    // Scene Setup - Spheres
    std::vector<sphere> spheres;
    // Green Sphere 
    spheres.push_back(sphere(0.5f, vector3(-0.5f, 0.0f, 0.0f), vector3(0.0f, 1.0f, 0.0f), vector3(0.0f, 0.9f, 0.0f),1.0f)); // Added Ambient Light Coefficient
    // Blue Sphere
    spheres.push_back(sphere(0.3f, vector3(0.5f, 0.0f, -0.0f), vector3(0.0f, 0.0f, 1.0f), vector3(0.0f, 0.0f, 0.2f),0.2f)); // Added Ambient Light Coefficient

    // Tetrahedron Setup
    vector3 posTop(0.0f, 0.5f, 0.0f);
    vector3 posLeft(-0.5f, -0.5f, 0.5f);
    vector3 posRight(0.5f, -0.5f, 0.5f);
    vector3 posBack(0.0f, -0.5f, -0.5f);

    tetrahedron myTetra(posTop, posLeft, posRight, posBack, vector3(1.0f, 0.0f, 1.0f));


    // Ray Tracing Loop
    while (!glfwWindowShouldClose(window))
    {
        // Time & Input
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        processInput(window);

        // Update Camera (Animation)
        processInput(window);
       

        // C. Ray Tracing Loop
        for (int y = 0; y < height; y++){
            for (int x = 0; x < width; x++){
                float u_coor =  ((float(x) + 0.5f) / width) * 2.0f - 1.0f;
                float v_coor = ((float(y) + 0.5f) / height) * 2.0f - 1.0f;
                u_coor *= (float(width) / height); 

                // Generate Ray from Camera
                ray r = camera.generateRay(u_coor, v_coor);

                vector3 pixelColor(0.2f, 0.2f, 0.2f); 
                float t_closest = 1e5f;

                // Red Axis (X)
                if (intersectAxis(r, 0, axisCenter, axisWidth, t_closest)) {
                    pixelColor = vector3(1.0f, 0.0f, 0.0f);
                }
                // Green Axis (Y)
                if (intersectAxis(r, 1, axisCenter, axisWidth, t_closest)) {
                    pixelColor = vector3(0.0f, 1.0f, 0.0f);
                }
                // Blue Axis (Z)
                if (intersectAxis(r, 2, axisCenter, axisWidth, t_closest)) {
                    pixelColor = vector3(0.0f, 0.0f, 1.0f);
                }

                myTetra.intersect(r, t_closest, pixelColor);

                for (size_t i = 0; i < spheres.size(); i++){
                    if (spheres[i].intersect(r, t_closest)) {
                        // Geometry Vectors
                        vector3 hitPoint = r.origin + r.direction * t_closest;
                        vector3 n = spheres[i].getNormal(hitPoint);
                        vector3 vL = (lightPos - hitPoint).normalize();
                        
                        // Caculate the Half-Vector for Blinn-Phong Specular from the Light and Position of the Camera
                        vector3 vE = (camera.eye - hitPoint).normalize(); 
                        vector3 vH = (vL + vE).normalize();

                        // Ambient
                        vector3 ambientColor = spheres[i].rgbColor.vectorMultpilcation(ambientIntensity);

                        // Diffuse
                        float dotNL = std::max(0.0f, n.dotProduct(vL));
                        vector3 diffuseColor = spheres[i].rgbColor.vectorMultpilcation(lightColor) * dotNL;

                        // Specular (Blinn-Phong)
                        float shininess = 50.0f; 
                        float dotNH = std::max(0.0f, n.dotProduct(vH));
                        float specPower = std::pow(dotNH, shininess);
                        vector3 specularColor = lightColor * (spheres[i].specularLightK * specPower);

                        pixelColor = ambientColor + diffuseColor + specularColor;
                        
                        // Prevent the "Black Hole" artifact by ensuring values don't exceed 1.0

                        if (pixelColor.x > 1.0f) pixelColor.x = 1.0f;
                        if (pixelColor.y > 1.0f) pixelColor.y = 1.0f;
                        if (pixelColor.z > 1.0f) pixelColor.z = 1.0f;
                    }
                }

                // Write Color to Image Array
                int idx = (y * width + x) * 3;
                image[idx]   = (unsigned char)(pixelColor.x * 255.0f);
                image[idx+1] = (unsigned char)(pixelColor.y * 255.0f);
                image[idx+2] = (unsigned char)(pixelColor.z * 255.0f);
            }
        }

        // Render (Had to Adjust to work with the movement added with WASD)
        // Bind Texture
        glBindTexture(GL_TEXTURE_2D, texture);
        // Upload new pixels
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);

        // Clear screen
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Draw quad
        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Swap buffers
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    
    // Cleanup
    delete[] image;
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glfwTerminate();
    return 0;
}

// process all input
void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    
   if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
        if (!eKeyPressed) {
            camera.ToggleMode();
            eKeyPressed = true;
            std::cout << "Switched Mode" << std::endl;
        }
    } else {
        eKeyPressed = false;
    }

    // Camera Speed
    float cameraSpeed = 2.5f * deltaTime; 

    // WASD Controls (Orbit Logic)
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.camPitch += cameraSpeed; 
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.camPitch -= cameraSpeed; 
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.camYaw -= cameraSpeed;   
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.camYaw += cameraSpeed;   

    // Clamp Pitch so screen doesn't flip
    if (camera.camPitch > 1.5f)camera.camPitch = 1.5f;
    if (camera.camPitch < -1.5f)camera.camPitch = -1.5f;

    camera.UpdateView();
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}


