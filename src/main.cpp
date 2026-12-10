#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <cstring>
#include <limits>
#include <vector>
#include <cstdint>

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
            std::memset(static_cast<void*>(pixels.data()), 0, pixels.size() * sizeof(Color));
            std::fill(zVec.begin(), zVec.end(), std::numeric_limits<float>::infinity());
        }
        void draw(Figure& figure, Camera& camera) {
            Mat4 projection = camera.projection(static_cast<float>(width) / static_cast<float>(height));
            Mat4 view = camera.view();
            for (auto& face: figure.worldFaces()){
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
                                zVec[index] = pz;
                                pixels[index] = face.colour;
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

class App {
public:
    int WINDOW_WIDTH = 800;
    int WINDOW_HEIGHT = 450;

    myApp::ZBuffer zBuffer;
    myApp::Camera camera;
    static myApp::Figure makeTestPyramid() {
        myApp::Vector3 base0{-200.0f, -125.0f, -300.0f};
        myApp::Vector3 base1{200.0f, -125.0f, -300.0f};
        myApp::Vector3 base2{200.0f, -125.0f, -500.0f};
        myApp::Vector3 base3{-200.0f, -125.0f, -500.0f};
        myApp::Vector3 apex{0.0f, 125.0f, -400.0f};
        std::array<myApp::Vector3, 3> normals{myApp::Vector3{0.0f, 0.0f, 1.0f}, myApp::Vector3{0.0f, 0.0f, 1.0f}, myApp::Vector3{0.0f, 0.0f, 1.0f}};

        std::vector<myApp::Face> faces;
        faces.push_back(myApp::Face{{base0, base1, apex}, normals, myApp::Color{60, 130, 220, 255}});
        faces.push_back(myApp::Face{{base1, base2, apex}, normals, myApp::Color{230, 180, 60, 255}});
        faces.push_back(myApp::Face{{base3, base0, apex}, normals, myApp::Color{150, 230, 90, 255}});
        faces.push_back(myApp::Face{{base2, base3, apex}, normals, myApp::Color{200, 80, 230, 255}});
        faces.push_back(myApp::Face{{base0, base1, base2}, normals, myApp::Color{80, 80, 80, 255}});
        faces.push_back(myApp::Face{{base0, base2, base3}, normals, myApp::Color{110, 110, 110, 255}});
        return myApp::Figure(faces);
    }

    myApp::Figure testFigure{makeTestPyramid()};

    App() : zBuffer(WINDOW_WIDTH, WINDOW_HEIGHT) {
        InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "raylib template");
        SetTargetFPS(60);
    }

    void run() {
        while (!WindowShouldClose()) {
            this->update();
            BeginDrawing();
            ClearBackground(BLACK);
            this->draw();
            EndDrawing();
        }
        zBuffer.unload();
        CloseWindow();
    }

    void update() {
        float speed = 100.0f * GetFrameTime();

        if (IsKeyDown(KEY_A)) {
            camera.position.x -= speed;
        }
        if (IsKeyDown(KEY_D)) {
            camera.position.x += speed;
        }
        if (IsKeyDown(KEY_W)) {
            camera.position.y += speed;
        }
        if (IsKeyDown(KEY_S)) {
            camera.position.y -= speed;
        }
        if (IsKeyDown(KEY_E)) {
            camera.position.z -= speed;
        }
        if (IsKeyDown(KEY_Q)) {
            camera.position.z += speed;
        }
    }

    void draw() {
        zBuffer.clear();
        zBuffer.draw(testFigure, camera);
        zBuffer.blit();
    }
};

int main() {
    App app;
    app.run();

    return 0;
}
