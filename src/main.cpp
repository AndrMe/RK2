#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <numbers>
#include <cstring>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include <cstdint>
#include <cstddef>

#include "raylib.h"

namespace myApp {
    class Color{
    public:
        uint8_t r = 0;
        uint8_t g = 0;
        uint8_t b = 0;
        uint8_t a = 255;

        Color() = default;
        Color(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255) : r{red}, g{green}, b{blue}, a{alpha} {
        }
    };
    class Vector3 {
    public:
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        Vector3() = default;
        Vector3(float vx, float vy, float vz) : x(vx), y(vy), z(vz) {
        }

        Vector3 operator+(const Vector3& other) const {
            return Vector3(x + other.x, y + other.y, z + other.z);
        }

        Vector3 operator-(const Vector3& other) const {
            return Vector3(x - other.x, y - other.y, z - other.z);
        }

        float dot(const Vector3& other) const {
            return x * other.x + y * other.y + z * other.z;
        }

        Vector3 cross(const Vector3& other) const {
            return Vector3{y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x};
        }
    };

    Vector3 norm2d(const Vector3& p1, const Vector3& p2) {
        return Vector3{-(p2.y - p1.y), p2.x - p1.x, 0.0f};
    }

    bool isInner(const Vector3& n12, const Vector3& n23, const Vector3& n31, const Vector3& p1, const Vector3& p2, const Vector3& p3, const Vector3& point) {
        float d1 = n12.dot(point - p1);
        float d2 = n23.dot(point - p2);
        float d3 = n31.dot(point - p3);
        return (d1 >= 0.0f && d2 >= 0.0f && d3 >= 0.0f) || (d1 <= 0.0f && d2 <= 0.0f && d3 <= 0.0f);
    }

    float getZ(const Vector3& p1, const Vector3& p2, const Vector3& p3, float x, float y) {
        Vector3 n = (p2 - p1).cross(p3 - p1);
        float d = -n.dot(p1);
        if (std::abs(n.z) < 1e-12f) {
            return std::numeric_limits<float>::infinity();
        }
        return -(n.x * x + n.y * y + d) / n.z;
    }

    std::pair<Vector3, Vector3> interpolate(const Vector3& p1, const Vector3& p2, const Vector3& p3, const Vector3& w1, const Vector3& w2, const Vector3& w3, const Vector3& n1, const Vector3& n2, const Vector3& n3, float invW1, float invW2, float invW3, const Vector3& point) {
        Vector3 ab = p2 - p1;
        Vector3 ac = p3 - p1;
        Vector3 ap = point - p1;

        float abab = ab.x * ab.x + ab.y * ab.y;
        float acac = ac.x * ac.x + ac.y * ac.y;
        float abac = ab.x * ac.x + ab.y * ac.y;
        float apab = ap.x * ab.x + ap.y * ab.y;
        float apac = ap.x * ac.x + ap.y * ac.y;
        float den = abab * acac - abac * abac;
        if (std::abs(den) < 1e-12f) {
            return {w1, Vector3{0.0f, 0.0f, 0.0f}};
        }

        float u = (apab * acac - apac * abac) / den;
        float v = (apac * abab - apab * abac) / den;

        float correctedSum = (1.0f - u - v) * invW1 + u * invW2 + v * invW3;
        if (std::abs(correctedSum) < 1e-12f) {
            return {w1, Vector3{0.0f, 0.0f, 0.0f}};
        }
        u = u * invW2 / correctedSum;
        v = v * invW3 / correctedSum;

        Vector3 position{w1.x + (w2.x - w1.x) * u + (w3.x - w1.x) * v, w1.y + (w2.y - w1.y) * u + (w3.y - w1.y) * v, w1.z + (w2.z - w1.z) * u + (w3.z - w1.z) * v};
        Vector3 normal{n1.x + (n2.x - n1.x) * u + (n3.x - n1.x) * v, n1.y + (n2.y - n1.y) * u + (n3.y - n1.y) * v, n1.z + (n2.z - n1.z) * u + (n3.z - n1.z) * v};
        float length = std::sqrt(normal.dot(normal));
        if (length > 1e-12f) {
            normal = Vector3{normal.x / length, normal.y / length, normal.z / length};
        }
        return {position, normal};
    }

    class Mat4 {
    public:
        std::array<std::array<float, 4>, 4> m{{
            {1.0f, 0.0f, 0.0f, 0.0f},
            {0.0f, 1.0f, 0.0f, 0.0f},
            {0.0f, 0.0f, 1.0f, 0.0f},
            {0.0f, 0.0f, 0.0f, 1.0f}
        }};

        Mat4() = default;
        Mat4(const std::array<std::array<float, 4>, 4>& values) : m(values) {
        }

