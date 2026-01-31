#include <GLFW/glfw3.h>
#include <GL/gl.h>
#include <cmath>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>

// Structure pour stocker les données du modèle
struct Model {
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    unsigned int VAO, VBO, EBO;
};

// Variables globales pour la caméra
float cameraDistance = 100.0f;
float cameraAngleX = 0.0f;
float cameraAngleY = 0.0f;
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

    std::vector<float> temp_vertices;
    std::string line;
    
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            // Lire un vertex
            float x, y, z;
            iss >> x >> y >> z;
            temp_vertices.push_back(x);
            temp_vertices.push_back(y);
            temp_vertices.push_back(z);
        }
        else if (prefix == "f") {
            // Lire une face (triangle)
            unsigned int v1, v2, v3;
            iss >> v1 >> v2 >> v3;
            // OBJ utilise des indices à partir de 1, OpenGL à partir de 0
            model.indices.push_back(v1 - 1);
            model.indices.push_back(v2 - 1);
            model.indices.push_back(v3 - 1);
        }
    }

    model.vertices = temp_vertices;
    file.close();
    
    std::cout << "Modèle chargé: " << model.vertices.size() / 3 << " vertices, " 
              << model.indices.size() / 3 << " triangles" << std::endl;
    return true;
}

// Fonction pour créer une matrice de rotation
void rotateMatrix(float* mat, float angle, float x, float y, float z) {
    float c = cos(angle);
    float s = sin(angle);
    float norm = sqrt(x*x + y*y + z*z);
    x /= norm; y /= norm; z /= norm;
    
    mat[0] = x*x*(1-c)+c;   mat[4] = x*y*(1-c)-z*s; mat[8] = x*z*(1-c)+y*s;  mat[12] = 0;
    mat[1] = y*x*(1-c)+z*s; mat[5] = y*y*(1-c)+c;   mat[9] = y*z*(1-c)-x*s;  mat[13] = 0;
    mat[2] = x*z*(1-c)-y*s; mat[6] = y*z*(1-c)+x*s; mat[10] = z*z*(1-c)+c;   mat[14] = 0;
    mat[3] = 0;             mat[7] = 0;             mat[11] = 0;             mat[15] = 1;
}

// Callback pour le scroll de la souris (zoom)
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    cameraDistance -= (float)yoffset * 5.0f;
    if (cameraDistance < 10.0f) cameraDistance = 10.0f;
    if (cameraDistance > 500.0f) cameraDistance = 500.0f;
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
        
        cameraAngleY += (float)deltaX * 0.5f;
        cameraAngleX += (float)deltaY * 0.5f;
        
        if (cameraAngleX > 89.0f) cameraAngleX = 89.0f;
        if (cameraAngleX < -89.0f) cameraAngleX = -89.0f;
        
        lastMouseX = xpos;
        lastMouseY = ypos;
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
    GLFWwindow* window = glfwCreateWindow(1280, 720, "OBJ Viewer - Triangles", nullptr, nullptr);
    if (!window) {
        std::cerr << "Erreur: Impossible de créer la fenêtre" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);

    // Afficher les informations OpenGL
    std::cout << "Vendor: " << glGetString(GL_VENDOR) << std::endl;
    std::cout << "Renderer: " << glGetString(GL_RENDERER) << std::endl;
    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << std::endl;

    // Configuration OpenGL
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glEnable(GL_MULTISAMPLE);

    // Charger le modèle
    Model model;
    if (!loadOBJ(objPath, model)) {
        glfwTerminate();
        return -1;
    }

    // Boucle de rendu
    while (!glfwWindowShouldClose(window)) {
        // Gestion des événements
        glfwPollEvents();

        // Effacer l'écran
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Configuration de la vue
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);

        // Matrice de projection
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        float aspect = (float)width / (float)height;
        float fov = 45.0f * 3.14159f / 180.0f;
        float f = 1.0f / tan(fov / 2.0f);
        float nearPlane = 0.1f;
        float farPlane = 1000.0f;
        
        float projMatrix[16] = {
            f/aspect, 0, 0, 0,
            0, f, 0, 0,
            0, 0, (farPlane+nearPlane)/(nearPlane-farPlane), -1,
            0, 0, (2*farPlane*nearPlane)/(nearPlane-farPlane), 0
        };
        glLoadMatrixf(projMatrix);

        // Matrice de vue
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        
        // Translation de la caméra
        glTranslatef(0.0f, 0.0f, -cameraDistance);
        
        // Rotation de la caméra
        glRotatef(cameraAngleX, 1.0f, 0.0f, 0.0f);
        glRotatef(cameraAngleY, 0.0f, 1.0f, 0.0f);
        
        // Centrer le modèle
        glTranslatef(-2.7f, -36.4f, -800.0f);

        // Activer les tableaux de vertices
        glEnableClientState(GL_VERTEX_ARRAY);
        glVertexPointer(3, GL_FLOAT, 0, model.vertices.data());

        // Dessiner en mode solide avec couleur
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glColor3f(0.5f, 0.7f, 0.9f);
        glDrawElements(GL_TRIANGLES, model.indices.size(), GL_UNSIGNED_INT, model.indices.data());

        // Dessiner le wireframe par-dessus
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glColor3f(0.2f, 0.2f, 0.3f);
        glLineWidth(1.0f);
        glDrawElements(GL_TRIANGLES, model.indices.size(), GL_UNSIGNED_INT, model.indices.data());

        glDisableClientState(GL_VERTEX_ARRAY);
        
        // Rétablir le mode
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        // Échanger les buffers
        glfwSwapBuffers(window);
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
