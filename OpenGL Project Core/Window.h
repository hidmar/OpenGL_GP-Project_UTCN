#ifndef WINDOW_H
#define WINDOW_H

#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #ifndef GL_SILENCE_DEPRECATION
        #define GL_SILENCE_DEPRECATION
    #endif
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <stdexcept>
#include <iostream>

struct WindowDimensions {
    int width;
    int height;
};

namespace gps {

    class Window {

    public:
        void Create(int width = 1280, int height = 800, const char* title = "Alpine Village at Dusk");
        void Delete();

        GLFWwindow* getWindow() const;
        WindowDimensions getWindowDimensions() const;
        void setWindowDimensions(WindowDimensions dimensions);
        int getFramebufferWidth() const;
        int getFramebufferHeight() const;
        void refreshFramebufferSize();

    private:
        WindowDimensions dimensions{1280, 800};
        GLFWwindow* window = nullptr;
    };
}

#endif //window_h
