// Based on templates from learnopengl.com
#include <GL/glew.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

// Own Classes 
#include "vector3.h"
#include "ray.h"
#include "camera.h"
#include "object.h"
#include "sphere.h"      
#include "tetrahedron.h"
#include "plane.h"

// Standard Libraries 
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm> 

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow *window);

// Settings (screen size)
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

// Recursive Ray Tracing Function
vector3 traceRay(const ray& r, std::vector<Object*>& scene, int depth, Object* lightBulb) {
    // Base Case: If ray has bounced too many times, stop.
    if (depth <= 0) return vector3(0.1f, 0.1f, 0.1f); // Return background color

    float t_closest = 1e5f;
    Object* hitObject = nullptr;
    vector3 hitNormal;

    // Find Closest Intersection
    for (Object* obj : scene) {
        if (obj == lightBulb) continue; // Don't self-intersect light for primary rays
        if (obj->intersect(r, t_closest, hitNormal)) {
            hitObject = obj;
        }
    }

    // Check Light Bulb Intersection (Visual only)
    float t_light = 1e5f;
    vector3 n_light;
    if (lightBulb->intersect(r, t_light, n_light)) {
        if (t_light < t_closest) return vector3(1, 1, 1); // Draw Light as White
    }

    // Shading & Recursion
    if (hitObject) {
        vector3 hitPoint = r.origin + r.direction * t_closest;
        vector3 vL = (lightPos - hitPoint).normalize();
        vector3 vE = (camera.eye - hitPoint).normalize();
        vector3 vH = (vL + vE).normalize();

        // Shadow Check: Cast a ray from hitPoint to lightPos and see if it hits anything
        bool isShadowed = false;
        vector3 toLight = lightPos - hitPoint;
        float distToLight = std::sqrt(toLight.dotProduct(toLight));
        
        ray shadowRay(hitPoint + (hitNormal * 0.001f), vL);
        float t_shadow = distToLight;
        vector3 dummyN;
        
        for (Object* obj : scene) {
            if (obj == lightBulb) continue;
            if (obj->intersect(shadowRay, t_shadow, dummyN)) {
                isShadowed = true;
                break;
            }
        }

        // Diffuse, Specular Shading (Phong Model), and Ambient
        vector3 ambient = hitObject->ambientK.vectorMultpilcation(ambientIntensity);
        vector3 diffuse(0,0,0);
        vector3 specular(0,0,0);

        if (!isShadowed) {
            float dotNL = std::max(0.0f, hitNormal.dotProduct(vL));
            diffuse = hitObject->diffuseK.vectorMultpilcation(lightColor) * dotNL;

            float dotNH = std::max(0.0f, hitNormal.dotProduct(vH));
            float specPower = std::pow(dotNH, hitObject->shininess);
            specular = hitObject->specularK.vectorMultpilcation(lightColor) * specPower;
        }

        vector3 localColor = ambient + diffuse + specular;

        // Glazed Surface Reflection (Recursive Ray Tracing)
        if (hitObject->isGlazed) {
            // Calculate Reflection Direction
            vector3 reflectDir = r.direction.reflect(hitNormal).normalize();
            
            // Offset origin to avoid self-intersection
            ray reflectRay(hitPoint + (hitNormal * 0.001f), reflectDir);
            
            // Call traceRay again with depth - 1
            vector3 reflectedColor = traceRay(reflectRay, scene, depth - 1, lightBulb);
            
            // Blend Local Color with Reflection
            // Formula: Local + (Reflected * Strength)
            return localColor + (reflectedColor * hitObject->reflectivity);
        }
        return localColor;
    }
    return vector3(0.20f, 0.2f, 0.2f); // Background Color
}

