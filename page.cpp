/**************************************************************
  page.cpp
  GeoTIFF DEM → Greedy TIN approximation (Garland & Heckbert style)

  - Start with 2 big triangles
  - Repeatedly insert the point with maximum height error
  - Export final mesh to OBJ

  Compile:
    g++ page.cpp -o tin -lgdal -std=c++17

  Run:
    ./tin mnt.tif output.obj

**************************************************************/

#include <gdal_priv.h>
#include <cpl_conv.h>

#include <iostream>
#include <vector>
#include <fstream>
#include <cmath>
#include <stdexcept>
#include <algorithm>

/**************************************************************
  Simple math structures
**************************************************************/
struct Vec2 {
    double x, y;
};

struct Vec3 {
    double x, y, z;
};

/**************************************************************
  Vertex = 3D point + original pixel position
**************************************************************/
struct Vertex {
    Vec3 p;
    int px, py;
};

/**************************************************************
  Triangle = indices into vertex array
**************************************************************/
struct Triangle {
    int a, b, c;
};

/**************************************************************
  Raster container (DEM)
**************************************************************/
struct Raster {
    int W = 0, H = 0;
    std::vector<float> z;
    double geoTransform[6] = {0};

    float noData = 0;
    bool hasNoData = false;
};

/**************************************************************
  Helper: index into raster array
**************************************************************/
int idx(int W, int x, int y) {
    return y * W + x;
}

/**************************************************************
  Convert pixel coordinate → world coordinate
**************************************************************/
Vec2 pixelToWorld(const Raster& r, int px, int py) {
    const auto& gt = r.geoTransform;

    double X = gt[0] + px * gt[1] + py * gt[2];
    double Y = gt[3] + px * gt[4] + py * gt[5];

    return {X, Y};
}

/**************************************************************
  Load GeoTIFF DEM using GDAL
**************************************************************/
Raster loadGeoTiff(const char* path) {
    GDALAllRegister();

    GDALDataset* ds = (GDALDataset*) GDALOpen(path, GA_ReadOnly);
    if (!ds)
        throw std::runtime_error("❌ Cannot open GeoTIFF file.");

    Raster r;
    r.W = ds->GetRasterXSize();
    r.H = ds->GetRasterYSize();
    ds->GetGeoTransform(r.geoTransform);

    GDALRasterBand* band = ds->GetRasterBand(1);

    int hasNoDataInt = 0;
    double nd = band->GetNoDataValue(&hasNoDataInt);
    r.hasNoData = (hasNoDataInt != 0);
    r.noData = (float) nd;

    r.z.resize((size_t)r.W * (size_t)r.H);

    band->RasterIO(
        GF_Read,
        0, 0, r.W, r.H,
        r.z.data(),
        r.W, r.H,
        GDT_Float32,
        0, 0
    );

    GDALClose(ds);

    std::cout << "✅ Loaded raster: " << r.W << " x " << r.H << "\n";
    return r;
}

/**************************************************************
  Create a vertex from raster pixel
**************************************************************/
Vertex makeVertexFromPixel(const Raster& r, int px, int py) {
    Vec2 XY = pixelToWorld(r, px, py);
    float zVal = r.z[idx(r.W, px, py)];

    return Vertex{
        Vec3{XY.x, XY.y, (double)zVal},
        px, py
    };
}

/**************************************************************
  Initialize mesh with 2 big triangles
**************************************************************/
void initMesh(const Raster& r,
              std::vector<Vertex>& V,
              std::vector<Triangle>& T) {

    V.clear();
    T.clear();

    // 4 corner points
    V.push_back(makeVertexFromPixel(r, 0, 0));           // 0
    V.push_back(makeVertexFromPixel(r, r.W - 1, 0));     // 1
    V.push_back(makeVertexFromPixel(r, r.W - 1, r.H - 1)); // 2
    V.push_back(makeVertexFromPixel(r, 0, r.H - 1));     // 3

    // 2 triangles covering the square
    T.push_back({0, 1, 2});
    T.push_back({0, 2, 3});

    std::cout << "✅ Initial mesh: 2 triangles\n";
}

/**************************************************************
  Barycentric coordinates for point inside triangle (XY)
**************************************************************/
struct Bary {
    double u, v, w;
};

Bary barycentricXY(const Vec3& A, const Vec3& B, const Vec3& C,
                   double x, double y) {

    double det =
        (B.y - C.y) * (A.x - C.x) +
        (C.x - B.x) * (A.y - C.y);

    if (std::abs(det) < 1e-15)
        return {-1, -1, -1};

    double u =
        ((B.y - C.y) * (x - C.x) +
         (C.x - B.x) * (y - C.y)) / det;

    double v =
        ((C.y - A.y) * (x - C.x) +
         (A.x - C.x) * (y - C.y)) / det;

    double w = 1.0 - u - v;

    return {u, v, w};
}

