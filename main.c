#include <ncurses.h>
#include <stdlib.h>
#include <string.h>
#include "graphics.h"

const char *menu_choices[] = {
    "Add Line",
    "Add Rectangle",
    "Add Circle",
    "Add Triangle",
    "Modify Shape",
    "Delete Shape",
    "Clear Canvas",
    "Exit"
};
#define MENU_CHOICES_COUNT 8

// Function prototypes
void check_size_and_wait(void);
void draw_canvas_window(WINDOW *win, Canvas *canvas);
void draw_menu_window(WINDOW *win, int highlight, Shape *shapes, int shape_count);
void clear_menu_top_for_prompt(WINDOW *win, const char *title);
int read_int(WINDOW *win, int y, int x, const char *prompt, int *out_val);
int read_int_default(WINDOW *win, int y, int x, const char *prompt, int default_val, int *out_val);
void show_message(WINDOW *win, int y, int x, const char *msg, int color_pair);

void check_size_and_wait() {
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    while (max_x < 92 || max_y < 24) {
        clear();
        mvprintw(1, 2, "===============================================");
        mvprintw(2, 2, "   TERMINAL WINDOW IS TOO SMALL!");
        mvprintw(3, 2, "===============================================");
        mvprintw(5, 2, "Current size:      %d cols x %d rows", max_x, max_y);
        mvprintw(6, 2, "Minimum required:  92 cols x 24 rows");
        mvprintw(8, 2, "Please stretch your terminal window wider/taller.");
        mvprintw(10, 2, "Press 'q' to exit.");
        refresh();
        
        int ch = getch();
        if (ch == 'q' || ch == 'Q') {
            endwin();
            exit(0);
        }
        getmaxyx(stdscr, max_y, max_x);
    }
}

void draw_canvas_window(WINDOW *win, Canvas *canvas) {
    werase(win);
    wattron(win, COLOR_PAIR(3) | A_BOLD);
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " 2D GRAPHICS CANVAS (60x20) ");
    wattroff(win, COLOR_PAIR(3) | A_BOLD);

    for (int y = 0; y < CANVAS_HEIGHT; ++y) {
        for (int x = 0; x < CANVAS_WIDTH; ++x) {
            char ch = canvas->data[y][x];
            if (ch == '*') {
                wattron(win, COLOR_PAIR(1) | A_BOLD);
                mvwaddch(win, y + 1, x + 1, ch);
                wattroff(win, COLOR_PAIR(1) | A_BOLD);
            } else {
                wattron(win, COLOR_PAIR(2));
                mvwaddch(win, y + 1, x + 1, ch);
                wattroff(win, COLOR_PAIR(2));
            }
        }
    }
    wrefresh(win);
}

