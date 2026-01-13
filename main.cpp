#define cimg_use_jpeg
#define cimg_OS 1

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include "utils/points.h"
#include "utils/saving.h"
#include "utils/reader.h"
#include "cimg/CImg.h"

using namespace cimg_library;
using namespace std;

Point3D sphericalToXYZ(double rho, double phi, double theta) {
    double phi_rad = phi * M_PI / 180.0;
    double theta_rad = theta * M_PI / 180.0;
    
    double x = rho * sin(theta_rad) * cos(phi_rad);
    double y = rho * sin(theta_rad) * sin(phi_rad);
    double z = rho * cos(theta_rad);
    
    return Point3D(x, y, z);
}

void computeCameraRotation(double phi, double theta, double rotation[3][3]) {
    double phi_rad = phi * M_PI / 180.0;
    double theta_rad = theta * M_PI / 180.0;

    double forward[3];
    forward[0] = -sin(theta_rad) * cos(phi_rad);
    forward[1] = -sin(theta_rad) * sin(phi_rad);
    forward[2] = -cos(theta_rad);
    
    double temp[3] = {0, 0, 1};
    
    double right[3];
    right[0] = forward[1] * temp[2] - forward[2] * temp[1];
    right[1] = forward[2] * temp[0] - forward[0] * temp[2];
    right[2] = forward[0] * temp[1] - forward[1] * temp[0];
    
    double right_len = sqrt(right[0]*right[0] + right[1]*right[1] + right[2]*right[2]);
    right[0] /= right_len;
    right[1] /= right_len;
    right[2] /= right_len;
    
    double up[3];
    up[0] = right[1] * forward[2] - right[2] * forward[1];
    up[1] = right[2] * forward[0] - right[0] * forward[2];
    up[2] = right[0] * forward[1] - right[1] * forward[0];
    
    rotation[0][0] = right[0];
    rotation[0][1] = right[1];
    rotation[0][2] = right[2];
    
    rotation[1][0] = up[0];
    rotation[1][1] = up[1];
    rotation[1][2] = up[2];
    
    rotation[2][0] = forward[0];
    rotation[2][1] = forward[1];
    rotation[2][2] = forward[2];
}

Point3D worldToCamera(const Point3D& point, const Point3D& cameraPos, double rotation[3][3]) {
    Point3D translated;
    translated.x = point.x - cameraPos.x;
    translated.y = point.y - cameraPos.y;
    translated.z = point.z - cameraPos.z;
    
    Point3D result;
    result.x = rotation[0][0] * translated.x + rotation[0][1] * translated.y + rotation[0][2] * translated.z;
    result.y = rotation[1][0] * translated.x + rotation[1][1] * translated.y + rotation[1][2] * translated.z;
    result.z = rotation[2][0] * translated.x + rotation[2][1] * translated.y + rotation[2][2] * translated.z;

    return result;
}

Point2D perspectiveProjection(const Point3D& point, const Point2D& center, double fov = 500.0) {
    if (point.z <= 0) {
        return Point2D(0, 0);
    }
    
    double scale = fov / point.z;
    return Point2D(point.x * scale + center.x, point.y * scale + center.y);
}

vector<Edge> getEdgesForFace(vector<Point3D> face3D, vector<Point2D> face2D){
    vector<Edge> edges;

    for (size_t i = 0; i < face3D.size(); i++){
        int nexti = (i + 1) % face2D.size();
        edges.push_back(Edge(face3D[i], face3D[nexti], face2D[i], face2D[nexti]));        
    }
    
    return edges;
}


void rasterizeFace(vector<Edge> edges, CImg<unsigned char>& img, double* zbuff, const unsigned char color[3]) {
    int miny = 0;
    int maxy = img.height();

    vector<Edge> active_edges;
    for (int y = miny; y < maxy; y++)
    {
        for (const auto& edge : edges)
            if (ceil(edge.y_min) == y)
                active_edges.push_back(edge);
        
        if(!active_edges.empty()){
            std::sort(active_edges.begin(), active_edges.end(),
                [](Edge a, Edge b) {
                    return a.x_min < b.x_min;
                });

            for (size_t i = 0; i + 1 < active_edges.size(); i += 2) {
                int x_start = active_edges[i].m < 0 ? ceil(active_edges[i].x_max) :  ceil(active_edges[i].x_min);
                x_start = max(x_start, static_cast<int>(ceil(min(active_edges[i].first_screen.x, active_edges[i].second_screen.x))));
                int x_end = active_edges[i + 1].m  > 0 ? ceil(active_edges[i + 1].x_min) : ceil(active_edges[i + 1].x_max);
                x_end = min(x_end, static_cast<int>(ceil(max(active_edges[i + 1].first_screen.x, active_edges[i + 1].second_screen.x))));
                double z_start = active_edges[i].dz * (y - active_edges[i].y_min) + active_edges[i].z;
                double z_end = active_edges[i + 1].dz * (y - active_edges[i + 1].y_min) + active_edges[i + 1].z;
                double dz = (z_end - z_start) / (x_end - x_start);
                for (int x = x_start; x < x_end; x++){
                    if(x > 0 && x < img.width() && y > 0 && y < img.height()){
                        double z = (x - x_start) * dz + z_start;
                        int index = (y * img.width() + x);
                        if(z < zbuff[index]) {
                            img.draw_point(x, y, color);
                            zbuff[index] = z;
                        }
                    }
                }
            }

            active_edges.erase(
                std::remove_if(active_edges.begin(), active_edges.end(),
                    [y](Edge edge) {
                        return ceil(edge.y_max) <= y;
                    }),
                active_edges.end());
            
            for (auto& e : active_edges) {
                if(e.slope != INFINITY && e.slope != NAN) {
                    e.x_min += e.slope;
                    e.x_max -= e.slope;
                }
            }
        }
    }
}

