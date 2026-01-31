#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

struct Vec3 {
    double x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(double X, double Y, double Z) : x(X), y(Y), z(Z) {}
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
};

static Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

static double norm(const Vec3& v) {
    return std::sqrt(v.x*v.x + v.y*v.y + v.z*v.z);
}

static Vec3 normalize(const Vec3& v) {
    double n = norm(v);
    if (n < 1e-12) return {0, 0, 0};
    return {v.x / n, v.y / n, v.z / n};
}

// OBJ "f" peut être: "i", "i/j", "i//k", "i/j/k"
static int parseObjIndex(const std::string& token) {
    // on prend ce qu'il y a avant le premier '/'
    size_t slash = token.find('/');
    std::string head = (slash == std::string::npos) ? token : token.substr(0, slash);
    int idx = std::stoi(head);
    return idx; // OBJ est 1-based
}

struct Face {
    int a, b, c; // 0-based
};

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: obj_to_ply_colored input.obj output.ply\n";
        return 1;
    }

    std::string inPath = argv[1];
    std::string outPath = argv[2];

    std::ifstream in(inPath);
    if (!in) {
        std::cerr << "Cannot open: " << inPath << "\n";
        return 1;
    }

    std::vector<Vec3> V;
    std::vector<Face> F;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;

        std::istringstream ss(line);
        std::string tag;
        ss >> tag;

        if (tag == "v") {
            double x, y, z;
            ss >> x >> y >> z;
            V.emplace_back(x, y, z);
        } else if (tag == "f") {
            std::string t1, t2, t3;
            ss >> t1 >> t2 >> t3;
            if (t3.empty()) continue; // pas un triangle

            int i1 = parseObjIndex(t1);
            int i2 = parseObjIndex(t2);
            int i3 = parseObjIndex(t3);

            // Convertir en 0-based (et gérer indices négatifs OBJ)
            auto fixIndex = [&](int idx)->int{
                if (idx > 0) return idx - 1;
                // idx négatif = relatif à la fin
                return (int)V.size() + idx;
            };

            Face f{fixIndex(i1), fixIndex(i2), fixIndex(i3)};
            // sécurité
            if (f.a >= 0 && f.b >= 0 && f.c >= 0 &&
                f.a < (int)V.size() && f.b < (int)V.size() && f.c < (int)V.size()) {
                F.push_back(f);
            }
        }
    }

    if (V.empty() || F.empty()) {
        std::cerr << "No vertices or faces found. (Need v and triangular f)\n";
        return 1;
    }

    // Calcul couleur par face (normale)
    struct RGB { unsigned char r,g,b; };
    std::vector<RGB> faceColor;
    faceColor.reserve(F.size());

    for (const auto& f : F) {
        const Vec3& A = V[f.a];
        const Vec3& B = V[f.b];
        const Vec3& C = V[f.c];

        Vec3 n = normalize(cross(B - A, C - A));

        auto toByte = [](double v)->unsigned char {
            // v dans [0..1]
            v = std::clamp(v, 0.0, 1.0);
            return (unsigned char)std::lround(v * 255.0);
        };

        double r = (n.x + 1.0) * 0.5;
        double g = (n.y + 1.0) * 0.5;
        double b = (n.z + 1.0) * 0.5;

        faceColor.push_back({toByte(r), toByte(g), toByte(b)});
    }

    // Ecrire PLY ASCII avec couleurs par face
    std::ofstream out(outPath);
    if (!out) {
        std::cerr << "Cannot write: " << outPath << "\n";
        return 1;
    }

    out << "ply\nformat ascii 1.0\n";
    out << "element vertex " << V.size() << "\n";
    out << "property float x\nproperty float y\nproperty float z\n";
    out << "element face " << F.size() << "\n";
    out << "property list uchar int vertex_indices\n";
    out << "property uchar red\nproperty uchar green\nproperty uchar blue\n";
    out << "end_header\n";

    for (const auto& v : V) {
        out << (float)v.x << " " << (float)v.y << " " << (float)v.z << "\n";
    }

    for (size_t i = 0; i < F.size(); ++i) {
        const auto& f = F[i];
        const auto& c = faceColor[i];
        out << "3 " << f.a << " " << f.b << " " << f.c
            << " " << (int)c.r << " " << (int)c.g << " " << (int)c.b << "\n";
    }

    std::cout << "Wrote colored PLY: " << outPath << "\n";
    std::cout << "Open it in MeshLab to see triangles colored by normal.\n";
    return 0;
}

