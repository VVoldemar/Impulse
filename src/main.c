#include <SDL3/SDL.h>
#include <SDL3/SDL_oldnames.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_timer.h>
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

inline static mat4 translate(vec3 t) {
    return (mat4){{
        {1.0f, 0.0f, 0.0f, t.x},
        {0.0f, 1.0f, 0.0f, t.y},
        {0.0f, 0.0f, 1.0f, t.z},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
}

inline static mat4 scale(vec3 s) {
    return (mat4){{
        {s.x, 0.0f, 0.0f, 0.0f},
        {0.0f, s.y, 0.0f, 0.0f},
        {0.0f, 0.0f, s.z, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
}

static inline mat4 multiply(mat4 a, mat4 b) {
    mat4 r = {0};
    for (int i = 0; i < 4; i++) {
        for (int k = 0; k < 4; k++) {
            for (int j = 0; j < 4; j++) {
                r.m[i][j] += a.m[i][k] * b.m[k][j];
            }
        }
    }
    return r;
}

static inline mat4 rotate(float angle, vec3 axis) {
    float c = cosf(angle);
    float s = sinf(angle);
    float inv_c = 1.0f - c;

    float xx = axis.x * axis.x;
    float yy = axis.y * axis.y;
    float zz = axis.z * axis.z;

    float xy = axis.x * axis.y;
    float xz = axis.x * axis.z;
    float yz = axis.y * axis.z;

    return (mat4){{
        {c + xx * inv_c, xy * inv_c - axis.z * s, xz * inv_c + axis.y * s,
         0.0f},
        {xy * inv_c + axis.z * s, c + yy * inv_c, yz * inv_c - axis.x * s,
         0.0f},
        {xz * inv_c - axis.y * s, yz * inv_c + axis.x * s, c + zz * inv_c,
         0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
}

static inline vec4 multiply_mv(mat4 a, vec4 b) {
    vec4 r;
    r.x = a.m[0][0] * b.x + a.m[0][1] * b.y + a.m[0][2] * b.z + a.m[0][3] * b.w;
    r.y = a.m[1][0] * b.x + a.m[1][1] * b.y + a.m[1][2] * b.z + a.m[1][3] * b.w;
    r.z = a.m[2][0] * b.x + a.m[2][1] * b.y + a.m[2][2] * b.z + a.m[2][3] * b.w;
    r.w = a.m[3][0] * b.x + a.m[3][1] * b.y + a.m[3][2] * b.z + a.m[3][3] * b.w;
    return r;
}

static inline float vec3_length(vec3 v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

static inline vec3 vec3_normalize(vec3 v) {
    float len = vec3_length(v);
    if (len == 0.0f) return (vec3){0.0f, 0.0f, 0.0f};

    float inv_len = 1.0f / len;
    return (vec3){v.x * inv_len, v.y * inv_len, v.z * inv_len};
}

static inline vec3 vec3_sub(vec3 a, vec3 b) {
    return (vec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

static inline vec3 vec3_cross(vec3 a, vec3 b) {
    return (vec3){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                  a.x * b.y - a.y * b.x};
}

static inline float vec3_dot(vec3 a, vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

mat4 perspective(float fov, float aspect, float near, float far) {
    float f = 1.0f / tanf(fov / 2.0f);
    return (mat4){{{f / aspect, 0.0f, 0.0f, 0.0f},
                   {0.0f, f, 0.0f, 0.0f},
                   {0.0f, 0.0f, (far + near) / (near - far),
                    (2.0f * far * near) / (near - far)},
                   {0.0f, 0.0f, -1.0f, 0.0f}}};
}

static inline vec3 project_to_screen(vec4 clip_space, int width, int height) {
    vec3 ndc;
    if (fabsf(clip_space.w) > 1e-6) {
        float inv_w = 1.0f / clip_space.w;
        ndc.x = clip_space.x * inv_w;
        ndc.y = clip_space.y * inv_w;
        ndc.z = clip_space.z * inv_w;
    } else {
        ndc = (vec3){clip_space.x, clip_space.y, clip_space.z};
    }

    vec3 screen;
    screen.x = (ndc.x + 1.0f) * 0.5f * (float)width;
    screen.y = (1.0f - ndc.y) * 0.5f * (float)height;
    screen.z = ndc.z;

    return screen;
}

#define TILE 16

void draw_triangle(uint32_t* buffer, int width, int height, vec3 a, vec3 b,
                   vec3 c) {
    float min_x = fminf(a.x, fminf(b.x, c.x));
    float min_y = fminf(a.y, fminf(b.y, c.y));
    float max_x = fmaxf(a.x, fmaxf(b.x, c.x));
    float max_y = fmaxf(a.y, fmaxf(b.y, c.y));

    int x0 = (int)floorf(min_x);
    int y0 = (int)floorf(min_y);
    int x1 = (int)ceilf(max_x);
    int y1 = (int)ceilf(max_y);

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > width) x1 = width;
    if (y1 > height) y1 = height;

    float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (area <= 1e-6f) return;

    float dx0 = b.x - a.x, dy0 = b.y - a.y;
    float dx1 = c.x - b.x, dy1 = c.y - b.y;
    float dx2 = a.x - c.x, dy2 = a.y - c.y;

    for (int ty = y0; ty < y1; ty += TILE) {
        int tey = ty + TILE;
        if (tey > y1) tey = y1;
        for (int tx = x0; tx < x1; tx += TILE) {
            int tex = tx + TILE;
            if (tex > x1) tex = x1;

            for (int y = ty; y < tey; y++) {
                float py = y + 0.5f;
                float px = tx + 0.5f;

                float e0 = dx0 * (py - a.y) - dy0 * (px - a.x);
                float e1 = dx1 * (py - b.y) - dy1 * (px - b.x);
                float e2 = dx2 * (py - c.y) - dy2 * (px - c.x);

                for (int x = tx; x < tex; x++) {
                    if (e0 >= 0.0f && e1 >= 0.0f && e2 >= 0.0f) {
                        buffer[y * width + x] = 0xFFFFFFFF;
                    }

                    e0 -= dy0;
                    e1 -= dy1;
                    e2 -= dy2;
                }
            }
        }
    }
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
    float angle = 0.0f;

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        SDL_FillSurfaceRect(surface, NULL, 0xFF000000);

        angle += 0.001f;
        mat4 rotX = rotate(angle, (vec3){1.0f, 0.0f, 0.0f});
        mat4 rotY = rotate(angle * 0.5f, (vec3){0.0f, 1.0f, 0.0f});
        mat4 model = multiply(rotX, rotY);

        mat4 view = translate((vec3){0.0f, 0.0f, -2.5f});

        float aspect = (float)surface->w / (float)surface->h;
        mat4 proj = perspective(1.047f, aspect, 0.1f, 100.0f);

        mat4 view_model = multiply(view, model);
        mat4 mvp = multiply(proj, view_model);

        for (size_t i = 0; i < sizeof(indices) / sizeof(indices[0]); i++) {
            vec3 v0 = vertices[indices[i][0]];
            vec3 v1 = vertices[indices[i][1]];
            vec3 v2 = vertices[indices[i][2]];

            vec4 c0 = multiply_mv(mvp, (vec4){v0.x, v0.y, v0.z, 1.0f});
            vec4 c1 = multiply_mv(mvp, (vec4){v1.x, v1.y, v1.z, 1.0f});
            vec4 c2 = multiply_mv(mvp, (vec4){v2.x, v2.y, v2.z, 1.0f});

            vec3 s0 = project_to_screen(c0, surface->w, surface->h);
            vec3 s1 = project_to_screen(c1, surface->w, surface->h);
            vec3 s2 = project_to_screen(c2, surface->w, surface->h);

            draw_triangle(buffer, surface->w, surface->h, s0, s1, s2);
        }

        SDL_UpdateWindowSurface(window);
    }

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
// https://examples.libsdl.org/SDL3/