void draw3DObject(Object3D obj, CImg<unsigned char>& img, double* zbuff, Point3D cameraPos, double rotation[3][3]){
    
    Point2D imgCenter =  { static_cast<double>(img.width() / 2), static_cast<double>(img.height() / 2) };

    vector<Point3D> cameraVertices;
    vector<Point3D> objectVertices = obj.get_vertices();
    for (const auto& vertex : objectVertices) {
        cameraVertices.push_back(worldToCamera(vertex, cameraPos, rotation));
    }

    vector<Point2D> projectedVertices;
    for (const auto& vertex : cameraVertices) {
        projectedVertices.push_back(perspectiveProjection(vertex, imgCenter));
    }
    
    for (const auto& f : obj.faces) {
        vector<Point3D> face3D;
        for (const auto& v : f.f)
            face3D.push_back(cameraVertices[v]);

        vector<Point2D> face2D;
        for (const auto& v : f.f)
            face2D.push_back(projectedVertices[v]);
        unsigned char color[3] = { (unsigned char)(f.r * 255.0f), (unsigned char)(f.g * 255.0f), (unsigned char)(f.b * 255.0f) };
        rasterizeFace(getEdgesForFace(face3D, face2D), img, zbuff, color);
    }

    /* for (const auto& edge : obj.get_edges()){
        if (cameraVertices[edge.first].z > 0 && cameraVertices[edge.second].z > 0)
        {
            auto p1 = projectedVertices[edge.first];
            auto p2 = projectedVertices[edge.second];
            int x1 = static_cast<int>(p1.x) + imgCenter.x;
            int y1 = static_cast<int>(p1.y) + imgCenter.y;
            int x2 = static_cast<int>(p2.x) + imgCenter.x;
            int y2 = static_cast<int>(p2.y) + imgCenter.y;
            
            img.draw_line(x1, y1, x2, y2, obj.color);
        }
    } */
}


int main() {
    
    double rho = 10.0;     
    double phi = 10.0;     
    double theta = 15.0;

    CImg<unsigned char> img(1000, 1000, 1, 3, 0);
    double* zbuff = new double[img.width() * img.height()];
    
    unsigned char white[] = {255, 255, 255};
    img.fill(0);
    
    vector<Object3D> objects = readOBJFile("../3d/file.obj");

    CImgDisplay display(img, "lab16");

    for (size_t i = 0; i < img.width() * img.height(); i++) zbuff[i] = numeric_limits<double>::max();
    img.fill(0);

    Point3D cameraPos = sphericalToXYZ(rho, phi, theta);
    double rotation[3][3];
    computeCameraRotation(phi, theta, rotation);
    
    for(const auto& obj : objects)
        draw3DObject(obj, img, zbuff, cameraPos, rotation); 

    display.display(img);
    
    bool updated = true;
    while (!display.is_closed()) {
        
        display.wait();
        
        if (display.key()) {
            
            switch (display.key()) {
                case cimg::keyARROWUP:
                    if (theta < 179) {
                        theta += 5;
                        updated = true;
                    }
                    break;
                case cimg::keyARROWDOWN:
                    if (theta > 1) {
                        theta -= 5;
                        updated = true;
                    }
                    break;
                case cimg::keyARROWLEFT:
                    phi -= 5;
                    if (phi < 0) phi += 360;
                    updated = true;
                    break;
                case cimg::keyARROWRIGHT:
                    phi += 5;
                    if (phi >= 360) phi -= 360;
                    updated = true;
                    break;
                case cimg::keyPAGEUP:
                    rho += 1;
                    if (rho > 20) rho = 20;
                    updated = true;
                    break;
                case cimg::keyPAGEDOWN:
                    rho -= 1;
                    if (rho < 2) rho = 2;
                    updated = true;
                    break;
                case cimg::keyW:
                    objects[0].pos.z += 0.1;
                    updated = true;
                    break;
                case cimg::keyA:
                    objects[0].pos.x -= 0.1;
                    updated = true;
                    break;
                case cimg::keyS:
                    objects[0].pos.z -= 0.1;
                    updated = true;
                    break;
                case cimg::keyD:
                    objects[0].pos.x += 0.1;
                    updated = true;
                    break;
            }
        }

        if(updated) {
            updated = false;

            for (size_t i = 0; i < img.width() * img.height(); i++) zbuff[i] = numeric_limits<double>::max();
            img.fill(0);

            Point3D cameraPos = sphericalToXYZ(rho, phi, theta);
            double rotation[3][3];
            computeCameraRotation(phi, theta, rotation);
            
            for(const auto& obj : objects)
                draw3DObject(obj, img, zbuff, cameraPos, rotation); 

            display.display(img);
        }
    }

    FileObj fileObj;
    fileObj.create("file.obj");
    for (const auto& obj : objects)
        fileObj.add(obj);
    fileObj.end();
    return 0;
}