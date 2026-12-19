// Preloaded into the game by smoke-test.sh: saves one frame to $SCREENSHOT (a .ppm file), $SCREENSHOT_AFTER seconds after the first.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

static void save(SDL_Window* window, const char* path)
{
    void (*read_pixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*) = SDL_GL_GetProcAddress("glReadPixels");
    int width, height;
    SDL_GL_GetDrawableSize(window, &width, &height);
    unsigned char* pixels = malloc((size_t)width * height * 4);
    FILE* out = fopen(path, "wb");
    if (pixels && out)
    {
        read_pixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        fprintf(out, "P6 %d %d 255\n", width, height);
        for (int y = height - 1; y >= 0; y--)     // OpenGL starts at the bottom row
            for (int x = 0; x < width; x++)
                fwrite(pixels + ((size_t)y * width + x) * 4, 1, 3, out);
    }
    if (out)
        fclose(out);
    free(pixels);
}

// The offscreen driver has a small desktop, and the game fits its window to that.
SDL_Window* SDL_CreateWindow(const char* title, int x, int y, int width, int height, Uint32 flags)
{
    SDL_Window* (*create)(const char*, int, int, int, int, Uint32) = dlsym(RTLD_NEXT, "SDL_CreateWindow");
    return create(title, 0, 0, 1600, 900, flags & ~(SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_MAXIMIZED));
}

void SDL_SetWindowSize(SDL_Window* window, int width, int height) {}

void SDL_GL_SwapWindow(SDL_Window* window)
{
    static void (*swap)(SDL_Window*);
    static Uint32 start;
    static int done;
    if (!swap)
    {
        swap = dlsym(RTLD_NEXT, "SDL_GL_SwapWindow");
        start = SDL_GetTicks();
    }
    if (!done && SDL_GetTicks() - start >= 1000u * atoi(getenv("SCREENSHOT_AFTER")))
    {
        save(window, getenv("SCREENSHOT"));
        done = 1;
    }
    SDL_Delay(16);     // without a monitor nothing else limits the frame rate
    swap(window);
}