int main()
{
    // Setup (Window, Shaders, Buffers) - RUNS ONCE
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

    // Shader Compilation 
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

    // Vertex Data Setup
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

    // Texture Setup 
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // Changed to GL_Nearest to allow realtime change with 
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    // Ray Tracer Setup 
    const int width  = 200; 
    const int height = 200; 
    unsigned char* image = new unsigned char[width * height * 3]; 

    // Axis Setup 
    vector3 axisCenter(0.0f, 0.0f, 0.0f);
    float axisWidth = 0.02f;

    // Scene Setup Objects
    // Spheres
    std::vector<Object*> scene;    
    sphere* sphere1 = new sphere(0.5f, vector3(-0.5f, 0.50f, 0.0f), vector3(0.0f, 1.0f, 0.0f), vector3(0.0f, 0.9f, 0.0f), 100.0f);
    sphere* sphere2 = new sphere(0.3f, vector3(0.5f, 0.3f, 0.0f), vector3(0.0f, 0.0f, 1.0f), vector3(0.0f, 0.0f, 0.2f), 20.0f);
    
    sphere* lightBulb = new sphere(0.1f, lightPos, vector3(1,1,1), vector3(1,1,1), 0.0f);

    // Tetrahedron 
    vector3 posTop(0.0f, 0.5f, 0.0f);
    vector3 posLeft(-0.5f, -0.5f, 0.5f);
    vector3 posRight(0.5f, -0.5f, 0.5f);
    vector3 posBack(0.0f, -0.5f, -0.5f);
    tetrahedron* tetra = new tetrahedron(vector3(0.0f, 0.0f, 0.7f), 0.5f, vector3(1, 0, 1));

    // Glazing Planed
    plane* floor = new plane(vector3(0.0f, -0.5f, 0.0f), vector3(0.0f, 1.0f, 0.0f), vector3(0.5f, 0.5f, 0.5f));
    floor->isGlazed = true;
    floor->reflectivity = .50f; 

    scene.push_back(sphere1);
    scene.push_back(sphere2);
    scene.push_back(tetra);
    scene.push_back(lightBulb);
    scene.push_back(floor);

    // Ray Tracing Loop
    while (!glfwWindowShouldClose(window)){
        // Time & Input
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        processInput(window);

        // Update Camera (Animation)
        processInput(window);

        // Update Light Position (Animation)
        lightBulb->origin = lightPos;
        sphere1->origin.y = 0.3f * std::sin(currentFrame); 
        sphere2->origin.y = 0.3f * std::sin(currentFrame + 1.5f); // Offset so they don't move in sync

        // Move Tetrahedron up and down
        vector3 newPos(0.0f, 0.2f * sin(currentFrame), 0.7f); // Bobs up and down
        float newAngle = currentFrame * 2.0f;                 // Rotates continuously

        // Update the object
        tetra->updateTransform(newPos, newAngle);

        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                // Generate Ray for current pixel (x, y)
                float u_coor = ((float(x) + 0.5f) / width) * 2.0f - 1.0f;
                float v_coor = ((float(y) + 0.5f) / height) * 2.0f - 1.0f;
                u_coor *= (float(width) / height); 
                ray r = camera.generateRay(u_coor, v_coor);

                vector3 pixelColor(0.2f, 0.2f, 0.2f); 
                float t_closest = 1e5f;


                // Draw Axis (Debug)
                if (intersectAxis(r, 0, axisCenter, axisWidth, t_closest)) pixelColor = vector3(1.0f, 0.0f, 0.0f);
                else if (intersectAxis(r, 1, axisCenter, axisWidth, t_closest)) pixelColor = vector3(0.0f, 1.0f, 0.0f);
                else if (intersectAxis(r, 2, axisCenter, axisWidth, t_closest)) pixelColor = vector3(0.0f, 0.0f, 1.0f);
                else{
                    pixelColor = traceRay(r, scene, 3, lightBulb);
                }
                
                // Clamp
                if (pixelColor.x > 1.0f) pixelColor.x = 1.0f;
                if (pixelColor.y > 1.0f) pixelColor.y = 1.0f;
                if (pixelColor.z > 1.0f) pixelColor.z = 1.0f;
                
                int idx = (y * width + x) * 3;
                image[idx]   = (unsigned char)(pixelColor.x * 255.0f);
                image[idx+1] = (unsigned char)(pixelColor.y * 255.0f);
                image[idx+2] = (unsigned char)(pixelColor.z * 255.0f);
            } 
        } 

        // Update Texture and Render
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        glfwSwapBuffers(window);
        glfwPollEvents();
    } // End of While loop
          
    // Cleanup
    for (Object* obj : scene) {
        delete obj;
    }
    scene.clear();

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
    } 
    else {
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

    // LIGHT CONTROLS (IJKL + UO)
    float lightSpeed = 2.5f * deltaTime; 
    bool lightChanged = false;

    // X-Axis (Left/Right)
    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) { lightPos.x -= lightSpeed; lightChanged = true; }
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) { lightPos.x += lightSpeed; lightChanged = true; }
    
    // Y-Axis (Up/Down)
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS) { lightPos.y += lightSpeed; lightChanged = true; }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) { lightPos.y -= lightSpeed; lightChanged = true; }

    // Z-Axis (Forward/Back)
    if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS) { lightPos.z -= lightSpeed; lightChanged = true; }
    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) { lightPos.z += lightSpeed; lightChanged = true; }

    // Debug Print (Acts like a slider value display)
    if (lightChanged) {
        std::cout << "Light Pos: [" << lightPos.x << ", " << lightPos.y << ", " << lightPos.z << "]" << std::endl;
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}