void draw_menu_window(WINDOW *win, int highlight, Shape *shapes, int shape_count) {
    werase(win);
    wattron(win, COLOR_PAIR(3) | A_BOLD);
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " CONTROL MENU ");
    wattroff(win, COLOR_PAIR(3) | A_BOLD);

    // Render menu items
    for (int i = 0; i < MENU_CHOICES_COUNT; ++i) {
        if (i == highlight) {
            wattron(win, COLOR_PAIR(4) | A_BOLD);
            mvwprintw(win, i + 2, 2, " > %-18s ", menu_choices[i]);
            wattroff(win, COLOR_PAIR(4) | A_BOLD);
        } else {
            mvwprintw(win, i + 2, 2, "   %-18s ", menu_choices[i]);
        }
    }

    // Separator
    wattron(win, COLOR_PAIR(3));
    mvwhline(win, 11, 1, ACS_HLINE, getmaxx(win) - 2);
    mvwprintw(win, 11, 2, "[ Active Shapes ]");
    wattroff(win, COLOR_PAIR(3));

    // Render active shapes list
    int list_y = 12;
    int max_display = getmaxy(win) - 2 - list_y; // Space left inside border
    if (shape_count == 0) {
        mvwprintw(win, list_y, 2, "No shapes on canvas.");
    } else {
        int start_idx = 0;
        if (shape_count > max_display) {
            start_idx = shape_count - max_display;
            mvwprintw(win, list_y, 2, "... %d older shapes", start_idx);
            list_y++;
            max_display--;
        }
        
        for (int i = start_idx; i < shape_count && max_display > 0; ++i) {
            Shape s = shapes[i];
            char desc[64];
            switch (s.type) {
                case SHAPE_LINE:
                    snprintf(desc, sizeof(desc), "ID %2d: Line (%d,%d)-(%d,%d)", 
                             s.id, s.params.line.x1, s.params.line.y1, s.params.line.x2, s.params.line.y2);
                    break;
                case SHAPE_RECTANGLE:
                    snprintf(desc, sizeof(desc), "ID %2d: Rect (%d,%d) w:%d h:%d", 
                             s.id, s.params.rect.x, s.params.rect.y, s.params.rect.width, s.params.rect.height);
                    break;
                case SHAPE_CIRCLE:
                    snprintf(desc, sizeof(desc), "ID %2d: Circ (%d,%d) r:%d", 
                             s.id, s.params.circle.cx, s.params.circle.cy, s.params.circle.radius);
                    break;
                case SHAPE_TRIANGLE:
                    snprintf(desc, sizeof(desc), "ID %2d: Tri (%d,%d)-(%d,%d)-(%d,%d)", 
                             s.id, s.params.triangle.x1, s.params.triangle.y1, 
                             s.params.triangle.x2, s.params.triangle.y2,
                             s.params.triangle.x3, s.params.triangle.y3);
                    break;
            }
            mvwprintw(win, list_y++, 2, "%-26s", desc);
            max_display--;
        }
    }
    
    wrefresh(win);
}

void clear_menu_top_for_prompt(WINDOW *win, const char *title) {
    for (int i = 1; i <= 10; ++i) {
        mvwhline(win, i, 1, ' ', getmaxx(win) - 2);
    }
    wattron(win, COLOR_PAIR(3) | A_BOLD);
    mvwprintw(win, 2, 2, "--- %s ---", title);
    wattroff(win, COLOR_PAIR(3) | A_BOLD);
    wrefresh(win);
}

int read_int(WINDOW *win, int y, int x, const char *prompt, int *out_val) {
    mvwprintw(win, y, x, "%s", prompt);
    wrefresh(win);
    
    char buf[32];
    int i = 0;
    curs_set(1);
    keypad(win, TRUE);
    
    while (1) {
        int ch = wgetch(win);
        if (ch == 27) { // ESC key to cancel
            curs_set(0);
            return 0;
        }
        if (ch == '\n' || ch == '\r') {
            break;
        }
        if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            if (i > 0) {
                i--;
                int cur_y, cur_x;
                getyx(win, cur_y, cur_x);
                mvwaddch(win, cur_y, cur_x - 1, ' ');
                wmove(win, cur_y, cur_x - 1);
                wrefresh(win);
            }
        } else if ((ch >= '0' && ch <= '9') || (ch == '-' && i == 0)) {
            if (i < 10) {
                buf[i++] = ch;
                waddch(win, ch);
                wrefresh(win);
            }
        }
    }
    buf[i] = '\0';
    curs_set(0);
    if (i == 0) return 0;
    *out_val = atoi(buf);
    return 1;
}

int read_int_default(WINDOW *win, int y, int x, const char *prompt, int default_val, int *out_val) {
    char full_prompt[80];
    snprintf(full_prompt, sizeof(full_prompt), "%s [%d]: ", prompt, default_val);
    mvwprintw(win, y, x, "%s", full_prompt);
    wrefresh(win);
    
    char buf[32];
    int i = 0;
    curs_set(1);
    keypad(win, TRUE);
    
    while (1) {
        int ch = wgetch(win);
        if (ch == 27) { // ESC
            curs_set(0);
            return 0;
        }
        if (ch == '\n' || ch == '\r') {
            break;
        }
        if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            if (i > 0) {
                i--;
                int cur_y, cur_x;
                getyx(win, cur_y, cur_x);
                mvwaddch(win, cur_y, cur_x - 1, ' ');
                wmove(win, cur_y, cur_x - 1);
                wrefresh(win);
            }
        } else if ((ch >= '0' && ch <= '9') || (ch == '-' && i == 0)) {
            if (i < 10) {
                buf[i++] = ch;
                waddch(win, ch);
                wrefresh(win);
            }
        }
    }
    buf[i] = '\0';
    curs_set(0);
    if (i == 0) {
        *out_val = default_val;
    } else {
        *out_val = atoi(buf);
    }
    return 1;
}

