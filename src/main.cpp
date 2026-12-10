#include "raylib.h"

int main()
{
    InitWindow(800, 450, "raylib template");
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Hello, raylib!", 190, 220, 20, LIGHTGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