        Mat4 operator*(const Mat4& other) const {
            Mat4 result;
            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < 4; ++j) {
                    float sum = 0.0f;
                    for (int k = 0; k < 4; ++k) {
                        sum += m[i][k] * other.m[k][j];
                    }
                    result.m[i][j] = sum;
                }
            }
            return result;
        }

        Vector3 operator*(const Vector3& v) const {
            float x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3];
            float y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3];
            float z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3];
            float w = m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3];

            if (w != 0.0f && w != 1.0f) {
                return Vector3{x / w, y / w, z / w};
            }
            return Vector3{x, y, z};
        }
    };

    Mat4 rot(Vector3 axis, float angle) {
        float length = std::sqrt(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
        float x = axis.x / length;
        float y = axis.y / length;
        float z = axis.z / length;

        float a = angle * std::numbers::pi_v<float> / 180.0f;
        float c = std::cos(a);
        float s = std::sin(a);
        float t = 1.0f - c;

        return Mat4{{{
            {c + x * x * t, x * y * t - z * s, x * z * t + y * s, 0.0f},
            {x * y * t + z * s, c + y * y * t, y * z * t - x * s, 0.0f},
            {x * z * t - y * s, y * z * t + x * s, c + z * z * t, 0.0f},
            {0.0f, 0.0f, 0.0f, 1.0f}
        }}};
    }

    Mat4 translate(float x, float y, float z) {
        return Mat4{{{
            {1.0f, 0.0f, 0.0f, x},
            {0.0f, 1.0f, 0.0f, y},
            {0.0f, 0.0f, 1.0f, z},
            {0.0f, 0.0f, 0.0f, 1.0f}
        }}};
    }

    Mat4 scale(float x, float y, float z) {
        return Mat4{{{
            {x, 0.0f, 0.0f, 0.0f},
            {0.0f, y, 0.0f, 0.0f},
            {0.0f, 0.0f, z, 0.0f},
            {0.0f, 0.0f, 0.0f, 1.0f}
        }}};
    }

    class Face {
    public:
        std::array<Vector3, 3> vertices;
        std::array<Vector3, 3> normals;
        Color colour;

        Face(const std::array<Vector3, 3>& vertexArray,
             const std::array<Vector3, 3>& normalArray,
             Color color) : vertices(vertexArray), normals(normalArray), colour{color} {
        }
        std::array<Vector3, 3> transform(const Mat4& m) const {
            std::array<Vector3, 3> newVertices = vertices;
            for (auto& vert : newVertices) {
                vert = m * vert;
            }
            return newVertices;
        }
    };

    void fixWinding(std::vector<Face>& faces) {
        float volume = 0.0f;
        for (auto& face : faces) {
            volume += face.vertices[0].dot(face.vertices[1].cross(face.vertices[2]));
        }
        if (volume < 0.0f) {
            for (auto& face : faces) {
                std::swap(face.vertices[1], face.vertices[2]);
                std::swap(face.normals[1], face.normals[2]);
            }
        }
    }

    struct ObjGroup {
        std::string name;
        std::vector<Face> faces;
    };

    std::vector<ObjGroup> loadObjGroups(const std::string& filename) {
        std::vector<Vector3> vertices;
        std::vector<Vector3> normals;
        std::vector<Face> faces;
        std::vector<char> faceHasNormals;
        std::vector<ObjGroup> groups;
        std::string groupName;
        std::size_t groupStart = 0;

        auto resolveIndex = [](int index, std::size_t count) {
            return index > 0 ? index - 1 : static_cast<int>(count) + index;
        };

        Color currentColor{150, 250, 155, 255};
        std::map<std::string, Color> materials;

        std::ifstream in(filename);
        std::string line;
        while (std::getline(in, line)) {
            std::stringstream ss(line);
            std::string prefix;
            if (!(ss >> prefix)) {
                continue;
            }
            if (prefix == "o") {
                std::string name;
                ss >> name;
                if (faces.size() > groupStart) {
                    groups.push_back(ObjGroup{groupName, std::vector<Face>(faces.begin() + static_cast<std::ptrdiff_t>(groupStart), faces.end())});
                    groupStart = faces.size();
                }
                groupName = name;
            } else if (prefix == "v") {
                float x = 0.0f;
                float y = 0.0f;
                float z = 0.0f;
                ss >> x >> y >> z;
                vertices.push_back(Vector3{x, y, z});
            } else if (prefix == "vn") {
                float x = 0.0f;
                float y = 0.0f;
                float z = 0.0f;
                ss >> x >> y >> z;
                normals.push_back(Vector3{x, y, z});
            } else if (prefix == "mtllib") {
                std::string mtlName;
                ss >> mtlName;
                std::string mtlPath = mtlName;
                std::size_t slash = filename.find_last_of("/\\");
                if (slash != std::string::npos) {
                    std::string dir = filename.substr(0, slash + 1);
                    if (mtlPath.rfind("./", 0) == 0) {
                        mtlPath = dir + mtlPath.substr(2);
                    } else if (mtlPath[0] != '/' && !(mtlPath.size() > 1 && mtlPath[1] == ':')) {
                        mtlPath = dir + mtlPath;
                    }
                } else if (mtlPath.rfind("./", 0) == 0) {
                    mtlPath = mtlPath.substr(2);
                }

                std::ifstream mtlIn(mtlPath);
                std::string mtlLine;
                std::string currentMaterial;
                while (std::getline(mtlIn, mtlLine)) {
                    std::stringstream mss(mtlLine);
                    std::string mprefix;
                    if (!(mss >> mprefix)) {
                        continue;
                    }
                    if (mprefix == "newmtl") {
                        mss >> currentMaterial;
                        materials[currentMaterial] = Color{150, 250, 155, 255};
                    } else if (mprefix == "Kd" && !currentMaterial.empty()) {
                        float r = 0.0f;
                        float g = 0.0f;
                        float b = 0.0f;
                        mss >> r >> g >> b;
                        auto channel = [](float value) {
                            return static_cast<uint8_t>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f));
                        };
                        materials[currentMaterial] = Color{channel(r), channel(g), channel(b), 255};
                    }
                }
            } else if (prefix == "usemtl") {
                std::string material;
                ss >> material;
                auto materialIt = materials.find(material);
                if (materialIt != materials.end()) {
                    currentColor = materialIt->second;
                } else if (material == "yellow") {
                    currentColor = Color{255, 255, 0, 255};
                } else if (material == "red") {
                    currentColor = Color{220, 30, 30, 255};
                } else if (material == "black") {
                    currentColor = Color{0, 0, 0, 255};
                } else if (material == "white") {
                    currentColor = Color{255, 255, 255, 255};
                } else if (material == "dkgrey") {
                    currentColor = Color{64, 64, 64, 255};
                } else if (material == "glass") {
                    currentColor = Color{140, 190, 215, 255};
                }
            } else if (prefix == "f") {
                std::vector<int> idx;
                std::vector<int> nidx;
                std::string token;
                while (ss >> token) {
                    std::stringstream tokenStream(token);
                    std::string vertexPart;
                    std::getline(tokenStream, vertexPart, '/');
                    int vertexIndex = resolveIndex(std::stoi(vertexPart), vertices.size());
                    idx.push_back(vertexIndex);

                    std::string texturePart;
                    std::string normalPart;
                    int normalIndex = -1;
                    if (std::getline(tokenStream, texturePart, '/') && std::getline(tokenStream, normalPart, '/') && !normalPart.empty()) {
                        normalIndex = resolveIndex(std::stoi(normalPart), normals.size());
                    } else if (normals.size() == vertices.size()) {
                        normalIndex = vertexIndex;
                    }
                    nidx.push_back(normalIndex);
                }

                for (std::size_t i = 1; i + 1 < idx.size(); ++i) {
                    int tri[3] = {idx[0], idx[i], idx[i + 1]};
                    bool valid = true;
                    for (int id : tri) {
                        if (id < 0 || static_cast<std::size_t>(id) >= vertices.size()) {
                            valid = false;
                        }
                    }
                    if (!valid) {
                        continue;
                    }

                    std::array<Vector3, 3> triVertices{vertices[tri[0]], vertices[tri[1]], vertices[tri[2]]};
                    std::array<Vector3, 3> triNormals{};
                    bool hasNormals = nidx[0] >= 0 && nidx[i] >= 0 && nidx[i + 1] >= 0;
                    if (hasNormals) {
                        int triNormalsIdx[3] = {nidx[0], nidx[i], nidx[i + 1]};
                        for (int j = 0; j < 3; ++j) {
                            if (static_cast<std::size_t>(triNormalsIdx[j]) >= normals.size()) {
                                hasNormals = false;
                            }
                        }
                        if (hasNormals) {
                            triNormals = {normals[triNormalsIdx[0]], normals[triNormalsIdx[1]], normals[triNormalsIdx[2]]};
                        }
                    }
                    faces.push_back(Face(triVertices, triNormals, currentColor));
                    faceHasNormals.push_back(hasNormals ? 1 : 0);
                }
            }
        }

        std::map<std::tuple<float, float, float>, Vector3> smoothNormals;
        for (const auto& face : faces) {
            Vector3 faceNormal = (face.vertices[1] - face.vertices[0]).cross(face.vertices[2] - face.vertices[0]);
            for (const auto& vert : face.vertices) {
                auto key = std::tuple<float, float, float>{vert.x, vert.y, vert.z};
                smoothNormals[key] = smoothNormals[key] + faceNormal;
            }
        }
        for (auto& entry : smoothNormals) {
            float length = std::sqrt(entry.second.dot(entry.second));
            if (length > 1e-12f) {
                entry.second = Vector3{entry.second.x / length, entry.second.y / length, entry.second.z / length};
            }
        }
        for (std::size_t i = 0; i < faces.size(); ++i) {
            if (faceHasNormals[i]) {
                continue;
            }
            for (int j = 0; j < 3; ++j) {
                auto key = std::tuple<float, float, float>{faces[i].vertices[j].x, faces[i].vertices[j].y, faces[i].vertices[j].z};
                auto it = smoothNormals.find(key);
                if (it != smoothNormals.end()) {
                    faces[i].normals[j] = it->second;
                }
            }
        }

        if (faces.size() > groupStart) {
            groups.push_back(ObjGroup{groupName, std::vector<Face>(faces.begin() + static_cast<std::ptrdiff_t>(groupStart), faces.end())});
        }
        return groups;
    }

    // Одна фигура из всего файла: порядок вершин выправляется по знаку объёма, как для замкнутой модели.
    std::vector<Face> loadObj(const std::string& filename) {
        std::vector<Face> faces;
        for (auto& group : loadObjGroups(filename)) {
            faces.insert(faces.end(), group.faces.begin(), group.faces.end());
        }
        fixWinding(faces);
        return faces;
    }

    std::vector<Face> fitAndPlace(const std::vector<Face>& faces, float targetSize, const Vector3& center) {
        if (faces.empty()) {
            return faces;
        }

        Vector3 mins = faces[0].vertices[0];
        Vector3 maxs = mins;
        for (const auto& face : faces) {
            for (const auto& vert : face.vertices) {
                mins.x = std::min(mins.x, vert.x);
                mins.y = std::min(mins.y, vert.y);
                mins.z = std::min(mins.z, vert.z);
                maxs.x = std::max(maxs.x, vert.x);
                maxs.y = std::max(maxs.y, vert.y);
                maxs.z = std::max(maxs.z, vert.z);
            }
        }

        Vector3 mid{(mins.x + maxs.x) / 2.0f, (mins.y + maxs.y) / 2.0f, (mins.z + maxs.z) / 2.0f};
        float maxSize = std::max({maxs.x - mins.x, maxs.y - mins.y, maxs.z - mins.z});
        if (maxSize < 1e-6f) {
            return faces;
        }
        float factor = targetSize / maxSize;

        std::vector<Face> result;
        for (const auto& face : faces) {
            Face newFace = face;
            for (auto& vert : newFace.vertices) {
                vert = Vector3{(vert.x - mid.x) * factor + center.x, (vert.y - mid.y) * factor + center.y, (vert.z - mid.z) * factor + center.z};
            }
            result.push_back(newFace);
        }
        return result;
    }

    struct FigureBounds {
        Vector3 min{};
        Vector3 max{};
        Vector3 center{};
        float radius = 0.0f;
    };

    bool rayHitsSphere(const Vector3& origin, const Vector3& direction, const Vector3& center, float radius, float maxDistance) {
        Vector3 oc = origin - center;
        float b = oc.dot(direction);
        float thc2 = radius * radius - (oc.dot(oc) - b * b);
        if (thc2 < 0.0f) {
            return false;
        }
        float thc = std::sqrt(thc2);
        return -b + thc >= 0.0f && -b - thc <= maxDistance;
    }

    bool rayHitsAabb(const Vector3& origin, const Vector3& direction, const Vector3& min, const Vector3& max, float maxDistance) {
        std::array<float, 3> originV{origin.x, origin.y, origin.z};
        std::array<float, 3> directionV{direction.x, direction.y, direction.z};
        std::array<float, 3> minV{min.x, min.y, min.z};
        std::array<float, 3> maxV{max.x, max.y, max.z};
        float tmin = 0.0f;
        float tmax = maxDistance;
        for (int i = 0; i < 3; ++i) {
            if (std::abs(directionV[i]) < 1e-12f) {
                if (originV[i] < minV[i] || originV[i] > maxV[i]) {
                    return false;
                }
            } else {
                float inv = 1.0f / directionV[i];
                float t1 = (minV[i] - originV[i]) * inv;
                float t2 = (maxV[i] - originV[i]) * inv;
                if (t1 > t2) {
                    std::swap(t1, t2);
                }
                tmin = std::max(tmin, t1);
                tmax = std::min(tmax, t2);
                if (tmin > tmax) {
                    return false;
                }
            }
        }
        return true;
    }

    bool raycastShadow(const Vector3& origin, const Vector3& lightPos, const std::vector<std::vector<Face>>& worldFigures, const std::vector<FigureBounds>& figureBounds, int selfFigureIndex) {
        Vector3 direction = lightPos - origin;
        float maxDistance = std::sqrt(direction.dot(direction));
        if (maxDistance < 1e-12f) {
            return false;
        }
        direction = Vector3{direction.x / maxDistance, direction.y / maxDistance, direction.z / maxDistance};

        for (std::size_t figureIndex = 0; figureIndex < worldFigures.size(); ++figureIndex) {
            if (static_cast<int>(figureIndex) == selfFigureIndex) {
                continue;
            }
            const auto& bounds = figureBounds[figureIndex];
            if (!rayHitsSphere(origin, direction, bounds.center, bounds.radius, maxDistance)) {
                continue;
            }
            if (!rayHitsAabb(origin, direction, bounds.min, bounds.max, maxDistance)) {
                continue;
            }
            for (const auto& face : worldFigures[figureIndex]) {
                Vector3 edge1 = face.vertices[1] - face.vertices[0];
                Vector3 edge2 = face.vertices[2] - face.vertices[0];
                Vector3 pvec = direction.cross(edge2);
                float det = edge1.dot(pvec);
                if (std::abs(det) < 1e-12f) {
                    continue;
                }
                float invDet = 1.0f / det;
                Vector3 tvec = origin - face.vertices[0];
                float u = tvec.dot(pvec) * invDet;
                if (u < 0.0f || u > 1.0f) {
                    continue;
                }
                Vector3 qvec = tvec.cross(edge1);
                float v = direction.dot(qvec) * invDet;
                if (v < 0.0f || u + v > 1.0f) {
                    continue;
                }
                float t = edge2.dot(qvec) * invDet;
                if (t > 0.1f && t < maxDistance) {
                    return true;
                }
            }
        }
        return false;
    }

    class Figure{
    public:
        Vector3 position{};
        float angleX = 0.0f;
        float angleY = 0.0f;
        float angleZ = 0.0f;

        Figure() = default;
        Figure(const std::vector<Face>& figureFaces) : faces(figureFaces) {
        }

        std::vector<Face> worldFaces() const { //transforms to world space
            Mat4 rotation = rot({0.0f, 0.0f, 1.0f}, angleZ) * rot({0.0f, 1.0f, 0.0f}, angleY) * rot({1.0f, 0.0f, 0.0f}, angleX);
            Mat4 model = translate(position.x, position.y, position.z) * rotation;

            std::vector<Face> result;
            for (const auto& face : faces) {
                Face newFace = face;
                newFace.vertices = face.transform(model);
                for (auto& normal : newFace.normals) {
                    normal = rotation * normal;
                }
                result.push_back(newFace);
            }
            return result;
        }
    private:
        std::vector<Face> faces;
    };

    class Camera {
    public:
        Vector3 position{};
        float angleX = 0.0f;
        float angleY = 0.0f;
        float angleZ = 0.0f;
        float fov = 60.0f;
        float nearPlane = 1.0f;
        float farPlane = 1000.0f;

        Camera() = default;
        Camera(Vector3 cameraPosition, float ax, float ay, float az) : position(cameraPosition), angleX(ax), angleY(ay), angleZ(az) {
        }

        Mat4 view() const {
            Mat4 rotation = rot({1.0f, 0.0f, 0.0f}, -angleX) * rot({0.0f, 1.0f, 0.0f}, -angleY) * rot({0.0f, 0.0f, 1.0f}, -angleZ);
            return rotation * translate(-position.x, -position.y, -position.z);
        }

        Mat4 projection(float aspect) const {
            float f = 1.0f / std::tan(fov * std::numbers::pi_v<float> / 360.0f);

            return Mat4{{{
                {f / aspect, 0.0f, 0.0f, 0.0f},
                {0.0f, f, 0.0f, 0.0f},
                {0.0f, 0.0f, (farPlane + nearPlane) / (nearPlane - farPlane), (2.0f * farPlane * nearPlane) / (nearPlane - farPlane)},
                {0.0f, 0.0f, -1.0f, 0.0f}
            }}};
        }
    };

    class Light{
    public:
        Vector3 position{};
        Color color{255, 255, 255, 255};

        Light() = default;
        Light(Vector3 lightPosition, Color lightColor) : position(lightPosition), color(lightColor) {
        }

        Color getColor(Color baseColor, Vector3 normal, Vector3 worldPos, Vector3 camPos, bool shadowed) const {
            const float ambient = 0.23f;
            const float Ibase = 0.6f;
            const float lightScale = 30000.0f;
            const float falloffPower = 1.5f;
            const float alphaPower = 4.0f;

            Vector3 n = normal;
            float normalLength = std::sqrt(normal.dot(normal));
            if (normalLength > 1e-12f) {
                n = Vector3{normal.x / normalLength, normal.y / normalLength, normal.z / normalLength};
            }

            Vector3 toLight = position - worldPos;
            float distance = std::sqrt(toLight.dot(toLight));
            Vector3 l{};
            if (distance > 1e-12f) {
                l = Vector3{toLight.x / distance, toLight.y / distance, toLight.z / distance};
            }

            Vector3 lo{-l.x, -l.y, -l.z};
            float cosAlpha = std::max(0.0f, n.dot(l));

            float reflectedDot = n.dot(lo);
            Vector3 reflected{lo.x - 2.0f * reflectedDot * n.x, lo.y - 2.0f * reflectedDot * n.y, lo.z - 2.0f * reflectedDot * n.z};

            Vector3 toCam = camPos - worldPos;
            float camDistance = std::sqrt(toCam.dot(toCam));
            Vector3 v{};
            if (camDistance > 1e-12f) {
                v = Vector3{toCam.x / camDistance, toCam.y / camDistance, toCam.z / camDistance};
            }
            float cosBeta = std::max(0.0f, reflected.dot(v));

            float attenuation = 0.0f;
            if (distance > 1e-12f) {
                attenuation = 1.0f / std::pow(distance / lightScale, falloffPower);
            }
            float spec = std::pow(cosAlpha, alphaPower) * cosBeta * attenuation;
            float diffuse = Ibase * cosAlpha;
            if (shadowed) {
                diffuse = 0.0f;
                spec = 0.0f;
            }

            // Комбинация всех трех методов, I0- ambient, I*cos(alpha) - diffuse, I*cos(alpha)^a*cos(beta)*1/d^k - spec.
            auto shade = [&](uint8_t baseChannel, uint8_t lightChannel) {
                float lightNorm = static_cast<float>(lightChannel) / 255.0f;
                float shaded = static_cast<float>(baseChannel) * (ambient * lightNorm + diffuse * lightNorm) + static_cast<float>(lightChannel) * Ibase * spec;
                return static_cast<uint8_t>(std::clamp(shaded, 0.0f, 255.0f));
            };

            return Color{shade(baseColor.r, color.r), shade(baseColor.g, color.g), shade(baseColor.b, color.b), 255};
        }
    };


    class ZBuffer {
    public:
        int width = 0;
        int height = 0;
        std::vector<Color> pixels{}; //Только для хранения массива пикселя и blit его на экран
        std::vector<float> zVec{};

        ZBuffer() {
        }
        ZBuffer(int iwidth, int iheight) : width{iwidth}, height{iheight} {
            pixels.resize(width * height);
            zVec.resize(width * height);
            for (std::size_t i = 0; i < pixels.size(); ++i){
                pixels[i] = Color{0, 121, 241, 255};
                zVec[i] = std::numeric_limits<float>::infinity();
            }
        }
        void clear(){
            const Color skyTop{96, 148, 208, 255};
            const Color skyBottom{206, 222, 234, 255};
            auto mix = [](uint8_t a, uint8_t b, float t) {
                return static_cast<uint8_t>(std::lround(static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * t));
            };
            for (int y = 0; y < height; ++y) {
                float t = height > 1 ? static_cast<float>(y) / static_cast<float>(height - 1) : 0.0f;
                Color row{mix(skyTop.r, skyBottom.r, t), mix(skyTop.g, skyBottom.g, t), mix(skyTop.b, skyBottom.b, t), 255};
                std::fill(pixels.begin() + y * width, pixels.begin() + (y + 1) * width, row);
            }
            std::fill(zVec.begin(), zVec.end(), std::numeric_limits<float>::infinity());
        }
        void draw(const std::vector<Figure>& figures, Camera& camera, const Light& light) {
            Mat4 projection = camera.projection(static_cast<float>(width) / static_cast<float>(height));
            Mat4 view = camera.view();
            std::vector<std::vector<Face>> worldFigures;
            for (const auto& figure : figures) {
                worldFigures.push_back(figure.worldFaces());
            }
            std::vector<FigureBounds> figureBounds;
            for (const auto& worldFigure : worldFigures) {
                FigureBounds bounds;
                if (!worldFigure.empty()) {
                    bounds.min = worldFigure[0].vertices[0];
                    bounds.max = bounds.min;
                    for (const auto& face : worldFigure) {
                        for (const auto& vert : face.vertices) {
                            bounds.min.x = std::min(bounds.min.x, vert.x);
                            bounds.min.y = std::min(bounds.min.y, vert.y);
                            bounds.min.z = std::min(bounds.min.z, vert.z);
                            bounds.max.x = std::max(bounds.max.x, vert.x);
                            bounds.max.y = std::max(bounds.max.y, vert.y);
                            bounds.max.z = std::max(bounds.max.z, vert.z);
                        }
                    }
                    bounds.center = Vector3{(bounds.min.x + bounds.max.x) / 2.0f, (bounds.min.y + bounds.max.y) / 2.0f, (bounds.min.z + bounds.max.z) / 2.0f};
                    for (const auto& face : worldFigure) {
                        for (const auto& vert : face.vertices) {
                            Vector3 d = vert - bounds.center;
                            bounds.radius = std::max(bounds.radius, std::sqrt(d.dot(d)));
                        }
                    }
                }
                figureBounds.push_back(bounds);
            }
            for (std::size_t figureIndex = 0; figureIndex < worldFigures.size(); ++figureIndex) {
                for (auto& face : worldFigures[figureIndex]) {
                    auto vertices = face.transform(view);
                    bool behindCamera = false;
                    for (auto& vert : vertices) {
                        if (vert.z >= -camera.nearPlane) {
                            behindCamera = true;
                            break;
                        }
                    }
                    if (behindCamera) {
                        continue;
                    }
                    Vector3 viewNormal = (vertices[1] - vertices[0]).cross(vertices[2] - vertices[0]);
                    Vector3 viewCenter{(vertices[0].x + vertices[1].x + vertices[2].x) / 3.0f, (vertices[0].y + vertices[1].y + vertices[2].y) / 3.0f, (vertices[0].z + vertices[1].z + vertices[2].z) / 3.0f};
                    if (viewNormal.dot(viewCenter) >= 0.0f) {
                        continue;
                    }
                    std::array<float, 3> invW{1.0f / -vertices[0].z, 1.0f / -vertices[1].z, 1.0f / -vertices[2].z};
                    for (auto& vert : vertices) {
                        vert = projection * vert;
                        vert.x = static_cast<float>(width) / 2.0f + vert.x * static_cast<float>(width) / 2.0f;
                        vert.y = static_cast<float>(height) / 2.0f - vert.y * static_cast<float>(height) / 2.0f; // минус для разворота y оси вверх
                    }
                    float x1 = vertices[0].x;
                    float y1 = vertices[0].y;
                    float x2 = vertices[1].x;
                    float y2 = vertices[1].y;
                    float x3 = vertices[2].x;
                    float y3 = vertices[2].y;

                    int minX = std::max(0, static_cast<int>(std::floor(std::min({x1, x2, x3}))));
                    int maxX = std::min(width - 1, static_cast<int>(std::ceil(std::max({x1, x2, x3}))));
                    int minY = std::max(0, static_cast<int>(std::floor(std::min({y1, y2, y3}))));
                    int maxY = std::min(height - 1, static_cast<int>(std::ceil(std::max({y1, y2, y3}))));

                    if (minX > maxX || minY > maxY) {
                        continue;
                    }

                    Vector3 n12 = norm2d(vertices[0], vertices[1]); // нормали 
                    Vector3 n23 = norm2d(vertices[1], vertices[2]);
                    Vector3 n31 = norm2d(vertices[2], vertices[0]);

                    for (int y = minY; y <= maxY; ++y) {
                        for (int x = minX; x <= maxX; ++x) {
                            float px = static_cast<float>(x) + 0.5f;
                            float py = static_cast<float>(y) + 0.5f;

                            Vector3 point{px, py, 0.0f};
                            if (isInner(n12, n23, n31, vertices[0], vertices[1], vertices[2], point)) {
                                float pz = getZ(vertices[0], vertices[1], vertices[2], px, py);
                                int index = y * width + x;
                                if (pz < zVec[index]) {
                                    auto [worldPos, normal] = interpolate(vertices[0], vertices[1], vertices[2], face.vertices[0], face.vertices[1], face.vertices[2], face.normals[0], face.normals[1], face.normals[2], invW[0], invW[1], invW[2], point);
                                    Vector3 shadowOrigin{worldPos.x + normal.x * 1.0f, worldPos.y + normal.y * 1.0f, worldPos.z + normal.z * 1.0f};
                                    bool shadowed = raycastShadow(shadowOrigin, light.position, worldFigures, figureBounds, static_cast<int>(figureIndex));
                                    zVec[index] = pz;
                                    pixels[index] = light.getColor(face.colour, normal, worldPos, camera.position, shadowed);
                                }
                            }
                        }
                    }
                }
            }
        }

        //Загрузка на экран - код Raylib, к нашей задаче не относится.
        void blit() {
            if (!textureLoaded) {
                ::Image image{};
                image.data = pixels.data(); //загружаем наш массив
                image.width = width;
                image.height = height;
                image.mipmaps = 1;
                image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

                texture = ::LoadTextureFromImage(image);
                textureLoaded = true;
            } else {
                ::UpdateTexture(texture, pixels.data());
            }

            ::DrawTexture(texture, 0, 0, {255,255,255,255});
        }

        void unload() {
            if (textureLoaded) {
                ::UnloadTexture(texture);
                textureLoaded = false;
            }
        }
        private:
        Texture2D texture{}; //текстура для вывода на экран
        bool textureLoaded = false;
    };

}

