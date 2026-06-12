#ifndef GRAPHICS_H
#define GRAPHICS_H

#define CANVAS_WIDTH 60
#define CANVAS_HEIGHT 20

typedef enum {
    SHAPE_LINE,
    SHAPE_RECTANGLE,
    SHAPE_CIRCLE,
    SHAPE_TRIANGLE
} ShapeType;

typedef struct {
    int x1, y1, x2, y2;
} LineParams;

typedef struct {
    int x, y, width, height;
} RectParams;

typedef struct {
    int cx, cy, radius;
} CircleParams;

typedef struct {
    int x1, y1, x2, y2, x3, y3;
} TriangleParams;

typedef struct {
    int id;
    ShapeType type;
    union {
        LineParams line;
        RectParams rect;
        CircleParams circle;
        TriangleParams triangle;
    } params;
} Shape;

typedef struct {
    char data[CANVAS_HEIGHT][CANVAS_WIDTH];
} Canvas;

// Clear canvas with '_' (underscore)
void canvas_clear(Canvas *canvas);

// Draw a single asterisk '*' at coordinate (x, y) if within bounds
void canvas_draw_point(Canvas *canvas, int x, int y);

// Line drawing using Bresenham's algorithm
void canvas_draw_line(Canvas *canvas, int x1, int y1, int x2, int y2);

// Rectangle drawing (outline border)
void canvas_draw_rect(Canvas *canvas, int x, int y, int width, int height);

// Circle drawing using Midpoint Circle algorithm
void canvas_draw_circle(Canvas *canvas, int cx, int cy, int r);

// Triangle drawing (renders three lines between coordinates)
void canvas_draw_triangle(Canvas *canvas, int x1, int y1, int x2, int y2, int x3, int y3);

// Dynamic rendering of all shapes onto a clean canvas
void canvas_render_shapes(Canvas *canvas, Shape *shapes, int shape_count);

#endif // GRAPHICS_H
