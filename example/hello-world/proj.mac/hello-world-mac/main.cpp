/****************************************************************************
 * Copyright (c) Yiyang Tang
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 * ****************************************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <time.h>

#include <GLFW/glfw3.h>

#include "skyla_context.h"
#include "entry.h"

static void frame_buffer_resize_callback(GLFWwindow* window, int width, int height)
{
    int win_width, win_height;
    skyla::context* ctx = (skyla::context*)glfwGetWindowUserPointer(window);

    glfwGetWindowSize(window, &win_width, &win_height);
    ctx->set_viewport_rect({0, 0, (float)width, (float)height});
    glViewport(0, 0, width, height);
    ctx->set_content_scale_factor(width/win_width);
}

static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action == GLFW_PRESS) {
        switch (key) {
            case GLFW_KEY_ESCAPE:
                glfwSetWindowShouldClose(window, GLFW_TRUE);
                break;
            default:
                break;
        }
    }
}

struct AppState {
    bool pressing = false;
    double last_cursor_x = 0.0;
    double last_cursor_y = 0.0; // screen pos, left top
};
static AppState app_state;

static void cursor_pos_callback(GLFWwindow* window, double x, double y)
{
    int state = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
    if (state == GLFW_PRESS && !app_state.pressing) {
        app_state.pressing = true;
        return;
    } else if (state == GLFW_RELEASE && app_state.pressing) {
        app_state.pressing = false;
        return;
    }

    app_state.last_cursor_x = x;
    app_state.last_cursor_y = y;
    skyla::context* C = skyla::context::C();
    if (app_state.pressing) {
        C->on_touch_moved(x, y);
    }
}

static void mouse_button_callback(GLFWwindow* window, int button, int action, int modifier)
{
    skyla::context* C = skyla::context::C();
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    if (action == GLFW_RELEASE) {
        app_state.pressing = false;
        C->on_touch_ended(x, y);
    } else if (action == GLFW_PRESS) {
        app_state.pressing = true;
        C->on_touch_begin(x, y);
    }
}


int main(int argc, char** argv)
{
    int width, height;
    int win_width, win_height;
    GLFWwindow* window;

    entry* game_entry = new entry();
    skyla::context* ctx = new skyla::context(game_entry);

    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        exit(EXIT_FAILURE);
    }

    win_width  = 1136;
    win_height = 640;

    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
    glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);

    window = glfwCreateWindow(win_width, win_height, ctx->_app->_app_name.c_str(), NULL, NULL);
    if (!window) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        exit(EXIT_FAILURE);
    }
    glfwSetWindowUserPointer(window, ctx);

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    glfwSetFramebufferSizeCallback(window, frame_buffer_resize_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetCursorPosCallback(window, cursor_pos_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwGetCursorPos(window, &app_state.last_cursor_x, &app_state.last_cursor_y);

    // Set initial aspect ratio
    glfwGetFramebufferSize(window, &width, &height);
    frame_buffer_resize_callback(window, width, height);

    glfwSetTime(0.0);

    ctx->init(3, win_width, win_height);
    ctx->set_content_scale_factor(width/win_width);

    double dt = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        if(!glfwGetWindowAttrib(window, GLFW_ICONIFIED)) { // prevent cpu 100% when in background.
            static double last = 0.0f;
            double now = glfwGetTime();
            dt = now - last;

            ctx->update(dt);
            ctx->draw();

            float fps = ctx->get_fps();
            if (fps > 0.0f) {
                static char title[256];
                glfwGetWindowSize(window, &win_width, &win_height);
                int gl_cursor_y = win_height - app_state.last_cursor_y;
                snprintf(title, sizeof(title), "%s | [%d,%d], %.1f FPS", ctx->_app->_app_name.c_str(), (int)app_state.last_cursor_x, gl_cursor_y, fps);
                glfwSetWindowTitle(window, title);
            }

            last = now;

            glfwSwapBuffers(window);
            glfwPollEvents();
        } else {
            glfwWaitEvents();
        }
    }

    ctx->shutdown();
    delete ctx;
    delete game_entry;

    glfwDestroyWindow(window);
    glfwTerminate();

    exit(EXIT_SUCCESS);
}
