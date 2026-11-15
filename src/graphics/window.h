#ifndef WINDOW_H
#define WINDOW_H

#include "renderer.h"
#include "GLFW/glfw3.h"
#include <stdbool.h>
#include "camera.h"
#include "../input/keyboard.h"
#include "../input/mouse.h"

struct window;

typedef void (*window_resize_callback_fn)(struct window *window, int width,
                                          int height, void *user_data);
typedef void (*window_cursor_position_callback_fn)(struct window *window,
                                                   double x, double y,
                                                   void *user_data);
typedef void (*window_scroll_callback_fn)(struct window *, double x_delta,
                                          double y_delta, void *user_data);

struct window {
    GLFWwindow *glfw_window;
    int width;
    int height;
    char *title;
    // Should camera, etc actually be here?
    struct camera *camera;
    struct keyboard keyboard;
    struct mouse mouse;
    double delta_time;
    double previous_time;
    window_resize_callback_fn framebuffer_size_callback;
    window_cursor_position_callback_fn cursor_pos_callback;
    window_scroll_callback_fn scroll_callback;

    void *user_data;
};

void window_init(struct window *window, int width, int height, char *title,
                 struct camera *camera);
void window_destroy(struct window *window);
void window_shutdown();
bool window_should_close(struct window *window);
void window_swap_buffers(struct window *window);
float window_get_aspect_ratio(struct window *window);
void window_reset_cursor(struct window *window);
void window_capture_cursor(struct window *window);
void window_set_framebuffer_size_callback(struct window *window,
                                          window_resize_callback_fn function);
void window_set_cursor_pos_callback(
    struct window *window, window_cursor_position_callback_fn function);
void window_set_scroll_callback(struct window *window,
                                window_scroll_callback_fn function);
double window_get_delta_time(struct window *window);
void window_update_delta_time(struct window *window);
void window_update_input(struct window *window);

#endif