void show_message(WINDOW *win, int y, int x, const char *msg, int color_pair) {
    wattron(win, COLOR_PAIR(color_pair) | A_BOLD);
    mvwprintw(win, y, x, "%-26s", msg);
    wattroff(win, COLOR_PAIR(color_pair) | A_BOLD);
    mvwprintw(win, y + 1, x, "Press any key...");
    wrefresh(win);
    
    // Flush input before waiting to prevent skipping
    flushinp();
    wgetch(win);
}

int main() {
    // Initialize ncurses
    initscr();
    cbreak();
    noecho();
    curs_set(0);
    
    // Enable color if available
    if (has_colors()) {
        start_color();
        // Custom harmonized colors
        init_pair(1, COLOR_YELLOW, COLOR_BLACK); // Asterisks *
        init_pair(2, COLOR_BLUE, COLOR_BLACK);   // Background Grid _
        init_pair(3, COLOR_CYAN, COLOR_BLACK);   // Windows outlines and headers
        init_pair(4, COLOR_BLACK, COLOR_GREEN);  // Selected Menu options (Highlight)
        init_pair(5, COLOR_RED, COLOR_BLACK);    // Errors and warnings
    }

    // Set Esc delay to make Esc key responsive
    set_escdelay(25);

    // Initial size check
    check_size_and_wait();

    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);

    // Setup windows
    WINDOW *canvas_win = newwin(22, 62, 1, 1);
    WINDOW *menu_win = newwin(22, max_x - 64, 1, 64);
    keypad(menu_win, TRUE);

    // App state
    Shape shapes[100];
    int shape_count = 0;
    int next_id = 1;
    Canvas canvas;
    canvas_clear(&canvas);

    int highlight = 0;

    // Draw main terminal background and header
    clear();
    attron(COLOR_PAIR(3) | A_BOLD);
    mvprintw(0, 2, "2D CHARACTER GRAPHICS EDITOR - C & ncurses");
    attroff(COLOR_PAIR(3) | A_BOLD);
    refresh();

    while (1) {
        // Redraw windows
        draw_canvas_window(canvas_win, &canvas);
        draw_menu_window(menu_win, highlight, shapes, shape_count);

        // Status bar updates
        move(max_y - 1, 0);
        clrtoeol();
        attron(COLOR_PAIR(3) | A_BOLD);
        mvprintw(max_y - 1, 2, "Use UP/DOWN / J/K to select, ENTER to select, Esc/Q to exit. Term: %dx%d", max_x, max_y);
        attroff(COLOR_PAIR(3) | A_BOLD);
        refresh();

        int ch = wgetch(menu_win);

        if (ch == KEY_RESIZE) {
            // Delete old windows
            delwin(canvas_win);
            delwin(menu_win);
            
            // Re-validate and allocate
            check_size_and_wait();
            getmaxyx(stdscr, max_y, max_x);
            
            canvas_win = newwin(22, 62, 1, 1);
            menu_win = newwin(22, max_x - 64, 1, 64);
            keypad(menu_win, TRUE);
            
            clear();
            attron(COLOR_PAIR(3) | A_BOLD);
            mvprintw(0, 2, "2D CHARACTER GRAPHICS EDITOR - C & ncurses");
            attroff(COLOR_PAIR(3) | A_BOLD);
            refresh();
            continue;
        }

        if (ch == KEY_UP || ch == 'k' || ch == 'K') {
            highlight--;
            if (highlight < 0) highlight = MENU_CHOICES_COUNT - 1;
        } else if (ch == KEY_DOWN || ch == 'j' || ch == 'J') {
            highlight++;
            if (highlight >= MENU_CHOICES_COUNT) highlight = 0;
        } else if (ch == 'q' || ch == 'Q') {
            break;
        } else if (ch == '\n' || ch == '\r') {
            // Handle actions
            if (highlight == 0) { // Add Line
                clear_menu_top_for_prompt(menu_win, "Add Line");
                int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
                if (read_int(menu_win, 4, 2, "x1 (0-59): ", &x1) &&
                    read_int(menu_win, 5, 2, "y1 (0-19): ", &y1) &&
                    read_int(menu_win, 6, 2, "x2 (0-59): ", &x2) &&
                    read_int(menu_win, 7, 2, "y2 (0-19): ", &y2)) {
                    
                    if (shape_count < 100) {
                        shapes[shape_count].id = next_id++;
                        shapes[shape_count].type = SHAPE_LINE;
                        shapes[shape_count].params.line.x1 = x1;
                        shapes[shape_count].params.line.y1 = y1;
                        shapes[shape_count].params.line.x2 = x2;
                        shapes[shape_count].params.line.y2 = y2;
                        shape_count++;
                        canvas_render_shapes(&canvas, shapes, shape_count);
                        show_message(menu_win, 9, 2, "Line added successfully!", 3);
                    } else {
                        show_message(menu_win, 9, 2, "Error: Shapes limit reached!", 5);
                    }
                } else {
                    show_message(menu_win, 9, 2, "Operation cancelled.", 5);
                }
            } else if (highlight == 1) { // Add Rectangle
                clear_menu_top_for_prompt(menu_win, "Add Rectangle");
                int rx = 0, ry = 0, rw = 0, rh = 0;
                if (read_int(menu_win, 4, 2, "x (0-59): ", &rx) &&
                    read_int(menu_win, 5, 2, "y (0-19): ", &ry) &&
                    read_int(menu_win, 6, 2, "width:    ", &rw) &&
                    read_int(menu_win, 7, 2, "height:   ", &rh)) {
                    
                    if (rw <= 0 || rh <= 0) {
                        show_message(menu_win, 9, 2, "Error: Width & Height > 0", 5);
                    } else if (shape_count < 100) {
                        shapes[shape_count].id = next_id++;
                        shapes[shape_count].type = SHAPE_RECTANGLE;
                        shapes[shape_count].params.rect.x = rx;
                        shapes[shape_count].params.rect.y = ry;
                        shapes[shape_count].params.rect.width = rw;
                        shapes[shape_count].params.rect.height = rh;
                        shape_count++;
                        canvas_render_shapes(&canvas, shapes, shape_count);
                        show_message(menu_win, 9, 2, "Rectangle added!", 3);
                    } else {
                        show_message(menu_win, 9, 2, "Error: Shapes limit reached!", 5);
                    }
                } else {
                    show_message(menu_win, 9, 2, "Operation cancelled.", 5);
                }
            } else if (highlight == 2) { // Add Circle
                clear_menu_top_for_prompt(menu_win, "Add Circle");
                int cx = 0, cy = 0, r = 0;
                if (read_int(menu_win, 4, 2, "cx (0-59): ", &cx) &&
                    read_int(menu_win, 5, 2, "cy (0-19): ", &cy) &&
                    read_int(menu_win, 6, 2, "radius:    ", &r)) {
                    
                    if (r < 0) {
                        show_message(menu_win, 8, 2, "Error: Radius must be >= 0", 5);
                    } else if (shape_count < 100) {
                        shapes[shape_count].id = next_id++;
                        shapes[shape_count].type = SHAPE_CIRCLE;
                        shapes[shape_count].params.circle.cx = cx;
                        shapes[shape_count].params.circle.cy = cy;
                        shapes[shape_count].params.circle.radius = r;
                        shape_count++;
                        canvas_render_shapes(&canvas, shapes, shape_count);
                        show_message(menu_win, 8, 2, "Circle added!", 3);
                    } else {
                        show_message(menu_win, 8, 2, "Error: Shapes limit reached!", 5);
                    }
                } else {
                    show_message(menu_win, 8, 2, "Operation cancelled.", 5);
                }
            } else if (highlight == 3) { // Add Triangle
                clear_menu_top_for_prompt(menu_win, "Add Triangle");
                int x1 = 0, y1 = 0, x2 = 0, y2 = 0, x3 = 0, y3 = 0;
                if (read_int(menu_win, 3, 2, "x1 (0-59): ", &x1) &&
                    read_int(menu_win, 4, 2, "y1 (0-19): ", &y1) &&
                    read_int(menu_win, 5, 2, "x2 (0-59): ", &x2) &&
                    read_int(menu_win, 6, 2, "y2 (0-19): ", &y2) &&
                    read_int(menu_win, 7, 2, "x3 (0-59): ", &x3) &&
                    read_int(menu_win, 8, 2, "y3 (0-19): ", &y3)) {
                    
                    if (shape_count < 100) {
                        shapes[shape_count].id = next_id++;
                        shapes[shape_count].type = SHAPE_TRIANGLE;
                        shapes[shape_count].params.triangle.x1 = x1;
                        shapes[shape_count].params.triangle.y1 = y1;
                        shapes[shape_count].params.triangle.x2 = x2;
                        shapes[shape_count].params.triangle.y2 = y2;
                        shapes[shape_count].params.triangle.x3 = x3;
                        shapes[shape_count].params.triangle.y3 = y3;
                        shape_count++;
                        canvas_render_shapes(&canvas, shapes, shape_count);
                        show_message(menu_win, 9, 2, "Triangle added!", 3);
                    } else {
                        show_message(menu_win, 9, 2, "Error: Shapes limit reached!", 5);
                    }
                } else {
                    show_message(menu_win, 9, 2, "Operation cancelled.", 5);
                }
            } else if (highlight == 4) { // Modify Shape
                clear_menu_top_for_prompt(menu_win, "Modify Shape");
                int target_id = 0;
                if (read_int(menu_win, 4, 2, "Enter Shape ID: ", &target_id)) {
                    int index = -1;
                    for (int i = 0; i < shape_count; ++i) {
                        if (shapes[i].id == target_id) {
                            index = i;
                            break;
                        }
                    }
                    
                    if (index == -1) {
                        show_message(menu_win, 6, 2, "Error: ID not found!", 5);
                    } else {
                        Shape *s = &shapes[index];
                        clear_menu_top_for_prompt(menu_win, "Modify Shape Params");
                        
                        if (s->type == SHAPE_LINE) {
                            int nx1, ny1, nx2, ny2;
                            if (read_int_default(menu_win, 4, 2, "x1", s->params.line.x1, &nx1) &&
                                read_int_default(menu_win, 5, 2, "y1", s->params.line.y1, &ny1) &&
                                read_int_default(menu_win, 6, 2, "x2", s->params.line.x2, &nx2) &&
                                read_int_default(menu_win, 7, 2, "y2", s->params.line.y2, &ny2)) {
                                s->params.line.x1 = nx1;
                                s->params.line.y1 = ny1;
                                s->params.line.x2 = nx2;
                                s->params.line.y2 = ny2;
                                canvas_render_shapes(&canvas, shapes, shape_count);
                                show_message(menu_win, 9, 2, "Line modified!", 3);
                            } else {
                                show_message(menu_win, 9, 2, "Modification cancelled.", 5);
                            }
                        } else if (s->type == SHAPE_RECTANGLE) {
                            int nrx, nry, nrw, nrh;
                            if (read_int_default(menu_win, 4, 2, "x", s->params.rect.x, &nrx) &&
                                read_int_default(menu_win, 5, 2, "y", s->params.rect.y, &nry) &&
                                read_int_default(menu_win, 6, 2, "width", s->params.rect.width, &nrw) &&
                                read_int_default(menu_win, 7, 2, "height", s->params.rect.height, &nrh)) {
                                
                                if (nrw <= 0 || nrh <= 0) {
                                    show_message(menu_win, 9, 2, "Error: Size must be > 0", 5);
                                } else {
                                    s->params.rect.x = nrx;
                                    s->params.rect.y = nry;
                                    s->params.rect.width = nrw;
                                    s->params.rect.height = nrh;
                                    canvas_render_shapes(&canvas, shapes, shape_count);
                                    show_message(menu_win, 9, 2, "Rectangle modified!", 3);
                                }
                            } else {
                                show_message(menu_win, 9, 2, "Modification cancelled.", 5);
                            }
                        } else if (s->type == SHAPE_CIRCLE) {
                            int ncx, ncy, nr;
                            if (read_int_default(menu_win, 4, 2, "cx", s->params.circle.cx, &ncx) &&
                                read_int_default(menu_win, 5, 2, "cy", s->params.circle.cy, &ncy) &&
                                read_int_default(menu_win, 6, 2, "radius", s->params.circle.radius, &nr)) {
                                
                                if (nr < 0) {
                                    show_message(menu_win, 8, 2, "Error: Radius must be >= 0", 5);
                                } else {
                                    s->params.circle.cx = ncx;
                                    s->params.circle.cy = ncy;
                                    s->params.circle.radius = nr;
                                    canvas_render_shapes(&canvas, shapes, shape_count);
                                    show_message(menu_win, 8, 2, "Circle modified!", 3);
                                }
                            } else {
                                show_message(menu_win, 8, 2, "Modification cancelled.", 5);
                            }
                        } else if (s->type == SHAPE_TRIANGLE) {
                            int nx1, ny1, nx2, ny2, nx3, ny3;
                            if (read_int_default(menu_win, 3, 2, "x1", s->params.triangle.x1, &nx1) &&
                                read_int_default(menu_win, 4, 2, "y1", s->params.triangle.y1, &ny1) &&
                                read_int_default(menu_win, 5, 2, "x2", s->params.triangle.x2, &nx2) &&
                                read_int_default(menu_win, 6, 2, "y2", s->params.triangle.y2, &ny2) &&
                                read_int_default(menu_win, 7, 2, "x3", s->params.triangle.x3, &nx3) &&
                                read_int_default(menu_win, 8, 2, "y3", s->params.triangle.y3, &ny3)) {
                                
                                s->params.triangle.x1 = nx1;
                                s->params.triangle.y1 = ny1;
                                s->params.triangle.x2 = nx2;
                                s->params.triangle.y2 = ny2;
                                s->params.triangle.x3 = nx3;
                                s->params.triangle.y3 = ny3;
                                canvas_render_shapes(&canvas, shapes, shape_count);
                                show_message(menu_win, 9, 2, "Triangle modified!", 3);
                            } else {
                                show_message(menu_win, 9, 2, "Modification cancelled.", 5);
                            }
                        }
                    }
                } else {
                    show_message(menu_win, 6, 2, "Operation cancelled.", 5);
                }
            } else if (highlight == 5) { // Delete Shape
                clear_menu_top_for_prompt(menu_win, "Delete Shape");
                int target_id = 0;
                if (read_int(menu_win, 4, 2, "Enter Shape ID: ", &target_id)) {
                    int index = -1;
                    for (int i = 0; i < shape_count; ++i) {
                        if (shapes[i].id == target_id) {
                            index = i;
                            break;
                        }
                    }
                    
                    if (index == -1) {
                        show_message(menu_win, 6, 2, "Error: ID not found!", 5);
                    } else {
                        for (int i = index; i < shape_count - 1; ++i) {
                            shapes[i] = shapes[i + 1];
                        }
                        shape_count--;
                        canvas_render_shapes(&canvas, shapes, shape_count);
                        show_message(menu_win, 6, 2, "Shape deleted successfully!", 3);
                    }
                } else {
                    show_message(menu_win, 6, 2, "Operation cancelled.", 5);
                }
            } else if (highlight == 6) { // Clear Canvas
                shape_count = 0;
                canvas_render_shapes(&canvas, shapes, shape_count);
                clear_menu_top_for_prompt(menu_win, "Clear Canvas");
                show_message(menu_win, 4, 2, "All shapes cleared!", 3);
            } else if (highlight == 7) { // Exit
                break;
            }
        }
    }

    // Clean up windows and end ncurses mode
    delwin(canvas_win);
    delwin(menu_win);
    endwin();

    return 0;
}
