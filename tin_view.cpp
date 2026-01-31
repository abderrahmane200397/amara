#include <CGAL/Simple_cartesian.h>
#include <CGAL/Surface_mesh.h>
#include <CGAL/IO/polygon_mesh_io.h>
#include <CGAL/draw_surface_mesh.h>

typedef CGAL::Simple_cartesian<double> Kernel;
typedef Kernel::Point_3 Point;
typedef CGAL::Surface_mesh<Point> Mesh;

int main()
{
    Mesh mesh;

    if(!CGAL::IO::read_polygon_mesh("tin.off", mesh))
    {
        std::cerr << "Cannot read tin.off\n";
        return 1;
    }

    CGAL::draw(mesh, "TIN Viewer");

    return 0;
}

