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
float vectorScale = 0.002f; // Global so mouse callback can see it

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
        // Match sensitivity exactly to vectorScale so the arrow tip follows the mouse!
        float dragSensitivity = 1.0f / (GRID_N * vectorScale); 
        
        if (dragIsVelX) {
            grid.vel_X[dragCellX * GRID_N + dragCellY] = (gx - originX) * dragSensitivity;
        } else {
            grid.vel_Y[dragCellX * GRID_N + dragCellY] = (gy - originY) * dragSensitivity;
        }
    } else {
        // Find which vector face we are hovering over
        float minDist = 0.4f; // Slightly larger snap radius for easier grabbing
        hoveredCellX = -1; 
        hoveredCellY = -1;
        
        // Check all vectors to see if we are hovering over their line segments
        for (int y = 0; y < GRID_N; y++) {
            for (int x = 0; x < GRID_N; x++) {
                // --- Check vel_X ---
                float originXx = x;
                float originXy = y + 0.5f;
                float vx = grid.vel_X[x * GRID_N + y];
                float endXx = originXx + (vx * vectorScale * GRID_N);
                
                float min_xx = std::min(originXx, endXx);
                float max_xx = std::max(originXx, endXx);
                
                float distX = 0.0f;
                if (gx < min_xx) distX = std::sqrt(std::pow(gx - min_xx, 2) + std::pow(gy - originXy, 2));
                else if (gx > max_xx) distX = std::sqrt(std::pow(gx - max_xx, 2) + std::pow(gy - originXy, 2));
                else distX = std::abs(gy - originXy); // Mouse is along the body of the arrow

                if (distX < minDist) {
                    minDist = distX;
                    hoveredCellX = x; hoveredCellY = y; isHoveredVelX = true;
                }
                
                // --- Check vel_Y ---
                float originYx = x + 0.5f;
                float originYy = y;
                float vy = grid.vel_Y[x * GRID_N + y];
                float endYy = originYy + (vy * vectorScale * GRID_N);
                
                float min_yy = std::min(originYy, endYy);
                float max_yy = std::max(originYy, endYy);
                
                float distY = 0.0f;
                if (gy < min_yy) distY = std::sqrt(std::pow(gx - originYx, 2) + std::pow(gy - min_yy, 2));
                else if (gy > max_yy) distY = std::sqrt(std::pow(gx - originYx, 2) + std::pow(gy - max_yy, 2));
                else distY = std::abs(gx - originYx); // Mouse is along the body of the arrow
                
                if (distY < minDist) {
                    minDist = distY;
                    hoveredCellX = x; hoveredCellY = y; isHoveredVelX = false;
                }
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

// Helper to push line and arrowhead vertices
void pushArrow(std::vector<float>& lines, float startX, float startY, float endX, float endY, bool isX) {
    lines.push_back(startX); lines.push_back(startY);
    lines.push_back(endX);   lines.push_back(endY);
    
    float dx = endX - startX;
    float dy = endY - startY;
    float len = std::sqrt(dx*dx + dy*dy);
    
    // Only draw arrowhead if the vector has a significant length
    if (len > 0.001f) {
        float arrowLen = std::min(0.015f, len * 0.3f);
        if (isX) {
            float dir = (dx > 0) ? 1.0f : -1.0f;
            lines.push_back(endX); lines.push_back(endY);
            lines.push_back(endX - dir * arrowLen * 0.866f); lines.push_back(endY + arrowLen * 0.5f);
            lines.push_back(endX); lines.push_back(endY);
            lines.push_back(endX - dir * arrowLen * 0.866f); lines.push_back(endY - arrowLen * 0.5f);
        } else {
            float dir = (dy > 0) ? 1.0f : -1.0f;
            lines.push_back(endX); lines.push_back(endY);
            lines.push_back(endX + arrowLen * 0.5f); lines.push_back(endY - dir * arrowLen * 0.866f);
            lines.push_back(endX); lines.push_back(endY);
            lines.push_back(endX - arrowLen * 0.5f); lines.push_back(endY - dir * arrowLen * 0.866f);
        }
    }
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
    // Allocate generous memory for arrows (main line + arrowheads = 6 vertices), grid lines, points
    glBufferData(GL_ARRAY_BUFFER, GRID_N * GRID_N * 40 * sizeof(float), NULL, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);


    // Simulation parameters for ImGui
    bool showVectors = true; // Default to true now!
    bool showDivergence = false;
    bool showPressure = false;
    float divSensitivity = 0.01f; // User adjustable sensitivity
    float pressSensitivity = 1.0f; // User adjustable sensitivity for pressure
    float simViscosity = 0.0f;
    float simDiffusion = 0.0f;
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
        ImGui::Checkbox("Show Pressure", &showPressure);
        ImGui::SliderFloat("Div Sensitivity", &divSensitivity, 0.001f, 0.1f, "%.4f");
        ImGui::SliderFloat("Press Sensitivity", &pressSensitivity, 0.01f, 2.0f, "%.4f");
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
            
            ImDrawList* drawList = ImGui::GetForegroundDrawList();
            int winWidth, winHeight;
            glfwGetWindowSize(window, &winWidth, &winHeight);
            
            for (int y = 0; y < grid.getHeight(); y++) {
                for (int x = 0; x < grid.getWidth(); x++) {
                    
                    float divergence = grid.div[x * grid.getWidth() + y]; // Read from the user's div array
                    
                    float px = (float)x / grid.getWidth();
                    float py = (float)y / grid.getHeight();
                    float pw = 1.0f / grid.getWidth();
                    float ph = 1.0f / grid.getHeight();
                    
                    if (std::abs(divergence) > 0.001f) {
                        // Red for positive (expansion/source), Blue for negative (compression/sink)
                        float r = divergence > 0.0f ? 1.0f : 0.0f;
                        float b = divergence < 0.0f ? 1.0f : 0.0f;
                        
                        // Map magnitude to brightness
                        float intensity = std::min(std::abs(divergence) * divSensitivity, 1.0f);
                        glUniform3f(colorLoc, r * intensity, 0.0f, b * intensity);
                        
                        float quad[12] = {
                            px, py,           px + pw, py,      px, py + ph,     // Triangle 1
                            px + pw, py,      px + pw, py + ph, px, py + ph      // Triangle 2
                        };
                        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
                        glDrawArrays(GL_TRIANGLES, 0, 6);
                    }
                    
                    // Draw divergence text in center of cell
                    float screenX = (px + pw * 0.5f) * winWidth;
                    float screenY = (1.0f - (py + ph * 0.5f)) * winHeight; // OpenGL Y is bottom-up
                    
                    char textBuf[32];
                    snprintf(textBuf, sizeof(textBuf), "%.2f", divergence);
                    ImVec2 textSize = ImGui::CalcTextSize(textBuf);
                    
                    // Dim the text if it's 0 to reduce clutter
                    ImU32 textColor = (std::abs(divergence) > 0.001f) ? IM_COL32(255, 255, 255, 255) : IM_COL32(150, 150, 150, 150);
                    drawList->AddText(ImVec2(screenX - textSize.x * 0.5f, screenY - textSize.y * 0.5f), textColor, textBuf);
                }
            }
        }
        
        // --- 4f. Draw Pressure ---
        if (showPressure && !showDivergence) { // Don't draw both at the same time!
            grid.update_pressure(); // Call the user's pressure update calculation!
            
            ImDrawList* drawList = ImGui::GetForegroundDrawList();
            int winWidth, winHeight;
            glfwGetWindowSize(window, &winWidth, &winHeight);
            
            for (int y = 0; y < grid.getHeight(); y++) {
                for (int x = 0; x < grid.getWidth(); x++) {
                    
                    float p = grid.pressure[x * grid.getWidth() + y]; 
                    
                    float px = (float)x / grid.getWidth();
                    float py = (float)y / grid.getHeight();
                    float pw = 1.0f / grid.getWidth();
                    float ph = 1.0f / grid.getHeight();
                    
                    if (std::abs(p) > 0.001f) {
                        // Map pressure magnitude to green brightness
                        float intensity = std::min(std::abs(p) * pressSensitivity, 1.0f);
                        glUniform3f(colorLoc, 0.0f, intensity, 0.0f);
                        
                        float quad[12] = {
                            px, py,           px + pw, py,      px, py + ph,     // Triangle 1
                            px + pw, py,      px + pw, py + ph, px, py + ph      // Triangle 2
                        };
                        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
                        glDrawArrays(GL_TRIANGLES, 0, 6);
                    }
                    
                    // Draw pressure text in center of cell
                    float screenX = (px + pw * 0.5f) * winWidth;
                    float screenY = (1.0f - (py + ph * 0.5f)) * winHeight; // OpenGL Y is bottom-up
                    
                    char textBuf[32];
                    snprintf(textBuf, sizeof(textBuf), "%.2f", p);
                    ImVec2 textSize = ImGui::CalcTextSize(textBuf);
                    
                    ImU32 textColor = (std::abs(p) > 0.001f) ? IM_COL32(255, 255, 255, 255) : IM_COL32(150, 150, 150, 150);
                    drawList->AddText(ImVec2(screenX - textSize.x * 0.5f, screenY - textSize.y * 0.5f), textColor, textBuf);
                }
            }
        }

        // --- 4f. Draw Velocity Vectors ---
        if (showVectors) {
            std::vector<float> gridLines;
            std::vector<float> xVelLines;
            std::vector<float> yVelLines;
            std::vector<float> hoveredLines; // White lines for hover feedback
            std::vector<float> vectorOrigins; // Points at origins
            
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
                    
                    // X vectors
                    float startX = (float)x / grid.getWidth();
                    float startY = ((float)y + 0.5f) / grid.getHeight();
                    float endX = startX + (vx * vectorScale);
                    vectorOrigins.push_back(startX); vectorOrigins.push_back(startY);
                    
                    if ((hoveredCellX == x && hoveredCellY == y && isHoveredVelX) || 
                        (isDraggingVector && dragCellX == x && dragCellY == y && dragIsVelX)) {
                        pushArrow(hoveredLines, startX, startY, endX, startY, true);
                    } else {
                        pushArrow(xVelLines, startX, startY, endX, startY, true);
                    }
                    
                    // Y vectors
                    float startY_x = ((float)x + 0.5f) / grid.getWidth();
                    float startY_y = (float)y / grid.getHeight();
                    float endY_y = startY_y + (vy * vectorScale);
                    vectorOrigins.push_back(startY_x); vectorOrigins.push_back(startY_y);
                    
                    if ((hoveredCellX == x && hoveredCellY == y && !isHoveredVelX) || 
                        (isDraggingVector && dragCellX == x && dragCellY == y && !dragIsVelX)) {
                        pushArrow(hoveredLines, startY_x, startY_y, startY_x, endY_y, false);
                    } else {
                        pushArrow(yVelLines, startY_x, startY_y, startY_x, endY_y, false);
                    }
                }
            }

            // Draw Grid Lines (Dark Gray)
            glUniform3f(colorLoc, 0.2f, 0.2f, 0.2f);
            glBufferSubData(GL_ARRAY_BUFFER, 0, gridLines.size() * sizeof(float), gridLines.data());
            glDrawArrays(GL_LINES, 0, gridLines.size() / 2);

            glLineWidth(2.0f); // Make arrows thicker!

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

            // Draw origins as dots so zero-length vectors are visible and clickable
            if (!vectorOrigins.empty()) {
                glPointSize(4.0f);
                glUniform3f(colorLoc, 0.6f, 0.6f, 0.6f); // Light gray dots
                glBufferSubData(GL_ARRAY_BUFFER, 0, vectorOrigins.size() * sizeof(float), vectorOrigins.data());
                glDrawArrays(GL_POINTS, 0, vectorOrigins.size() / 2);
            }
            
            glLineWidth(1.0f); // Reset line width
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