// Отсчёт временной сетки: положение и три угла шаттла, источник света, наблюдатель и три угла обзора.
struct SceneSample {
    float time = 0.0f;
    myApp::Vector3 shuttlePosition{};
    float shuttleAngleX = -90.0f;
    float shuttleAngleY = 0.0f;
    float shuttleAngleZ = 0.0f;
    myApp::Vector3 lightPosition{};
    myApp::Vector3 cameraPosition{};
    float cameraAngleX = 0.0f;
    float cameraAngleY = 0.0f;
    float cameraAngleZ = 0.0f;
};

std::vector<SceneSample> loadSceneSamples(const std::string& filename) {
    std::vector<SceneSample> samples;
    std::ifstream in(filename);
    std::string line;
    while (std::getline(in, line)) {
        std::stringstream ss(line);
        SceneSample sample;
        bool complete = static_cast<bool>(ss >> sample.time
            >> sample.shuttlePosition.x >> sample.shuttlePosition.y >> sample.shuttlePosition.z
            >> sample.shuttleAngleX >> sample.shuttleAngleY >> sample.shuttleAngleZ
            >> sample.lightPosition.x >> sample.lightPosition.y >> sample.lightPosition.z
            >> sample.cameraPosition.x >> sample.cameraPosition.y >> sample.cameraPosition.z
            >> sample.cameraAngleX >> sample.cameraAngleY >> sample.cameraAngleZ);
        if (complete) {
            samples.push_back(sample);
        }
    }
    return samples;
}

