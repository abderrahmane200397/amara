#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>

struct Vertex {
    float x, y, z;
};

struct Triangle {
    int v1, v2, v3;
};

void exportSTL(const std::vector<Vertex>& vertices, const std::vector<Triangle>& triangles, const char* filename) {
    std::ofstream file(filename);
    file << "solid TIN\n";
    
    for (const auto& t : triangles) {
        const Vertex& a = vertices[t.v1 - 1];
        const Vertex& b = vertices[t.v2 - 1];
        const Vertex& c = vertices[t.v3 - 1];
        
        // Calculer la normale
        float nx = (b.y - a.y) * (c.z - a.z) - (b.z - a.z) * (c.y - a.y);
        float ny = (b.z - a.z) * (c.x - a.x) - (b.x - a.x) * (c.z - a.z);
        float nz = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        
        file << "  facet normal " << nx << " " << ny << " " << nz << "\n";
        file << "    outer loop\n";
        file << "      vertex " << a.x << " " << a.y << " " << a.z << "\n";
        file << "      vertex " << b.x << " " << b.y << " " << b.z << "\n";
        file << "      vertex " << c.x << " " << c.y << " " << c.z << "\n";
        file << "    endloop\n";
        file << "  endfacet\n";
    }
    
    file << "endsolid TIN\n";
    file.close();
    std::cout << "STL créé: " << filename << "\n";
}

void exportPLY(const std::vector<Vertex>& vertices, const std::vector<Triangle>& triangles, const char* filename) {
    std::ofstream file(filename);
    
    file << "ply\n";
    file << "format ascii 1.0\n";
    file << "element vertex " << vertices.size() << "\n";
    file << "property float x\n";
    file << "property float y\n";
    file << "property float z\n";
    file << "element face " << triangles.size() << "\n";
    file << "property list uchar int vertex_indices\n";
    file << "end_header\n";
    
    for (const auto& v : vertices) {
        file << v.x << " " << v.y << " " << v.z << "\n";
    }
    
    for (const auto& t : triangles) {
        file << "3 " << (t.v1 - 1) << " " << (t.v2 - 1) << " " << (t.v3 - 1) << "\n";
    }
    
    file.close();
    std::cout << "PLY créé: " << filename << "\n";
}

void exportCSV(const std::vector<Vertex>& vertices, const std::vector<Triangle>& triangles, const char* filename) {
    std::ofstream file(filename);
    
    file << "Triangle_ID,V1_X,V1_Y,V1_Z,V2_X,V2_Y,V2_Z,V3_X,V3_Y,V3_Z\n";
    
    for (size_t i = 0; i < triangles.size(); i++) {
        const auto& t = triangles[i];
        const Vertex& a = vertices[t.v1 - 1];
        const Vertex& b = vertices[t.v2 - 1];
        const Vertex& c = vertices[t.v3 - 1];
        
        file << i + 1 << ","
             << a.x << "," << a.y << "," << a.z << ","
             << b.x << "," << b.y << "," << b.z << ","
             << c.x << "," << c.y << "," << c.z << "\n";
    }
    
    file.close();
    std::cout << "CSV créé: " << filename << "\n";
}

void exportOFF(const std::vector<Vertex>& vertices, const std::vector<Triangle>& triangles, const char* filename) {
    std::ofstream file(filename);
    
    file << "OFF\n";
    file << vertices.size() << " " << triangles.size() << " 0\n";
    
    for (const auto& v : vertices) {
        file << v.x << " " << v.y << " " << v.z << "\n";
    }
    
    for (const auto& t : triangles) {
        file << "3 " << (t.v1 - 1) << " " << (t.v2 - 1) << " " << (t.v3 - 1) << "\n";
    }
    
    file.close();
    std::cout << "OFF créé: " << filename << "\n";
}

void exportGeoJSON(const std::vector<Vertex>& vertices, const std::vector<Triangle>& triangles, const char* filename) {
    std::ofstream file(filename);
    
    file << "{\n";
    file << "  \"type\": \"FeatureCollection\",\n";
    file << "  \"features\": [\n";
    
    for (size_t i = 0; i < triangles.size(); i++) {
        const auto& t = triangles[i];
        const Vertex& a = vertices[t.v1 - 1];
        const Vertex& b = vertices[t.v2 - 1];
        const Vertex& c = vertices[t.v3 - 1];
        
        file << "    {\n";
        file << "      \"type\": \"Feature\",\n";
        file << "      \"properties\": {\"id\": " << (i + 1) << "},\n";
        file << "      \"geometry\": {\n";
        file << "        \"type\": \"Polygon\",\n";
        file << "        \"coordinates\": [[\n";
        file << "          [" << a.x << ", " << a.z << ", " << a.y << "],\n";
        file << "          [" << b.x << ", " << b.z << ", " << b.y << "],\n";
        file << "          [" << c.x << ", " << c.z << ", " << c.y << "],\n";
        file << "          [" << a.x << ", " << a.z << ", " << a.y << "]\n";
        file << "        ]]\n";
        file << "      }\n";
        file << "    }";
        if (i < triangles.size() - 1) file << ",";
        file << "\n";
    }
    
    file << "  ]\n";
    file << "}\n";
    
    file.close();
    std::cout << "GeoJSON créé: " << filename << "\n";
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " input.obj\n";
        return 1;
    }
    
    std::ifstream file(argv[1]);
    if (!file) {
        std::cerr << "Erreur: fichier introuvable\n";
        return 1;
    }
    
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string type;
        iss >> type;
        
        if (type == "v") {
            Vertex v;
            iss >> v.x >> v.y >> v.z;
            vertices.push_back(v);
        } else if (type == "f") {
            Triangle t;
            iss >> t.v1 >> t.v2 >> t.v3;
            triangles.push_back(t);
        }
    }
    file.close();
    
    std::cout << "\n=== TIN CONVERTER ===\n";
    std::cout << "Vertices: " << vertices.size() << "\n";
    std::cout << "Triangles: " << triangles.size() << "\n\n";
    
    std::cout << "Conversion en cours...\n\n";
    
    exportSTL(vertices, triangles, "output.stl");
    exportPLY(vertices, triangles, "output.ply");
    exportCSV(vertices, triangles, "output.csv");
    exportOFF(vertices, triangles, "output.off");
    exportGeoJSON(vertices, triangles, "output.geojson");
    
    std::cout << "\nTerminé! Fichiers créés:\n";
    std::cout << "  - output.stl (3D printing)\n";
    std::cout << "  - output.ply (MeshLab, CloudCompare)\n";
    std::cout << "  - output.csv (Excel, tableur)\n";
    std::cout << "  - output.off (Geomview)\n";
    std::cout << "  - output.geojson (SIG, cartographie)\n";
    
    return 0;
}
