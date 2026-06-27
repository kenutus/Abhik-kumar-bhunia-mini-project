#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define ROWS 20
#define COLS 60
#define MAX_SHAPES 100

// ANSI Escape Codes for Styling
#define ANSI_RESET      "\033[0m"
#define ANSI_BOLD       "\033[1m"
#define ANSI_RED        "\033[1;31m"
#define ANSI_GREEN      "\033[1;32m"
#define ANSI_YELLOW     "\033[1;33m"
#define ANSI_BLUE       "\033[1;34m"
#define ANSI_CYAN       "\033[1;36m"
#define ANSI_GRAY       "\033[90m"
#define ANSI_WHITE      "\033[1;37m"
#define ANSI_CLEAR_SCR  "\033[H\033[J"

// Shape types
typedef enum {
    SHAPE_LINE,
    SHAPE_RECTANGLE,
    SHAPE_CIRCLE,
    SHAPE_TRIANGLE
} ShapeType;

// Shape structures
typedef struct {
    int x1, y1;
    int x2, y2;
} LineParams;

typedef struct {
    int x1, y1;
    int x2, y2;
} RectParams;

typedef struct {
    int cx, cy;
    int r;
} CircleParams;

typedef struct {
    int x1, y1;
    int x2, y2;
    int x3, y3;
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

// Global State
char canvas[ROWS][COLS];
Shape shapes[MAX_SHAPES];
int shape_count = 0;
int next_shape_id = 1;

// Function Prototypes
void clear_canvas();
void render_all_shapes();
void display_canvas();
void draw_line_pixel(int x, int y);
void draw_line(int x1, int y1, int x2, int y2);
void draw_rectangle(int x1, int y1, int x2, int y2);
void draw_circle_pixel(int cx, int cy, int x, int y);
void draw_circle(int cx, int cy, int r);
void draw_triangle(int x1, int y1, int x2, int y2, int x3, int y3);
int read_int(const char* prompt, int min_val, int max_val);
void add_shape_menu();
void delete_shape_menu();
void show_help();

int main() {
    // Set standard console buffer output mode
#ifdef _WIN32
    // Enable ANSI escape sequence support on Windows consoles
    system("chcp 65001 > nul"); // set UTF-8 encoding for box drawings
#endif

    char input_buf[100];
    int choice;

    while (1) {
        render_all_shapes();
        printf(ANSI_CLEAR_SCR);
        printf(ANSI_BOLD ANSI_CYAN "=== 2D ASCII Graphics Editor ===" ANSI_RESET "\n\n");
        
        display_canvas();

        printf("\n" ANSI_BOLD "Active Shapes: %d/%d" ANSI_RESET "\n", shape_count, MAX_SHAPES);
        for (int i = 0; i < shape_count; i++) {
            Shape s = shapes[i];
            switch (s.type) {
                case SHAPE_LINE:      printf("  [%d] Line: (%d,%d) -> (%d,%d)\n", s.id, s.params.line.x1, s.params.line.y1, s.params.line.x2, s.params.line.y2); break;
                case SHAPE_RECTANGLE: printf("  [%d] Rectangle: TL(%d,%d) -> BR(%d,%d)\n", s.id, s.params.rect.x1, s.params.rect.y1, s.params.rect.x2, s.params.rect.y2); break;
                case SHAPE_CIRCLE:    printf("  [%d] Circle: C(%d,%d), R=%d\n", s.id, s.params.circle.cx, s.params.circle.cy, s.params.circle.r); break;
                case SHAPE_TRIANGLE:  printf("  [%d] Triangle: V1(%d,%d), V2(%d,%d), V3(%d,%d)\n", s.id, s.params.triangle.x1, s.params.triangle.y1, s.params.triangle.x2, s.params.triangle.y2, s.params.triangle.x3, s.params.triangle.y3); break;
            }
        }
        if (shape_count == 0) {
            printf("  (None)\n");
        }

        printf("\n" ANSI_BOLD ANSI_BLUE "Menu Options:" ANSI_RESET "\n");
        printf("  1. Add Shape\n");
        printf("  2. Delete Shape\n");
        printf("  3. Reset Canvas (Delete All)\n");
        printf("  4. Help / Instructions\n");
        printf("  5. Exit\n");

        choice = read_int("\nSelect an option (1-5): ", 1, 5);

        switch (choice) {
            case 1:
                add_shape_menu();
                break;
            case 2:
                delete_shape_menu();
                break;
            case 3:
                shape_count = 0;
                printf(ANSI_GREEN "\nCanvas reset successfully. Press Enter to continue..." ANSI_RESET);
                fgets(input_buf, sizeof(input_buf), stdin);
                break;
            case 4:
                show_help();
                break;
            case 5:
                printf(ANSI_GREEN "\nThank you for using the 2D Graphics Editor. Goodbye!\n" ANSI_RESET);
                exit(0);
            default:
                break;
        }
    }
    return 0;
}

// Canvas Initialization & Rendering
void clear_canvas() {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            canvas[r][c] = '_';
        }
    }
}

