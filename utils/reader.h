#ifndef READER3D_H
#define READER3D_H

#include <string>
#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>

struct Material {
    std::string name;
    float r;
    float g;
    float b;
};

// Вспомогательная функция для удаления пробелов в начале и конце строки
std::string trim(const std::string& str) {
    auto start = str.begin();
    while (start != str.end() && std::isspace(*start)) {
        start++;
    }
    
    auto end = str.end();
    do {
        end--;
    } while (std::distance(start, end) > 0 && std::isspace(*end));
    
    return std::string(start, end + 1);
}

// Вспомогательная функция для разделения строки по указанному разделителю
std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    
    while (std::getline(ss, token, delimiter)) {
        token = trim(token);
        if (!token.empty()) {
            tokens.push_back(token);
        }
    }
    
    return tokens;
}

// Функция для парсинга значений вершины
Point3D parseVertex(const std::vector<std::string>& tokens) {
    Point3D vertex;
    
    if (tokens.size() >= 4) { // v x y z [w] - w необязательный параметр
        vertex.x = std::stod(tokens[1]);
        vertex.y = std::stod(tokens[2]);
        vertex.z = std::stod(tokens[3]);
    }
    
    return vertex;
}

// Функция для парсинга полигона (грани)
std::vector<int> parseFace(const std::vector<std::string>& tokens) {
    std::vector<int> faceIndices;
    
    for (size_t i = 1; i < tokens.size(); i++) {
        std::string vertexToken = tokens[i];
        
        std::vector<std::string> subTokens = split(vertexToken, '/');
        
        if (!subTokens.empty()) {
            int vertexIndex = std::stoi(subTokens[0]) - 1;
            faceIndices.push_back(vertexIndex);
        }
    }
    
    return faceIndices;
}

std::vector<Material> readMaterials(const std::string& filename){
    std::vector<Material> materials;
    materials.push_back({"Wood", 0.65f, 0.50f, 0.35f});
    materials.push_back({"Fabric", 0.40f, 0.45f, 0.60f});
    return materials;
}

// Основная функция для чтения .obj файла
std::vector<Object3D> readOBJFile(const std::string& filename) {
    std::vector<Object3D> objects;
    std::vector<Material> materials;
    std::ifstream file(filename);
    
    if (!file.is_open()) {
        std::cerr << "Не удалось открыть файл " << filename << "\n";
        return objects;
    }
    
    std::string line;
    Object3D currentObject;
    bool hasObject = false;
    Material currentMaterial = {"none", 1.0f, 1.0f, 1.0f};

    std::vector<Point3D> globalVertices;
    
    while (std::getline(file, line)) {
        line = trim(line);
        
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        std::vector<std::string> tokens = split(line, ' ');
        
        if (tokens.empty()) {
            continue;
        }
        
        std::string keyword = tokens[0];
        
        if (keyword == "o" || keyword == "g") {
            if (hasObject) {
                objects.push_back(currentObject);
            }

            currentObject = Object3D();
            hasObject = true;
            
            if (tokens.size() > 1) {
                currentObject.name = tokens[1];
            } else {
                currentObject.name = "unnamed";
            }
        }
        else if (keyword == "v") {
            Point3D vertex = parseVertex(tokens);
            globalVertices.push_back(vertex);
        }
        else if (keyword == "f") {
            if (!hasObject) {
                currentObject = Object3D();
                currentObject.name = "default";
                hasObject = true;
            }
            Face face;
            std::vector<int> f = parseFace(tokens);
            face.f = f;
            
            face.r = currentMaterial.r;
            face.g = currentMaterial.g;
            face.b = currentMaterial.b;

            if (!f.empty()) {
                currentObject.faces.push_back(face);
            }
        }
        else if (keyword == "mtllib"){
            materials = readMaterials(tokens[1]);
        }
        else if (keyword == "usemtl"){
            for (const auto& m : materials)
                if (m.name == tokens[1])
                    currentMaterial = m;
        }
    }
    
    if (hasObject) {
        objects.push_back(currentObject);
    }
    
    for (auto& obj : objects) {
        obj.vertices = globalVertices;
    }

    file.close();
    return objects;
}



#endif