class App {
public:
    int WINDOW_WIDTH = 800;
    int WINDOW_HEIGHT = 450;

    static constexpr const char* SHUTTLE_MODEL = "assets/cessna.obj";
    static constexpr const char* AIRFIELD_MODEL = "assets/airfield.obj";
    static constexpr const char* SAMPLES_FILE = "assets/frames.txt";
    static constexpr float SHUTTLE_SIZE = 250.0f;

    myApp::ZBuffer zBuffer;
    myApp::Camera camera;
    myApp::Light light{myApp::Vector3{-220.0f, 80.0f, -300.0f}, myApp::Color{255, 255, 255, 255}};
    std::vector<myApp::Figure> scene; // Первая фигура - шаттл, дальше статичное окружение.
    std::vector<SceneSample> samples;
    std::size_t sampleIndex = 0;
    float sampleClock = 0.0f;
    float sampleDuration = 0.05f;

    App() : zBuffer(WINDOW_WIDTH, WINDOW_HEIGHT), samples(loadSceneSamples(SAMPLES_FILE)) {
        InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "raylib template");
        SetTargetFPS(60);

        scene.push_back(myApp::Figure(myApp::fitAndPlace(myApp::loadObj(SHUTTLE_MODEL), SHUTTLE_SIZE, myApp::Vector3{0.0f, 0.0f, 0.0f})));
        for (const auto& group : myApp::loadObjGroups(AIRFIELD_MODEL)) {
            scene.push_back(myApp::Figure(group.faces));
        }

