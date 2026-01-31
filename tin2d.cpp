#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <cmath>

float zoom = 1.0f;
float panX = 0.0f, panY = 0.0f;
bool drag = false;
double lastX, lastY;

void scroll(GLFWwindow* w, double x, double y) {
    zoom *= (1.0f + y * 0.1f);
}

void mouse(GLFWwindow* w, int btn, int act, int m) {
    if (btn == GLFW_MOUSE_BUTTON_LEFT) {
        drag = (act == GLFW_PRESS);
        if (drag) glfwGetCursorPos(w, &lastX, &lastY);
    }
}

void motion(GLFWwindow* w, double x, double y) {
    if (drag) {
        panX += (x - lastX) / (400.0 * zoom);
        panY -= (y - lastY) / (400.0 * zoom);
        lastX = x;
        lastY = y;
    }
}

int main(int argc, char** argv) {
    std::vector<float> vx, vy, vz;
    std::vector<int> f1, f2, f3;
    
    std::ifstream file(argc > 1 ? argv[1] : "tin.obj");
    if (!file) { std::cerr << "Erreur fichier\n"; return 1; }
    
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string type;
        iss >> type;
        
        if (type == "v") {
            float x, y, z;
            iss >> x >> y >> z;
            vx.push_back(x);
            vy.push_back(y);
            vz.push_back(z);
        } else if (type == "f") {
            int a, b, c;
            iss >> a >> b >> c;
            f1.push_back(a-1);
            f2.push_back(b-1);
            f3.push_back(c-1);
        }
    }
    
    std::cout << vx.size() << " vertices, " << f1.size() << " triangles\n";
    
    if (!glfwInit()) return -1;
    GLFWwindow* win = glfwCreateWindow(800, 800, "TIN 2D", NULL, NULL);
    if (!win) { glfwTerminate(); return -1; }
    
    glfwMakeContextCurrent(win);
    glfwSetScrollCallback(win, scroll);
    glfwSetMouseButtonCallback(win, mouse);
    glfwSetCursorPosCallback(win, motion);
    
    glClearColor(1, 1, 1, 1);
    
    while (!glfwWindowShouldClose(win)) {
        glClear(GL_COLOR_BUFFER_BIT);
        
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(-1/zoom + panX, 1/zoom + panX, -1/zoom + panY, 1/zoom + panY, -1, 1);
        
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        
        // Triangles remplis
        glBegin(GL_TRIANGLES);
        for (size_t i = 0; i < f1.size(); i++) {
            float h = (vy[f1[i]] + vy[f2[i]] + vy[f3[i]]) / 3.0f;
            float c = (h - 36.0f) * 0.5f;
            glColor3f(0.3f + c*0.3f, 0.5f + c*0.2f, 0.8f);
            
            glVertex2f(vx[f1[i]], vz[f1[i]]);
            glVertex2f(vx[f2[i]], vz[f2[i]]);
            glVertex2f(vx[f3[i]], vz[f3[i]]);
        }
        glEnd();
        
        // Contours
        glColor3f(0, 0, 0);
        glBegin(GL_LINES);
        for (size_t i = 0; i < f1.size(); i++) {
            glVertex2f(vx[f1[i]], vz[f1[i]]);
            glVertex2f(vx[f2[i]], vz[f2[i]]);
            
            glVertex2f(vx[f2[i]], vz[f2[i]]);
            glVertex2f(vx[f3[i]], vz[f3[i]]);
            
            glVertex2f(vx[f3[i]], vz[f3[i]]);
            glVertex2f(vx[f1[i]], vz[f1[i]]);
        }
        glEnd();
        
        glfwSwapBuffers(win);
        glfwPollEvents();
    }
    
    glfwTerminate();
    return 0;
}
