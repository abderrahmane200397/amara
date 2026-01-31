#include <GLFW/glfw3.h>
#include <GL/gl.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>

// Structure pour stocker les données du modèle
struct Vertex {
    float x, y, z;
};

struct Triangle {
    unsigned int v1, v2, v3;
};

struct Model {
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    float minX, maxX, minZ, maxZ;
};

// Variables globales pour la vue
float zoom = 1.0f;
float panX = 0.0f;
float panY = 0.0f;
double lastMouseX = 0.0;
double lastMouseY = 0.0;
bool mousePressed = false;

// Fonction pour charger le fichier OBJ
bool loadOBJ(const char* path, Model& model) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Erreur: Impossible d'ouvrir le fichier " << path << std::endl;
        return false;
    }

    model.minX = model.minZ = 1e10f;
    model.maxX = model.maxZ = -1e10f;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            Vertex v;
            iss >> v.x >> v.y >> v.z;
            model.vertices.push_back(v);
            
            // Calculer les bornes pour centrer la vue
            if (v.x < model.minX) model.minX = v.x;
            if (v.x > model.maxX) model.maxX = v.x;
            if (v.z < model.minZ) model.minZ = v.z;
            if (v.z > model.maxZ) model.maxZ = v.z;
        }
        else if (prefix == "f") {
            Triangle t;
            iss >> t.v1 >> t.v2 >> t.v3;
            model.triangles.push_back(t);
        }
    }

    file.close();
    std::cout << "Modèle chargé: " << model.vertices.size() << " vertices, " 
              << model.triangles.size() << " triangles" << std::endl;
    std::cout << "Bornes X: [" << model.minX << ", " << model.maxX << "]" << std::endl;
    std::cout << "Bornes Z: [" << model.minZ << ", " << model.maxZ << "]" << std::endl;
    return true;
}

// Callback pour le scroll de la souris (zoom)
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    zoom *= (1.0f + (float)yoffset * 0.1f);
    if (zoom < 0.1f) zoom = 0.1f;
    if (zoom > 10.0f) zoom = 10.0f;
}

// Callback pour les boutons de la souris
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            mousePressed = true;
            glfwGetCursorPos(window, &lastMouseX, &lastMouseY);
        } else if (action == GLFW_RELEASE) {
            mousePressed = false;
        }
    }
}

// Callback pour le mouvement de la souris
void cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    if (mousePressed) {
        double deltaX = xpos - lastMouseX;
        double deltaY = ypos - lastMouseY;
        
        panX += (float)deltaX * 2.0f / zoom;
        panY -= (float)deltaY * 2.0f / zoom;
        
        lastMouseX = xpos;
        lastMouseY = ypos;
    }
}

// Callback pour les touches du clavier
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS || action == GLFW_REPEAT) {
        if (key == GLFW_KEY_R) {
            // Reset vue
            zoom = 1.0f;
            panX = 0.0f;
            panY = 0.0f;
        }
    }
}

int main(int argc, char** argv) {
    // Vérifier les arguments
    const char* objPath = "tin.obj";
    if (argc > 1) {
        objPath = argv[1];
    }

    // Initialiser GLFW
    if (!glfwInit()) {
        std::cerr << "Erreur: Impossible d'initialiser GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_SAMPLES, 4);

    // Créer la fenêtre
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Vue 2D - Triangles (Plan X-Z)", nullptr, nullptr);
    if (!window) {
        std::cerr << "Erreur: Impossible de créer la fenêtre" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetKeyCallback(window, keyCallback);

    std::cout << "Contrôles:" << std::endl;
    std::cout << "  - Clic gauche + glisser : déplacer la vue" << std::endl;
    std::cout << "  - Molette : zoom" << std::endl;
    std::cout << "  - R : réinitialiser la vue" << std::endl;
    std::cout << "  - ESC : quitter" << std::endl;

    // Configuration OpenGL
    glClearColor(0.95f, 0.95f, 0.95f, 1.0f);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Charger le modèle
    Model model;
    if (!loadOBJ(objPath, model)) {
        glfwTerminate();
        return -1;
    }

    // Calculer le centre et l'échelle
    float centerX = (model.minX + model.maxX) / 2.0f;
    float centerZ = (model.minZ + model.maxZ) / 2.0f;
    float rangeX = model.maxX - model.minX;
    float rangeZ = model.maxZ - model.minZ;
    float maxRange = std::max(rangeX, rangeZ);

    // Boucle de rendu
    while (!glfwWindowShouldClose(window)) {
        // Gestion des événements
        glfwPollEvents();
        
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }

        // Effacer l'écran
        glClear(GL_COLOR_BUFFER_BIT);

        // Configuration de la vue
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        float aspect = (float)width / (float)height;
        float viewRange = maxRange / (2.0f * zoom);
        
        if (aspect > 1.0f) {
            glOrtho(-viewRange * aspect + panX, viewRange * aspect + panX, 
                    -viewRange + panY, viewRange + panY, -1, 1);
        } else {
            glOrtho(-viewRange + panX, viewRange + panX, 
                    -viewRange / aspect + panY, viewRange / aspect + panY, -1, 1);
        }

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        // Dessiner les triangles (vue de dessus: plan X-Z)
        
        // D'abord les faces pleines
        glBegin(GL_TRIANGLES);
        for (const Triangle& t : model.triangles) {
            const Vertex& v1 = model.vertices[t.v1 - 1];
            const Vertex& v2 = model.vertices[t.v2 - 1];
            const Vertex& v3 = model.vertices[t.v3 - 1];
            
            // Couleur basée sur la hauteur (Y)
            float height = (v1.y + v2.y + v3.y) / 3.0f;
            float normalized = (height - 36.0f) / 2.0f;
            glColor4f(0.3f + normalized * 0.4f, 0.5f + normalized * 0.3f, 0.8f, 0.3f);
            
            // Projection 2D: utiliser X et Z, ignorer Y
            glVertex2f(v1.x - centerX, v1.z - centerZ);
            glVertex2f(v2.x - centerX, v2.z - centerZ);
            glVertex2f(v3.x - centerX, v3.z - centerZ);
        }
        glEnd();

        // Puis les contours
        glLineWidth(1.0f);
        glColor4f(0.2f, 0.2f, 0.3f, 0.8f);
        glBegin(GL_LINES);
        for (const Triangle& t : model.triangles) {
            const Vertex& v1 = model.vertices[t.v1 - 1];
            const Vertex& v2 = model.vertices[t.v2 - 1];
            const Vertex& v3 = model.vertices[t.v3 - 1];
            
            // Arête 1-2
            glVertex2f(v1.x - centerX, v1.z - centerZ);
            glVertex2f(v2.x - centerX, v2.z - centerZ);
            
            // Arête 2-3
            glVertex2f(v2.x - centerX, v2.z - centerZ);
            glVertex2f(v3.x - centerX, v3.z - centerZ);
            
            // Arête 3-1
            glVertex2f(v3.x - centerX, v3.z - centerZ);
            glVertex2f(v1.x - centerX, v1.z - centerZ);
        }
        glEnd();

        // Dessiner les axes de référence
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        // Axe X (rouge)
        glColor3f(1.0f, 0.0f, 0.0f);
        glVertex2f(-maxRange/2, 0);
        glVertex2f(maxRange/2, 0);
        // Axe Z (bleu)
        glColor3f(0.0f, 0.0f, 1.0f);
        glVertex2f(0, -maxRange/2);
        glVertex2f(0, maxRange/2);
        glEnd();

        // Échanger les buffers
        glfwSwapBuffers(window);
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