void render_all_shapes() {
    clear_canvas();
    for (int i = 0; i < shape_count; i++) {
        Shape s = shapes[i];
        switch (s.type) {
            case SHAPE_LINE:
                draw_line(s.params.line.x1, s.params.line.y1, s.params.line.x2, s.params.line.y2);
                break;
            case SHAPE_RECTANGLE:
                draw_rectangle(s.params.rect.x1, s.params.rect.y1, s.params.rect.x2, s.params.rect.y2);
                break;
            case SHAPE_CIRCLE:
                draw_circle(s.params.circle.cx, s.params.circle.cy, s.params.circle.r);
                break;
            case SHAPE_TRIANGLE:
                draw_triangle(s.params.triangle.x1, s.params.triangle.y1,
                              s.params.triangle.x2, s.params.triangle.y2,
                              s.params.triangle.x3, s.params.triangle.y3);
                break;
        }
    }
}

void display_canvas() {
    // Print column headers (tens digit)
    printf("     ");
    for (int c = 0; c < COLS; c++) {
        if (c % 10 == 0) {
            printf("%d", c / 10);
        } else {
            printf(" ");
        }
    }
    printf("\n     ");
    // Print column headers (units digit)
    for (int c = 0; c < COLS; c++) {
        printf("%d", c % 10);
    }
    printf("\n");

    // Print top border of canvas
    printf("   +");
    for (int c = 0; c < COLS; c++) printf("-");
    printf("+\n");

    // Print rows
    for (int r = 0; r < ROWS; r++) {
        printf("%2d ¦", r);
        for (int c = 0; c < COLS; c++) {
            char ch = canvas[r][c];
            if (ch == '*') {
                printf(ANSI_YELLOW "%c" ANSI_RESET, ch);
            } else {
                printf(ANSI_GRAY "%c" ANSI_RESET, ch);
            }
        }
        printf("¦\n");
    }

    // Print bottom border of canvas
    printf("   +");
    for (int c = 0; c < COLS; c++) printf("-");
    printf("+\n");
}

// Drawing Algorithms
void draw_line_pixel(int x, int y) {
    if (x >= 0 && x < COLS && y >= 0 && y < ROWS) {
        canvas[y][x] = '*';
    }
}

// Bresenham's Line Algorithm
void draw_line(int x1, int y1, int x2, int y2) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (1) {
        draw_line_pixel(x1, y1);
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

// Rectangle Drawing Function
void draw_rectangle(int x1, int y1, int x2, int y2) {
    int min_x = (x1 < x2) ? x1 : x2;
    int max_x = (x1 > x2) ? x1 : x2;
    int min_y = (y1 < y2) ? y1 : y2;
    int max_y = (y1 > y2) ? y1 : y2;

    // Draw horizontal borders
    for (int c = min_x; c <= max_x; c++) {
        if (c >= 0 && c < COLS) {
            if (min_y >= 0 && min_y < ROWS) canvas[min_y][c] = '*';
            if (max_y >= 0 && max_y < ROWS) canvas[max_y][c] = '*';
        }
    }
    // Draw vertical borders
    for (int r = min_y; r <= max_y; r++) {
        if (r >= 0 && r < ROWS) {
            if (min_x >= 0 && min_x < COLS) canvas[r][min_x] = '*';
            if (max_x >= 0 && max_x < COLS) canvas[r][max_x] = '*';
        }
    }
}

void draw_circle_pixel(int cx, int cy, int x, int y) {
    int px[] = {cx + x, cx - x, cx + x, cx - x, cx + y, cx - y, cx + y, cx - y};
    int py[] = {cy + y, cy + y, cy - y, cy - y, cy + x, cy + x, cy - x, cy - x};
    for (int i = 0; i < 8; i++) {
        if (px[i] >= 0 && px[i] < COLS && py[i] >= 0 && py[i] < ROWS) {
            canvas[py[i]][px[i]] = '*';
        }
    }
}

// Midpoint/Bresenham's Circle Algorithm
void draw_circle(int cx, int cy, int r) {
    int x = 0;
    int y = r;
    int d = 3 - 2 * r;
    draw_circle_pixel(cx, cy, x, y);
    while (y >= x) {
        x++;
        if (d > 0) {
            y--;
            d = d + 4 * (x - y) + 10;
        } else {
            d = d + 4 * x + 6;
        }
        draw_circle_pixel(cx, cy, x, y);
    }
}

// Triangle Drawing Function (reuses draw_line)
void draw_triangle(int x1, int y1, int x2, int y2, int x3, int y3) {
    draw_line(x1, y1, x2, y2);
    draw_line(x2, y2, x3, y3);
    draw_line(x3, y3, x1, y1);
}

// Robust input reader with bounds checking
int read_int(const char* prompt, int min_val, int max_val) {
    int val;
    char buffer[100];
    while (1) {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            continue;
        }
        // Remove trailing newline character
        buffer[strcspn(buffer, "\n")] = 0;

        char* endptr;
        long parsed = strtol(buffer, &endptr, 10);
        
        // Check if parsing failed (non-integer characters or empty)
        if (endptr == buffer || *endptr != '\0') {
            printf(ANSI_RED "Invalid input. Please enter an integer." ANSI_RESET "\n");
            continue;
        }
        // Check bounds
        if (parsed < min_val || parsed > max_val) {
            printf(ANSI_RED "Value out of range [%d, %d]. Please try again." ANSI_RESET "\n", min_val, max_val);
            continue;
        }
        val = (int)parsed;
        break;
    }
    return val;
}

