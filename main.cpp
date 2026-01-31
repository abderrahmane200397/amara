#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <limits>

#include <GLFW/glfw3.h>
#include <GL/gl.h>
#include <GL/glu.h>

#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>

// ----------------- Controls -----------------
static int gW = 1280, gH = 720;
static bool gDragging = false;
static double gLastX = 0, gLastY = 0;
static float gYaw = 0.0f, gPitch = 0.0f;
static float gDist = 3.0f;

static void framebuffer_size_callback(GLFWwindow*, int w, int h) {
  gW = std::max(1, w);
  gH = std::max(1, h);
  glViewport(0, 0, gW, gH);
}

static void mouse_button_callback(GLFWwindow* win, int button, int action, int) {
  if (button == GLFW_MOUSE_BUTTON_LEFT) {
    if (action == GLFW_PRESS) {
      gDragging = true;
      glfwGetCursorPos(win, &gLastX, &gLastY);
    } else if (action == GLFW_RELEASE) {
      gDragging = false;
    }
  }
}

static void cursor_pos_callback(GLFWwindow* win, double x, double y) {
  if (!gDragging) return;
  double dx = x - gLastX;
  double dy = y - gLastY;
  gLastX = x; gLastY = y;

  gYaw   += (float)dx * 0.3f;
  gPitch += (float)dy * 0.3f;
  gPitch = std::clamp(gPitch, -89.0f, 89.0f);
}

static void scroll_callback(GLFWwindow*, double, double yoff) {
  gDist *= (yoff > 0) ? 0.9f : 1.1f;
  gDist = std::clamp(gDist, 0.2f, 50.0f);
}

// ----------------- Minimal vec3 -----------------
struct V3 { float x,y,z; };

static V3 sub(const V3& a, const V3& b){ return {a.x-b.x,a.y-b.y,a.z-b.z}; }
static V3 crossp(const V3& a, const V3& b){
  return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
static float len(const V3& v){ return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z); }
static V3 normed(const V3& v){
  float l = len(v);
  if (l < 1e-12f) return {0,0,0};
  return {v.x/l, v.y/l, v.z/l};
}

struct Tri {
  V3 a,b,c;
  V3 col; // 0..1
};

static void computeBounds(const std::vector<float>& verts, V3& center, float& radius) {
  float inf = std::numeric_limits<float>::infinity();
  V3 mn{ inf, inf, inf };
  V3 mx{ -inf, -inf, -inf };

  for (size_t i=0;i+2<verts.size();i+=3){
    V3 p{verts[i], verts[i+1], verts[i+2]};
    mn.x = std::min(mn.x, p.x); mn.y = std::min(mn.y, p.y); mn.z = std::min(mn.z, p.z);
    mx.x = std::max(mx.x, p.x); mx.y = std::max(mx.y, p.y); mx.z = std::max(mx.z, p.z);
  }
  center = {(mn.x+mx.x)*0.5f, (mn.y+mx.y)*0.5f, (mn.z+mx.z)*0.5f};
  V3 d{mx.x-center.x, mx.y-center.y, mx.z-center.z};
  radius = len(d);
  if (radius < 1e-6f) radius = 1.0f;
}

