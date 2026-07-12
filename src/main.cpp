#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>

#include "Grid.h"

// --- Window settings ---
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 800;
const int GRID_N = 10; // smaller grid, bigger cells

// Globals for user input
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;

// Hover and drag state for vectors
int hoveredCellX = -1;
int hoveredCellY = -1;
bool isHoveredVelX = false;

bool isDraggingVector = false;
int dragCellX = -1;
int dragCellY = -1;
bool dragIsVelX = false;

// Create the simulation grid
Grid grid(GRID_N, GRID_N, 0.1f);

// Mouse callbacks
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (ImGui::GetIO().WantCaptureMouse) return; 
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS && hoveredCellX != -1) {
            isDraggingVector = true;
            dragCellX = hoveredCellX;
            dragCellY = hoveredCellY;
            dragIsVelX = isHoveredVelX;
        } else if (action == GLFW_RELEASE) {
            isDraggingVector = false;
        }
    }
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    int winWidth, winHeight;
    glfwGetWindowSize(window, &winWidth, &winHeight);
    
    // Normalized screen coordinates (0 to 1)
    float normX = (float)xpos / winWidth;
    float normY = (float)(winHeight - ypos) / winHeight; // Flip Y
    
    // Grid coordinates (0 to GRID_N)
    float gx = normX * GRID_N;
    float gy = normY * GRID_N;

    if (isDraggingVector) {
        // Scale the dragged vector based on mouse distance from its origin
        float originX = dragIsVelX ? dragCellX : (dragCellX + 0.5f);
        float originY = dragIsVelX ? (dragCellY + 0.5f) : dragCellY;
        
        // Multiplier translates screen movement into velocity units
        float dragSensitivity = 10.0f; 
        
        if (dragIsVelX) {
            grid.vel_X[dragCellX * GRID_N + dragCellY] = (gx - originX) * dragSensitivity;
        } else {
            grid.vel_Y[dragCellX * GRID_N + dragCellY] = (gy - originY) * dragSensitivity;
        }
    } else {
        // Find which vector face we are hovering over
        float minDist = 0.3f; // Snap radius in grid units
        hoveredCellX = -1; 
        hoveredCellY = -1;
        
        // Check closest X-face (vertical edges)
        int cx = (int)(gx + 0.5f);
        int cy = (int)gy;
        if (cx >= 0 && cx < GRID_N && cy >= 0 && cy < GRID_N) {
            float dist = std::sqrt(std::pow(gx - cx, 2) + std::pow(gy - (cy + 0.5f), 2));
            if (dist < minDist) {
                minDist = dist;
                hoveredCellX = cx; hoveredCellY = cy; isHoveredVelX = true;
            }
        }
        
        // Check closest Y-face (horizontal edges)
        cx = (int)gx;
        cy = (int)(gy + 0.5f);
        if (cx >= 0 && cx < GRID_N && cy >= 0 && cy < GRID_N) {
            float dist = std::sqrt(std::pow(gx - (cx + 0.5f), 2) + std::pow(gy - cy, 2));
            if (dist < minDist) {
                minDist = dist;
                hoveredCellX = cx; hoveredCellY = cy; isHoveredVelX = false;
            }
        }
    }
}


// Utility to compile shaders
unsigned int compileShader(const char* vertexPath, const char* fragmentPath) {
    std::string vertexCode, fragmentCode;
    std::ifstream vShaderFile(vertexPath), fShaderFile(fragmentPath);
    if (!vShaderFile.is_open() || !fShaderFile.is_open()) {
        std::cout << "Failed to open shader files!" << std::endl; return 0;
    }
    std::stringstream vShaderStream, fShaderStream;
    vShaderStream << vShaderFile.rdbuf(); fShaderStream << fShaderFile.rdbuf();
    vertexCode = vShaderStream.str(); fragmentCode = fShaderStream.str();
    const char* vShaderCode = vertexCode.c_str(); const char* fShaderCode = fragmentCode.c_str();

    unsigned int vertex, fragment;
    vertex = glCreateShader(GL_VERTEX_SHADER); glShaderSource(vertex, 1, &vShaderCode, NULL); glCompileShader(vertex);
    fragment = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(fragment, 1, &fShaderCode, NULL); glCompileShader(fragment);
    
    unsigned int id = glCreateProgram();
    glAttachShader(id, vertex); glAttachShader(id, fragment); glLinkProgram(id);
    
    glDeleteShader(vertex); glDeleteShader(fragment);
    return id;
}

// Update viewport when window is resized
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