        if (samples.empty()) {
            std::printf("no samples in %s\n", SAMPLES_FILE);
            std::fflush(stdout);
        } else if (samples.size() > 1) {
            sampleDuration = std::max(samples[1].time - samples[0].time, 0.001f);
        }
        applySample();
    }

    void applySample() {
        if (samples.empty() || scene.empty()) {
            return;
        }
        const SceneSample& sample = samples[sampleIndex];
        scene[0].position = sample.shuttlePosition;
        scene[0].angleX = sample.shuttleAngleX;
        scene[0].angleY = sample.shuttleAngleY;
        scene[0].angleZ = sample.shuttleAngleZ;

        light.position = sample.lightPosition;

        camera.position = sample.cameraPosition;
        camera.angleX = sample.cameraAngleX;
        camera.angleY = sample.cameraAngleY;
        camera.angleZ = sample.cameraAngleZ;
    }

    void run() {
        int frameCount = 0;
        float frameTimeSum = 0.0f;
        while (!WindowShouldClose()) {
            float dt = GetFrameTime();
            this->update(dt);
            BeginDrawing();
            ClearBackground(BLACK);
            this->draw();
            EndDrawing();

            frameTimeSum += dt;
            ++frameCount;
            if (frameTimeSum >= 1.0f) {
                float average = frameTimeSum / static_cast<float>(frameCount);
                std::printf("frame time: %.3f ms (%.1f fps)\n", static_cast<double>(average * 1000.0f), static_cast<double>(1.0f / average));
                std::fflush(stdout);
                frameCount = 0;
                frameTimeSum = 0.0f;
            }
        }
        zBuffer.unload();
        CloseWindow();
    }

    void update(float dt) {
        if (samples.empty()) {
            return;
        }
        sampleClock += dt;
        while (sampleClock >= sampleDuration) {
            sampleClock -= sampleDuration;
            sampleIndex = (sampleIndex + 1) % samples.size();
        }
        applySample();
    }

    void draw() {
        zBuffer.clear();
        zBuffer.draw(scene, camera, light);
        zBuffer.blit();

        myApp::Vector3 lightView = camera.view() * light.position;
        if (lightView.z < -camera.nearPlane) {
            myApp::Vector3 lightScreen = camera.projection(static_cast<float>(WINDOW_WIDTH) / static_cast<float>(WINDOW_HEIGHT)) * lightView;
            int lightX = static_cast<int>(static_cast<float>(WINDOW_WIDTH) / 2.0f + lightScreen.x * static_cast<float>(WINDOW_WIDTH) / 2.0f);
            int lightY = static_cast<int>(static_cast<float>(WINDOW_HEIGHT) / 2.0f - lightScreen.y * static_cast<float>(WINDOW_HEIGHT) / 2.0f);
            ::DrawCircle(lightX, lightY, 6.0f, ::Color{light.color.r, light.color.g, light.color.b, light.color.a});
            ::DrawCircle(lightX, lightY, 3.0f, ::Color{255, 220, 0, 255});
        }
    }
};

int main() {
    App app;
    app.run();

    return 0;
}
