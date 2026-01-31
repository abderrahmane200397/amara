#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " tin.obj\n";
        return 1;
    }
    
    std::ifstream file(argv[1]);
    if (!file) {
        std::cerr << "Erreur: fichier introuvable\n";
        return 1;
    }
    
    std::vector<float> vx, vy, vz;
    std::vector<int> f1, f2, f3;
    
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
            f1.push_back(a - 1);
            f2.push_back(b - 1);
            f3.push_back(c - 1);
        }
    }
    file.close();
    
    // Exporter en format WKT (Well-Known Text) pour ArcGIS
    std::ofstream wkt("tin_polygons.csv");
    wkt << "FID,WKT,HEIGHT_AVG,HEIGHT_MIN,HEIGHT_MAX\n";
    
    for (size_t i = 0; i < f1.size(); i++) {
        float h1 = vy[f1[i]];
        float h2 = vy[f2[i]];
        float h3 = vy[f3[i]];
        float havg = (h1 + h2 + h3) / 3.0f;
        float hmin = std::min(h1, std::min(h2, h3));
        float hmax = std::max(h1, std::max(h2, h3));
        
        wkt << i << ",\"POLYGON((";
        wkt << vx[f1[i]] << " " << vz[f1[i]] << ",";
        wkt << vx[f2[i]] << " " << vz[f2[i]] << ",";
        wkt << vx[f3[i]] << " " << vz[f3[i]] << ",";
        wkt << vx[f1[i]] << " " << vz[f1[i]];
        wkt << "))\",";
        wkt << havg << "," << hmin << "," << hmax << "\n";
    }
    wkt.close();
    
    // Exporter les points
    std::ofstream pts("tin_points.csv");
    pts << "FID,X,Y,Z\n";
    for (size_t i = 0; i < vx.size(); i++) {
        pts << i << "," << vx[i] << "," << vz[i] << "," << vy[i] << "\n";
    }
    pts.close();
    
    std::cout << "\n=== CONVERSION POUR ARCGIS ===\n";
    std::cout << "Fichiers créés:\n";
    std::cout << "  - tin_polygons.csv (triangles)\n";
    std::cout << "  - tin_points.csv (points)\n\n";
    
    std::cout << "INSTRUCTIONS ARCGIS:\n";
    std::cout << "1. Ouvrir ArcGIS Pro ou ArcMap\n";
    std::cout << "2. Ajouter tin_polygons.csv\n";
    std::cout << "3. Clic droit > Display XY Data\n";
    std::cout << "   - Ou utiliser 'Add XY Data'\n";
    std::cout << "4. Exporter en Shapefile si besoin\n\n";
    
    std::cout << "ALTERNATIVE - Créer un TIN ArcGIS:\n";
    std::cout << "1. Charger tin_points.csv\n";
    std::cout << "2. Arc Toolbox > 3D Analyst Tools > Data Management > TIN\n";
    std::cout << "3. Create TIN (utiliser Z comme hauteur)\n\n";
    
    return 0;
}