// Interactive Shape Creation Submenus
void add_shape_menu() {
    if (shape_count >= MAX_SHAPES) {
        char buf[10];
        printf(ANSI_RED "\nMaximum shape count reached (%d). Delete some shapes first.\n" ANSI_RESET, MAX_SHAPES);
        printf("Press Enter to continue...");
        fgets(buf, sizeof(buf), stdin);
        return;
    }

    printf(ANSI_CLEAR_SCR);
    printf(ANSI_BOLD ANSI_CYAN "=== Add a New Shape ===" ANSI_RESET "\n\n");
    printf("Choose shape type:\n");
    printf("  1. Line\n");
    printf("  2. Rectangle\n");
    printf("  3. Circle\n");
    printf("  4. Triangle\n");
    printf("  5. Cancel\n");

    int type_choice = read_int("\nSelect type (1-5): ", 1, 5);
    if (type_choice == 5) return;

    Shape new_shape;
    new_shape.id = next_shape_id;

    if (type_choice == 1) {
        new_shape.type = SHAPE_LINE;
        printf("\n" ANSI_BOLD "Drawing a Line:" ANSI_RESET "\n");
        new_shape.params.line.x1 = read_int("  Start X (0-59): ", 0, COLS - 1);
        new_shape.params.line.y1 = read_int("  Start Y (0-19): ", 0, ROWS - 1);
        new_shape.params.line.x2 = read_int("  End X (0-59): ", 0, COLS - 1);
        new_shape.params.line.y2 = read_int("  End Y (0-19): ", 0, ROWS - 1);
    } 
    else if (type_choice == 2) {
        new_shape.type = SHAPE_RECTANGLE;
        printf("\n" ANSI_BOLD "Drawing a Rectangle:" ANSI_RESET "\n");
        new_shape.params.rect.x1 = read_int("  Top-Left X (0-59): ", 0, COLS - 1);
        new_shape.params.rect.y1 = read_int("  Top-Left Y (0-19): ", 0, ROWS - 1);
        new_shape.params.rect.x2 = read_int("  Bottom-Right X (0-59): ", 0, COLS - 1);
        new_shape.params.rect.y2 = read_int("  Bottom-Right Y (0-19): ", 0, ROWS - 1);
    } 
    else if (type_choice == 3) {
        new_shape.type = SHAPE_CIRCLE;
        printf("\n" ANSI_BOLD "Drawing a Circle:" ANSI_RESET "\n");
        new_shape.params.circle.cx = read_int("  Center X (0-59): ", 0, COLS - 1);
        new_shape.params.circle.cy = read_int("  Center Y (0-19): ", 0, ROWS - 1);
        
        // Find max safe radius to prevent drawing entirely offscreen (or let them draw offscreen but constrain reasonably)
        new_shape.params.circle.r = read_int("  Radius (1-30): ", 1, 30);
    } 
    else if (type_choice == 4) {
        new_shape.type = SHAPE_TRIANGLE;
        printf("\n" ANSI_BOLD "Drawing a Triangle:" ANSI_RESET "\n");
        new_shape.params.triangle.x1 = read_int("  Vertex 1 X (0-59): ", 0, COLS - 1);
        new_shape.params.triangle.y1 = read_int("  Vertex 1 Y (0-19): ", 0, ROWS - 1);
        new_shape.params.triangle.x2 = read_int("  Vertex 2 X (0-59): ", 0, COLS - 1);
        new_shape.params.triangle.y2 = read_int("  Vertex 2 Y (0-19): ", 0, ROWS - 1);
        new_shape.params.triangle.x3 = read_int("  Vertex 3 X (0-59): ", 0, COLS - 1);
        new_shape.params.triangle.y3 = read_int("  Vertex 3 Y (0-19): ", 0, ROWS - 1);
    }

    shapes[shape_count++] = new_shape;
    next_shape_id++;
    
    char dummy[10];
    printf(ANSI_GREEN "\nShape added successfully! Press Enter to return..." ANSI_RESET);
    fgets(dummy, sizeof(dummy), stdin);
}