bool inside(const Bary& b) {
    return b.u >= 0 && b.v >= 0 && b.w >= 0;
}

double interpZ(const Vec3& A, const Vec3& B, const Vec3& C, const Bary& b) {
    return b.u * A.z + b.v * B.z + b.w * C.z;
}

/**************************************************************
  Find worst point inside one triangle
**************************************************************/
struct WorstPoint {
    double err = -1;
    int px = -1, py = -1;
};

WorstPoint findWorstPoint(const Raster& r,
                          const std::vector<Vertex>& V,
                          const Triangle& tri) {

    const Vec3& A = V[tri.a].p;
    const Vec3& B = V[tri.b].p;
    const Vec3& C = V[tri.c].p;

    // Bounding box in pixel coordinates
    int minx = std::min({V[tri.a].px, V[tri.b].px, V[tri.c].px});
    int maxx = std::max({V[tri.a].px, V[tri.b].px, V[tri.c].px});
    int miny = std::min({V[tri.a].py, V[tri.b].py, V[tri.c].py});
    int maxy = std::max({V[tri.a].py, V[tri.b].py, V[tri.c].py});

    WorstPoint best;

    for (int py = miny; py <= maxy; py++) {
        for (int px = minx; px <= maxx; px++) {

            float zTrue = r.z[idx(r.W, px, py)];
            if (r.hasNoData && zTrue == r.noData)
                continue;

            Vec2 XY = pixelToWorld(r, px, py);

            Bary b = barycentricXY(A, B, C, XY.x, XY.y);
            if (!inside(b))
                continue;

            double zApprox = interpZ(A, B, C, b);
            double e = std::abs(zTrue - zApprox);

            if (e > best.err) {
                best.err = e;
                best.px = px;
                best.py = py;
            }
        }
    }

    return best;
}

/**************************************************************
  Greedy refinement loop
**************************************************************/
void refineTIN(const Raster& r,
               std::vector<Vertex>& V,
               std::vector<Triangle>& T,
               int maxVertices,
               double threshold) {

    while ((int)V.size() < maxVertices) {

        int worstTri = -1;
        WorstPoint globalWorst;

        // Search worst triangle
        for (int i = 0; i < (int)T.size(); i++) {
            WorstPoint w = findWorstPoint(r, V, T[i]);

            if (w.err > globalWorst.err) {
                globalWorst = w;
                worstTri = i;
            }
        }

        std::cout << "Vertices: " << V.size()
                  << "  Triangles: " << T.size()
                  << "  Worst error: " << globalWorst.err << "\n";

        if (globalWorst.err < threshold)
            break;

        // Insert new vertex
        Vertex nv = makeVertexFromPixel(r, globalWorst.px, globalWorst.py);
        int newIndex = (int)V.size();
        V.push_back(nv);

        // Split triangle into 3
        Triangle old = T[worstTri];

        T[worstTri] = {old.a, old.b, newIndex};
        T.push_back({old.b, old.c, newIndex});
        T.push_back({old.c, old.a, newIndex});
    }
}

/**************************************************************
  Save mesh as OBJ for visualization
**************************************************************/
void saveOBJ(const char* filename,
             const std::vector<Vertex>& V,
             const std::vector<Triangle>& T) {

    std::ofstream out(filename);

    for (auto& v : V)
        out << "v " << v.p.x << " " << v.p.y << " " << v.p.z << "\n";

    for (auto& tri : T)
        out << "f "
            << tri.a + 1 << " "
            << tri.b + 1 << " "
            << tri.c + 1 << "\n";

    std::cout << "✅ OBJ saved: " << filename << "\n";
}

/**************************************************************
  MAIN
**************************************************************/
int main(int argc, char** argv) {

    try {
        const char* input  = (argc > 1) ? argv[1] : "TestMNT.tif";
        const char* output = (argc > 2) ? argv[2] : "tin.obj";

        Raster r = loadGeoTiff(input);

        std::vector<Vertex> V;
        std::vector<Triangle> T;

        initMesh(r, V, T);

        int maxVertices = 3000;      // Increase for more detail
        double threshold = 1.0;      // Stop when error < 1 meter

        refineTIN(r, V, T, maxVertices, threshold);

        saveOBJ(output, V, T);

        std::cout << "\n🎉 Finished! Open OBJ in MeshLab.\n";
    }
    catch (const std::exception& e) {
        std::cerr << "\n❌ ERROR: " << e.what() << "\n";
    }

    return 0;
}

