#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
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
    };

    class Face {
    public:
        std::array<Vector3, 3> vertices;
        std::array<Vector3, 3> normals;

        Face(const std::array<Vector3, 3>& vertexArray,
             const std::array<Vector3, 3>& normalArray) : vertices(vertexArray), normals(normalArray) {
        }
    };

    class ZBuffer {
    public:
        int width = 0;
        int height = 0;
        std::vector<Color> pixels{}; //Только для хранения массива пикселя и blit его на экран

        ZBuffer() {
        }
        ZBuffer(int iwidth, int iheight) : width{iwidth}, height{iheight} {
            pixels.resize(width * height);
            for (auto& pixel: pixels){
                pixel = Color{0, 121, 241, 255};
            }
        }
        void clear(){
            std::memset(static_cast<void*>(pixels.data()), 0, pixels.size() * sizeof(Color));
        }
        void draw(Face & face) {
            float x1 = face.vertices[0].x;
            float y1 = face.vertices[0].y;
            float x2 = face.vertices[1].x;
            float y2 = face.vertices[1].y;
            float x3 = face.vertices[2].x;
            float y3 = face.vertices[2].y;

            int minX = std::max(0, static_cast<int>(std::floor(std::min({x1, x2, x3}))));
            int maxX = std::min(width - 1, static_cast<int>(std::ceil(std::max({x1, x2, x3}))));
            int minY = std::max(0, static_cast<int>(std::floor(std::min({y1, y2, y3}))));
            int maxY = std::min(height - 1, static_cast<int>(std::ceil(std::max({y1, y2, y3}))));

            if (minX > maxX || minY > maxY) {
                return;
            }

            float n12x = -(y2 - y1); // нормали 
            float n12y = x2 - x1;
            float n23x = -(y3 - y2);
            float n23y = x3 - x2;
            float n31x = -(y1 - y3);
            float n31y = x1 - x3;

            for (int y = minY; y <= maxY; ++y) {
                for (int x = minX; x <= maxX; ++x) {
                    float px = static_cast<float>(x) + 0.5f;
                    float py = static_cast<float>(y) + 0.5f;

                    float d1 = n12x * (px - x1) + n12y * (py - y1);
                    float d2 = n23x * (px - x2) + n23y * (py - y2);
                    float d3 = n31x * (px - x3) + n31y * (py - y3);

                    if ((d1 >= 0.0f && d2 >= 0.0f && d3 >= 0.0f) || (d1 <= 0.0f && d2 <= 0.0f && d3 <= 0.0f)) {
                        pixels[y * width + x] = Color{255, 255, 255, 255};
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
    myApp::Face testFace{
        {myApp::Vector3{200.0f, 350.0f, 0.0f}, myApp::Vector3{600.0f, 350.0f, 0.0f}, myApp::Vector3{400.0f, 100.0f, 0.0f}},
        {myApp::Vector3{0.0f, 0.0f, 1.0f}, myApp::Vector3{0.0f, 0.0f, 1.0f}, myApp::Vector3{0.0f, 0.0f, 1.0f}}
    };

    App() : zBuffer(WINDOW_WIDTH, WINDOW_HEIGHT) {
        InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "raylib template");
        SetTargetFPS(60);
    }

    void run() {
        while (!WindowShouldClose()) {
            BeginDrawing();
            ClearBackground(BLACK);
            this->draw();
            EndDrawing();
        }
        zBuffer.unload();
        CloseWindow();
    }

    void draw() {
        zBuffer.draw(testFace);
        zBuffer.blit();
    }
};

int main() {
    App app;
    app.run();

    return 0;
}
