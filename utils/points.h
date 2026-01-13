#ifndef POINTS_H
#define POINTS_H

#include <cmath>

struct Point3D {
    double x, y, z;
    Point3D(double x = 0, double y = 0, double z = 0) : x(x), y(y), z(z) {}

    Point3D operator-(const Point3D& other) const {
        return Point3D(x - other.x, y - other.y, z - other.z);
    }

    Point3D operator+(const Point3D& other) const {
        return Point3D(x + other.x, y + other.y, z + other.z);
    }
    
    double dot(const Point3D& other) const {
        return x * other.x + y * other.y + z * other.z;
    }
};

struct Point2D {
    double x, y;
    Point2D(double x = 0, double y = 0) : x(x), y(y) {}
};

struct Edge {
    Point3D first, second;
    Point2D first_screen, second_screen;
    double y_min;
    double y_max;
    double x_min;
    double x_max;
    double m; 
    double slope;
    double dz;
    double z;
    Edge(Point3D first, Point3D second, Point2D first_screen, Point2D second_screen) : first(first), second(second), first_screen(first_screen), second_screen(second_screen) 
    {
                
        y_min = std::min(first_screen.y, second_screen.y);
        y_max = std::max(first_screen.y, second_screen.y);
        x_min = std::min(first_screen.x, second_screen.x);
        x_max = std::max(first_screen.x, second_screen.x);       
        
        Point2D bottom = first_screen;
        Point2D top = second_screen;
        Point3D bottom3D = first;
        Point3D top3D = second;

        if(bottom.y < top.y){
            std::swap(bottom, top);
            std::swap(bottom3D, top3D);
        }

        double dy = bottom.y - top.y;

        z = top3D.z;
        dz = (bottom3D.z - top3D.z) / dy; 

        slope = (x_max - x_min) / (y_max - y_min);
        m = (second_screen.x - first_screen.x) * (second_screen.y - first_screen.y);
        if (m == INFINITY || m == NAN) m = 0;
    }
};

#endif