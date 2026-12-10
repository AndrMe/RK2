#include <array>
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
        void draw(Face &) {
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
        Texture2D texture{};
        bool textureLoaded = false;
    };
    
}

class App {
public:
    int WINDOW_WIDTH = 800;
    int WINDOW_HEIGHT = 450;

    myApp::ZBuffer zBuffer;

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
        zBuffer.blit();
    }
};

int main() {
    App app;
    app.run();

    return 0;
}