// Deletion Interface
void delete_shape_menu() {
    char input_buf[10];
    if (shape_count == 0) {
        printf(ANSI_RED "\nNo shapes to delete. Press Enter to continue..." ANSI_RESET);
        fgets(input_buf, sizeof(input_buf), stdin);
        return;
    }

    printf("\n" ANSI_BOLD "Delete a Shape:" ANSI_RESET "\n");
    int target_id = read_int("Enter Shape ID to delete: ", 1, 9999);

    // Find shape position
    int found_index = -1;
    for (int i = 0; i < shape_count; i++) {
        if (shapes[i].id == target_id) {
            found_index = i;
            break;
        }
    }

    if (found_index == -1) {
        printf(ANSI_RED "Shape ID [%d] not found. Press Enter to continue..." ANSI_RESET, target_id);
        fgets(input_buf, sizeof(input_buf), stdin);
        return;
    }

    // Shift remaining shapes left
    for (int i = found_index; i < shape_count - 1; i++) {
        shapes[i] = shapes[i + 1];
    }
    shape_count--;

    printf(ANSI_GREEN "Shape ID [%d] successfully deleted! Press Enter to continue..." ANSI_RESET, target_id);
    fgets(input_buf, sizeof(input_buf), stdin);
}

// Instruction Manual
void show_help() {
    char input_buf[10];
    printf(ANSI_CLEAR_SCR);
    printf(ANSI_BOLD ANSI_CYAN "=== Help & Reference Manual ===" ANSI_RESET "\n\n");
    printf(ANSI_BOLD "1. Coordinate System:" ANSI_RESET "\n");
    printf("   - Origin (0,0) is at the Top-Left corner of the canvas.\n");
    printf("   - X coordinates run horizontally (columns): 0 to %d.\n", COLS - 1);
    printf("   - Y coordinates run vertically (rows): 0 to %d.\n", ROWS - 1);
    printf("   - Grid headers show column numbers (vertical alignment) and row numbers for precise placement.\n\n");
    printf(ANSI_BOLD "2. Active Shapes:" ANSI_RESET "\n");
    printf("   - Active shapes are drawn with yellow asterisks (" ANSI_YELLOW "*" ANSI_RESET ") on a dark gray background (" ANSI_GRAY "_" ANSI_RESET ").\n");
    printf("   - Each shape is assigned a unique ID when created, shown below the canvas.\n");
    printf("   - You can delete shapes by selecting Option 2 and typing their ID.\n\n");
    printf(ANSI_BOLD "3. Algorithms Used:" ANSI_RESET "\n");
    printf("   - " ANSI_BOLD "Line:" ANSI_RESET " Bresenham's Integer Line Algorithm.\n");
    printf("   - " ANSI_BOLD "Rectangle:" ANSI_RESET " Standard hollow coordinate boundary drawing.\n");
    printf("   - " ANSI_BOLD "Circle:" ANSI_RESET " Midpoint/Bresenham's Circle Drawing Algorithm (8-way symmetry).\n");
    printf("   - " ANSI_BOLD "Triangle:" ANSI_RESET " Three connected Bresenham line segments.\n\n");
    printf("Press Enter to return to main menu...");
    fgets(input_buf, sizeof(input_buf), stdin);
}