static std::vector<Tri> loadOBJ_tris(const std::string& path) {
  tinyobj::ObjReaderConfig cfg;
  cfg.triangulate = true; // important
  cfg.vertex_color = false;

  tinyobj::ObjReader reader;
  if (!reader.ParseFromFile(path, cfg)) {
    std::cerr << "OBJ load failed: " << reader.Error() << "\n";
    std::exit(1);
  }
  if (!reader.Warning().empty()) std::cerr << "OBJ warning: " << reader.Warning() << "\n";

  const auto& attrib = reader.GetAttrib();
  const auto& shapes = reader.GetShapes();

  std::cerr << "OBJ vertices: " << (attrib.vertices.size()/3) << "\n";
  std::cerr << "OBJ shapes  : " << shapes.size() << "\n";

  if (attrib.vertices.empty()) {
    std::cerr << "OBJ has no vertices.\n";
    std::exit(1);
  }

  V3 center; float radius;
  computeBounds(attrib.vertices, center, radius);

  auto getV = [&](int vi)->V3{
    return { (float)attrib.vertices[3*vi+0], (float)attrib.vertices[3*vi+1], (float)attrib.vertices[3*vi+2] };
  };
  auto normPos = [&](V3 p)->V3{
    return { (p.x-center.x)/radius, (p.y-center.y)/radius, (p.z-center.z)/radius };
  };

  std::vector<Tri> tris;
  tris.reserve(1000);

  size_t triCount = 0;
  for (const auto& sh : shapes) {
    size_t idxOff = 0;
    for (size_t f=0; f<sh.mesh.num_face_vertices.size(); f++) {
      int fv = sh.mesh.num_face_vertices[f];
      if (fv != 3) { idxOff += fv; continue; }

      auto i0 = sh.mesh.indices[idxOff+0];
      auto i1 = sh.mesh.indices[idxOff+1];
      auto i2 = sh.mesh.indices[idxOff+2];
      idxOff += 3;

      V3 A = getV(i0.vertex_index);
      V3 B = getV(i1.vertex_index);
      V3 C = getV(i2.vertex_index);

      V3 n = normed(crossp(sub(B,A), sub(C,A)));
      V3 col{ (n.x+1.f)*0.5f, (n.y+1.f)*0.5f, (n.z+1.f)*0.5f };

      tris.push_back({ normPos(A), normPos(B), normPos(C), col });
      triCount++;
    }
  }

  std::cerr << "Triangles loaded: " << triCount << "\n";
  if (triCount == 0) {
    std::cerr << "No triangle faces found. Your OBJ may have no 'f' lines.\n";
  }
  return tris;
}

int main(int argc, char** argv) {
  std::string objPath = "tin.obj";
  if (argc >= 2) objPath = argv[1];

  if (!glfwInit()) {
    std::cerr << "Failed to init GLFW\n";
    return 1;
  }

  // Request OpenGL 2.1 (compat, no shaders, no loaders)
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

  GLFWwindow* win = glfwCreateWindow(gW, gH, "TIN Viewer (OpenGL 2.1)", nullptr, nullptr);
  if (!win) {
    std::cerr << "Failed to create window/context\n";
    glfwTerminate();
    return 1;
  }

  glfwMakeContextCurrent(win);
  glfwSwapInterval(1);

  glfwSetFramebufferSizeCallback(win, framebuffer_size_callback);
  glfwSetMouseButtonCallback(win, mouse_button_callback);
  glfwSetCursorPosCallback(win, cursor_pos_callback);
  glfwSetScrollCallback(win, scroll_callback);

  std::cerr << "OpenGL Vendor  : " << glGetString(GL_VENDOR) << "\n";
  std::cerr << "OpenGL Renderer: " << glGetString(GL_RENDERER) << "\n";
  std::cerr << "OpenGL Version : " << glGetString(GL_VERSION) << "\n";

  glEnable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  // Force wireframe so you SEE the TIN even if colors are weird
  glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
  glLineWidth(1.0f);

  auto tris = loadOBJ_tris(objPath);

  while (!glfwWindowShouldClose(win)) {
    glfwPollEvents();

    glViewport(0, 0, gW, gH);
    glClearColor(0.95f, 0.95f, 0.95f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Projection
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)gW/(double)gH, 0.01, 100.0);

    // View
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -gDist);

    glRotatef(gPitch, 1.0f, 0.0f, 0.0f);
    glRotatef(gYaw,   0.0f, 1.0f, 0.0f);

    // Draw
    glBegin(GL_TRIANGLES);
    for (const auto& t : tris) {
      glColor3f(t.col.x, t.col.y, t.col.z);
      glVertex3f(t.a.x, t.a.y, t.a.z);
      glVertex3f(t.b.x, t.b.y, t.b.z);
      glVertex3f(t.c.x, t.c.y, t.c.z);
    }
    glEnd();

    glfwSwapBuffers(win);
  }

  glfwDestroyWindow(win);
  glfwTerminate();
  return 0;
}

