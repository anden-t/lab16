#ifndef SAVING3D_H
#define SAVING3D_H

#include <string>
#include <iostream>
#include <vector>
#include <fstream>

struct Face {
    std::vector<int> f;
    float r;
    float g;
    float b;
};

struct Object3D {
    Point3D pos;
    std::string name;
    std::vector<Point3D> vertices;
    std::vector<Face> faces;
    unsigned char color[3];

    std::vector<Point3D> get_vertices(){
        std::vector<Point3D> points;
        for(const auto& p : vertices){
            points.push_back(p + pos);
        }
        return points;
    }

    std::vector<std::pair<int, int>> get_edges(){
        
        std::vector<std::pair<int, int>> edges;

        for(const auto& f : faces){
            for (size_t i = 0; i < f.f.size() - 1; i++)
                edges.push_back({f.f[i], f.f[i + 1]});
            
            if(f.f.size() > 2)
                edges.push_back({f.f[f.f.size() - 1], f.f[0]});
        }
               
        
        for (auto& edge : edges) {
            if (edge.first > edge.second) {
                std::swap(edge.first, edge.second);
            }
        }

        std::sort(edges.begin(), edges.end());
        edges.erase(unique(edges.begin(), edges.end()), edges.end());

        return edges;
    }
    


};

class FileObj {
private:
    std::string filename;
    std::ofstream stream;
    int offset = 0;
public:
    FileObj() {

    }

    void create(std::string fn) {
        filename = fn;
        stream = std::ofstream(fn);
    }

    void add(Object3D obj) {
        stream << "o " << obj.name << "\n";

        for (const auto& vertex : obj.vertices)
            stream << "v " << vertex.x << " " << vertex.y << " " << vertex.z << "\n";  
        
        for (const auto& face : obj.faces){
            stream << "f";
            for (const auto& f : face.f)
                stream << " " << offset + f + 1;
            stream << "\n";
        }

        offset += obj.vertices.size();
    }

    void end() {
        stream.close();
    }

};

#endif