int main()
{
    // 1. Initialize GLFW
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Smoke Simulation", NULL, NULL);
    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    // 2. Load OpenGL function pointers with GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // 3. Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // ---------------------------------------------------------
    // TODO 1: Compile your Shader Program (smoke.vert & smoke.frag)
    // ---------------------------------------------------------
    // unsigned int smokeShader = compileShader("../shaders/smoke.vert", "../shaders/smoke.frag");
    
    // I added this one for you to draw the vectors!
    unsigned int lineShader = compileShader("../shaders/line.vert", "../shaders/line.frag");


    // ---------------------------------------------------------
    // TODO 2: Setup Fullscreen Quad VAO/VBO
    // ---------------------------------------------------------
    // Define 4 vertices (x, y, u, v) covering -1.0 to 1.0 in NDC space.
    // Create a Vertex Array Object (VAO) and Vertex Buffer Object (VBO).
    unsigned int quadVAO = 0; 

    // ---------------------------------------------------------
    // TODO 3: Setup OpenGL Texture for Smoke Density
    // ---------------------------------------------------------
    // Generate a texture (glGenTextures).
    // Set parameters (GL_TEXTURE_MIN_FILTER = GL_LINEAR).
    // Allocate it as a 1D or 2D texture using glTexImage2D with format GL_RED and type GL_FLOAT.
    unsigned int smokeTexture = 0;

    // ---------------------------------------------------------
    // Setup Vector Lines VAO/VBO
    // ---------------------------------------------------------
    unsigned int linesVAO, linesVBO;
    glGenVertexArrays(1, &linesVAO);
    glGenBuffers(1, &linesVBO);
    glBindVertexArray(linesVAO);
    glBindBuffer(GL_ARRAY_BUFFER, linesVBO);
    // Allocate enough memory for max possible lines (2 vertices per cell, 2 floats per vertex)
    glBufferData(GL_ARRAY_BUFFER, GRID_N * GRID_N * 2 * 2 * sizeof(float), NULL, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);


    // Simulation parameters for ImGui
    bool showVectors = true; // Default to true now!
    bool showDivergence = false;
    float simViscosity = 0.0f;
    float simDiffusion = 0.0f;
    float vectorScale = 0.002f; // Much smaller default scale so vectors aren't huge!
    float neonColor[3] = { 0.0f, 1.0f, 0.5f }; // Sebastian Lague style color

    // 4. Render Loop
    while (!glfwWindowShouldClose(window))
    {
        // --- 4a. Fluid Simulation Step (Math) ---
        // TODO: Call your velocity and density solver functions here!
        // grid.vel_step(...);
        // grid.dens_step(...);

        // --- 4b. Update Texture ---
        // TODO: Update 'smokeTexture' with the new grid.smoke_density data using glTexSubImage2D!

        // --- 4c. Render UI & Background ---
        glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // UI Panel
        ImGui::Begin("Simulation Controls");
        ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);
        ImGui::Checkbox("Show Velocity Vectors", &showVectors);
        ImGui::Checkbox("Show Divergence", &showDivergence);
        ImGui::SliderFloat("Vector Scale", &vectorScale, 0.0001f, 0.05f, "%.4f"); // Adjustable scale!
        ImGui::ColorEdit3("Smoke Color", neonColor);
        ImGui::SliderFloat("Viscosity", &simViscosity, 0.0f, 1.0f);
        ImGui::SliderFloat("Diffusion", &simDiffusion, 0.0f, 1.0f);
        ImGui::End();

        // --- 4d. Draw the Smoke Quad ---
        // TODO: Use your shader program
        // TODO: Set uniform variables (smokeColor, etc)
        // TODO: Bind the smokeTexture to GL_TEXTURE0
        // TODO: Bind quadVAO and glDrawElements / glDrawArrays

        // Prepare line shader (used for both lines and colored quads)
        glUseProgram(lineShader);
        glBindVertexArray(linesVAO);
        glBindBuffer(GL_ARRAY_BUFFER, linesVBO);
        int colorLoc = glGetUniformLocation(lineShader, "lineColor");

        // --- 4e. Draw Divergence (MAC Grid Style) ---
        if (showDivergence) {
            grid.calc_div(); // Call the user's divergence calculation!
            
            for (int y = 0; y < grid.getHeight(); y++) {
                for (int x = 0; x < grid.getWidth(); x++) {
                    
                    float divergence = grid.div[x * grid.getWidth() + y]; // Read from the user's div array
                    
                    if (std::abs(divergence) > 0.001f) {
                        // Red for positive (expansion/source), Blue for negative (compression/sink)
                        float r = divergence > 0.0f ? 1.0f : 0.0f;
                        float b = divergence < 0.0f ? 1.0f : 0.0f;
                        
                        // Map magnitude to brightness
                        float intensity = std::min(std::abs(divergence) * 0.1f, 1.0f); // Adjust 0.1f multiplier if it's too bright or dim
                        glUniform3f(colorLoc, r * intensity, 0.0f, b * intensity);
                        
                        float px = (float)x / grid.getWidth();
                        float py = (float)y / grid.getHeight();
                        float pw = 1.0f / grid.getWidth();
                        float ph = 1.0f / grid.getHeight();
                        
                        float quad[12] = {
                            px, py,           px + pw, py,      px, py + ph,     // Triangle 1
                            px + pw, py,      px + pw, py + ph, px, py + ph      // Triangle 2
                        };
                        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
                        glDrawArrays(GL_TRIANGLES, 0, 6);
                    }
                }
            }
        }

        // --- 4f. Draw Velocity Vectors ---
        if (showVectors) {
            std::vector<float> gridLines;
            std::vector<float> xVelLines;
            std::vector<float> yVelLines;
            std::vector<float> hoveredLines; // White lines for hover feedback
            
            // 1. Generate Grid Lines
            for (int i = 0; i <= grid.getWidth(); i++) {
                float x = (float)i / grid.getWidth();
                gridLines.push_back(x); gridLines.push_back(0.0f);
                gridLines.push_back(x); gridLines.push_back(1.0f);
            }
            for (int i = 0; i <= grid.getHeight(); i++) {
                float y = (float)i / grid.getHeight();
                gridLines.push_back(0.0f); gridLines.push_back(y);
                gridLines.push_back(1.0f); gridLines.push_back(y);
            }

            // Generate line coordinates based on staggered vel_X and vel_Y
            for (int y = 0; y < grid.getHeight(); y++) {
                for (int x = 0; x < grid.getWidth(); x++) {
                    float vx = grid.vel_X[x * grid.getWidth() + y]; 
                    float vy = grid.vel_Y[x * grid.getWidth() + y];
                    
                    // Always draw X vectors so you can grab them (even if length 0)
                    float startX = (float)x / grid.getWidth();
                    float startY = ((float)y + 0.5f) / grid.getHeight();
                    float endX = startX + (vx * vectorScale);
                    // If length is very small, draw a tiny tick so it's visible to click on
                    if (std::abs(vx * vectorScale) < 0.01f) endX = startX + 0.01f;
                    
                    if ((hoveredCellX == x && hoveredCellY == y && isHoveredVelX) || 
                        (isDraggingVector && dragCellX == x && dragCellY == y && dragIsVelX)) {
                        hoveredLines.push_back(startX); hoveredLines.push_back(startY);
                        hoveredLines.push_back(endX);   hoveredLines.push_back(startY);
                    } else {
                        xVelLines.push_back(startX); xVelLines.push_back(startY);
                        xVelLines.push_back(endX);   xVelLines.push_back(startY);
                    }
                    
                    // Always draw Y vectors
                    float startY_x = ((float)x + 0.5f) / grid.getWidth();
                    float startY_y = (float)y / grid.getHeight();
                    float endY_y = startY_y + (vy * vectorScale);
                    // Minimum length tick
                    if (std::abs(vy * vectorScale) < 0.01f) endY_y = startY_y + 0.01f;
                    
                    if ((hoveredCellX == x && hoveredCellY == y && !isHoveredVelX) || 
                        (isDraggingVector && dragCellX == x && dragCellY == y && !dragIsVelX)) {
                        hoveredLines.push_back(startY_x); hoveredLines.push_back(startY_y);
                        hoveredLines.push_back(startY_x); hoveredLines.push_back(endY_y);
                    } else {
                        yVelLines.push_back(startY_x); yVelLines.push_back(startY_y);
                        yVelLines.push_back(startY_x); yVelLines.push_back(endY_y);
                    }
                }
            }

            // Draw Grid Lines (Dark Gray)
            glUniform3f(colorLoc, 0.2f, 0.2f, 0.2f);
            glBufferSubData(GL_ARRAY_BUFFER, 0, gridLines.size() * sizeof(float), gridLines.data());
            glDrawArrays(GL_LINES, 0, gridLines.size() / 2);

            // Draw X Velocities (Red)
            if (!xVelLines.empty()) {
                glUniform3f(colorLoc, 1.0f, 0.0f, 0.0f);
                glBufferSubData(GL_ARRAY_BUFFER, 0, xVelLines.size() * sizeof(float), xVelLines.data());
                glDrawArrays(GL_LINES, 0, xVelLines.size() / 2);
            }
            
            // Draw Y Velocities (Green)
            if (!yVelLines.empty()) {
                glUniform3f(colorLoc, 0.0f, 1.0f, 0.0f);
                glBufferSubData(GL_ARRAY_BUFFER, 0, yVelLines.size() * sizeof(float), yVelLines.data());
                glDrawArrays(GL_LINES, 0, yVelLines.size() / 2);
            }
            
            // Draw Hovered Vector (White)
            if (!hoveredLines.empty()) {
                glUniform3f(colorLoc, 1.0f, 1.0f, 1.0f);
                glBufferSubData(GL_ARRAY_BUFFER, 0, hoveredLines.size() * sizeof(float), hoveredLines.data());
                glDrawArrays(GL_LINES, 0, hoveredLines.size() / 2);
            }
        }

        // Render ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();

    return 0;
}
