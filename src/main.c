#include <SDL3/SDL.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_video.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    float x, y, z;
} vec3;

typedef struct {
    float x, y, z, w;
} vec4;

typedef struct {
    float m[4][4];
} mat4;

typedef struct {
    int x, y;
} vec2i;

mat4 identity = {{
    {1.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 1.0f},
}};

mat4 translate(vec3 t) {
    return (mat4){{
        {1.0f, 0.0f, 0.0f, t.x},
        {0.0f, 1.0f, 0.0f, t.y},
        {0.0f, 0.0f, 1.0f, t.z},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
}

mat4 scale(vec3 s) {
    return (mat4){{
        {s.x, 0.0f, 0.0f, 0.0f},
        {0.0f, s.y, 0.0f, 0.0f},
        {0.0f, 0.0f, s.z, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
}

mat4 multiply(mat4* a, mat4* b) {
    mat4 r = {0.0f};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            for (int k = 0; k < 4; k++) {
                r.m[i][j] += a->m[i][k] * b->m[k][j];
            }
        }
    }
    return r;
}

mat4 rotate(float angle, vec3 axis) {
    float cos = cosf(angle);
    float inv_cos = 1.0f - cos;
    float sin = sinf(angle);
    return (mat4){{
        {cos + axis.x * axis.x * inv_cos,
         axis.x * axis.y * inv_cos - axis.z * sin,
         axis.x * axis.z * inv_cos + axis.y * sin, 0},
        {axis.y * axis.x * inv_cos + axis.z * sin,
         cos + axis.y * axis.y * inv_cos,
         axis.y * axis.z * inv_cos - axis.x * sin, 0},
        {axis.z * axis.x * inv_cos - axis.y * sin,
         axis.z * axis.y * inv_cos + axis.x * sin,
         cos + axis.z * axis.z * inv_cos, 0},
        {0, 0, 0, 1},
    }};
}

// TODO: rotate
vec4 multiply_mv(mat4 a, vec4 b) {
    vec4 r;
    r.x = a.m[0][0] * b.x + a.m[0][1] * b.y + a.m[0][2] * b.z + a.m[0][3] * b.w;
    r.y = a.m[1][0] * b.x + a.m[1][1] * b.y + a.m[1][2] * b.z + a.m[1][3] * b.w;
    r.z = a.m[2][0] * b.x + a.m[2][1] * b.y + a.m[2][2] * b.z + a.m[2][3] * b.w;
    r.w = a.m[3][0] * b.x + a.m[3][1] * b.y + a.m[3][2] * b.z + a.m[3][3] * b.w;
    return r;
}

// https://learnopengl.com/Getting-started/Transformations#:~:text=Using%20the%20rotation%20matrices%20we%20can%20transform%20our%20position%20vectors%20around%20one
int main(void) {
    vec3 vertices[] = {
        {-0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, 0.5f},   {0.5f, 0.5f, 0.5f},
        {-0.5f, 0.5f, 0.5f},  {-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f},
        {0.5f, 0.5f, -0.5f},  {-0.5f, 0.5f, -0.5f},
    };
    size_t indices[][3] = {
        {0, 1, 2}, {0, 2, 3}, {1, 5, 6}, {1, 6, 2}, {5, 4, 7}, {5, 7, 6},
        {4, 0, 3}, {4, 3, 7}, {3, 2, 6}, {3, 6, 7}, {4, 5, 1}, {4, 1, 0},
    };

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Quit();
        return 1;
    }

    SDL_Window* window =
        SDL_CreateWindow("Impulse", 800, 600, SDL_WINDOW_MAXIMIZED);
    if (!window) {
        SDL_Quit();
        return 1;
    }

    SDL_Surface* surface = SDL_GetWindowSurface(window);
    if (!surface) {
        SDL_DestroyWindow(window);

        SDL_Quit();
        return 1;
    }
    uint32_t* buffer = (uint32_t*)surface->pixels;

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        SDL_FillSurfaceRect(surface, NULL, 0xFFFFFFFF);

        SDL_UpdateWindowSurface(window);
    }

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
// https://examples.libsdl.org/SDL3/
