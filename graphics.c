#include "graphics.h"
#include <stdlib.h>
#include <string.h>

void canvas_clear(Canvas *canvas) {
    for (int y = 0; y < CANVAS_HEIGHT; ++y) {
        for (int x = 0; x < CANVAS_WIDTH; ++x) {
            canvas->data[y][x] = '_';
        }
    }
}

void canvas_draw_point(Canvas *canvas, int x, int y) {
    if (x >= 0 && x < CANVAS_WIDTH && y >= 0 && y < CANVAS_HEIGHT) {
        canvas->data[y][x] = '*';
    }
}

void canvas_draw_line(Canvas *canvas, int x1, int y1, int x2, int y2) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (1) {
        canvas_draw_point(canvas, x1, y1);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

void canvas_draw_rect(Canvas *canvas, int x, int y, int width, int height) {
    if (width <= 0 || height <= 0) return;
    // Top border
    canvas_draw_line(canvas, x, y, x + width - 1, y);
    // Bottom border
    canvas_draw_line(canvas, x, y + height - 1, x + width - 1, y + height - 1);
    // Left border
    canvas_draw_line(canvas, x, y, x, y + height - 1);
    // Right border
    canvas_draw_line(canvas, x + width - 1, y, x + width - 1, y + height - 1);
}

void canvas_draw_circle(Canvas *canvas, int cx, int cy, int r) {
    if (r < 0) return;
    int x = 0;
    int y = r;
    int d = 3 - 2 * r;
    
    while (y >= x) {
        canvas_draw_point(canvas, cx + x, cy + y);
        canvas_draw_point(canvas, cx - x, cy + y);
        canvas_draw_point(canvas, cx + x, cy - y);
        canvas_draw_point(canvas, cx - x, cy - y);
        canvas_draw_point(canvas, cx + y, cy + x);
        canvas_draw_point(canvas, cx - y, cy + x);
        canvas_draw_point(canvas, cx + y, cy - x);
        canvas_draw_point(canvas, cx - y, cy - x);
        
        if (d < 0) {
            d = d + 4 * x + 6;
        } else {
            d = d + 4 * (x - y) + 10;
            y--;
        }
        x++;
    }
}

void canvas_draw_triangle(Canvas *canvas, int x1, int y1, int x2, int y2, int x3, int y3) {
    canvas_draw_line(canvas, x1, y1, x2, y2);
    canvas_draw_line(canvas, x2, y2, x3, y3);
    canvas_draw_line(canvas, x3, y3, x1, y1);
}

void canvas_render_shapes(Canvas *canvas, Shape *shapes, int shape_count) {
    canvas_clear(canvas);
    for (int i = 0; i < shape_count; ++i) {
        switch (shapes[i].type) {
            case SHAPE_LINE:
                canvas_draw_line(canvas, shapes[i].params.line.x1, shapes[i].params.line.y1,
                                 shapes[i].params.line.x2, shapes[i].params.line.y2);
                break;
            case SHAPE_RECTANGLE:
                canvas_draw_rect(canvas, shapes[i].params.rect.x, shapes[i].params.rect.y,
                                 shapes[i].params.rect.width, shapes[i].params.rect.height);
                break;
            case SHAPE_CIRCLE:
                canvas_draw_circle(canvas, shapes[i].params.circle.cx, shapes[i].params.circle.cy,
                                  shapes[i].params.circle.radius);
                break;
            case SHAPE_TRIANGLE:
                canvas_draw_triangle(canvas, shapes[i].params.triangle.x1, shapes[i].params.triangle.y1,
                                    shapes[i].params.triangle.x2, shapes[i].params.triangle.y2,
                                    shapes[i].params.triangle.x3, shapes[i].params.triangle.y3);
                break;
        }
    }
}
