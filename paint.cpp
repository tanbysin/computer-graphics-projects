#define GL_SILENCE_DEPRECATION

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <vector>
#include <cstdio>
#include <cstdlib>
#include <algorithm>

struct Point {
    float x, y;
};

struct Stroke {
    std::vector<Point> pts;
    float r, g, b;
    float width;
};

struct Color {
    float r, g, b;
};

static std::vector<Stroke> strokes;
static Stroke current;
static bool drawing = false;

static int winW = 800, winH = 600;

// Current drawing color and brush size
static float curR = 1.0f, curG = 0.0f, curB = 0.0f;
static float curWidth = 3.0f;

// Color palette
static Color palette[12] = {
    {1,0,0},        // Red
    {0,1,0},        // Green
    {0,0,1},        // Blue
    {0,0,0},        // Black
    {1,1,0},        // Yellow
    {1,0.5f,0},     // Orange
    {1,0,1},        // Magenta
    {0,1,1},        // Cyan
    {0.6f,0.3f,0},  // Brown
    {1,0.75f,0.8f}, // Pink
    {0.5f,0.5f,0.5f}, // Gray
    {0.8f,0.8f,0.2f}  // Olive
};
static int colorBarHeight = 40; // Height of the color bar

void savePPM(const char* fname) {
    std::vector<unsigned char> pixels(winW * winH * 3);
    glReadPixels(0, 0, winW, winH, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    FILE* f = fopen(fname, "wb");
    if (!f) {
        printf("Failed to open file for saving.\n");
        return;
    }
    fprintf(f, "P6\n%d %d\n255\n", winW, winH);
    for (int y = winH - 1; y >= 0; --y) {
        fwrite(&pixels[y * winW * 3], 1, winW * 3, f);
    }
    fclose(f);
    printf("Saved image as %s\n", fname);
}

void drawColorBar() {
    int boxW = winW / 12;
    for (int i = 0; i < 12; i++) {
        glColor3f(palette[i].r, palette[i].g, palette[i].b);
        glBegin(GL_QUADS);
        glVertex2f(i * boxW, winH - colorBarHeight);
        glVertex2f((i+1) * boxW, winH - colorBarHeight);
        glVertex2f((i+1) * boxW, winH);
        glVertex2f(i * boxW, winH);
        glEnd();
    }
    // Outline
    glColor3f(0,0,0);
    glLineWidth(1);
    glBegin(GL_LINES);
    for (int i = 0; i <= 12; i++) {
        glVertex2f(i * boxW, winH - colorBarHeight);
        glVertex2f(i * boxW, winH);
    }
    glEnd();
}

void display() {
    glClearColor(1, 1, 1, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    // Draw all saved strokes
    for (size_t i = 0; i < strokes.size(); i++) {
        Stroke &s = strokes[i];
        glColor3f(s.r, s.g, s.b);
        glLineWidth(s.width);
        glBegin(GL_LINE_STRIP);
        for (size_t j = 0; j < s.pts.size(); j++) {
            Point &p = s.pts[j];
            glVertex2f(p.x, p.y);
        }
        glEnd();
    }

    // Draw current stroke (while drawing)
    if (drawing && !current.pts.empty()) {
        glColor3f(current.r, current.g, current.b);
        glLineWidth(current.width);
        glBegin(GL_LINE_STRIP);
        for (size_t j = 0; j < current.pts.size(); j++) {
            Point &p = current.pts[j];
            glVertex2f(p.x, p.y);
        }
        glEnd();
    }

    // Draw color bar
    drawColorBar();

    glutSwapBuffers();
}

void reshape(int w, int h) {
    winW = w;
    winH = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, w, 0, h, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void mouse(int button, int state, int x, int y) {
    float fy = (float)(winH - y);
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        // Click in color bar
        if (fy > winH - colorBarHeight) {
            int boxW = winW / 12;
            int idx = x / boxW;
            if (idx >= 0 && idx < 12) {
                curR = palette[idx].r;
                curG = palette[idx].g;
                curB = palette[idx].b;
                printf("Changed color to index %d\n", idx);
            }
            return; // Don't start drawing here
        }
        // Start drawing
        drawing = true;
        current = Stroke();
        current.r = curR;
        current.g = curG;
        current.b = curB;
        current.width = curWidth;
        Point p; p.x = (float)x; p.y = fy;
        current.pts.push_back(p);
    }
    else if (button == GLUT_LEFT_BUTTON && state == GLUT_UP) {
        drawing = false;
        if (!current.pts.empty())
            strokes.push_back(current);
        current.pts.clear();
    }
    glutPostRedisplay();
}

void motion(int x, int y) {
    if (!drawing)
        return;
    float fy = (float)(winH - y);
    Point p; p.x = (float)x; p.y = fy;
    current.pts.push_back(p);
    if (current.pts.size() > 10000)
        current.pts.erase(current.pts.begin());
    glutPostRedisplay();
}

void keyboard(unsigned char key, int, int) {
    switch (key) {
        case 27: case 'q': case 'Q':
            exit(0);
        case 'c': case 'C':
            strokes.clear();
            current.pts.clear();
            printf("Canvas cleared\n");
            break;
        case 'u': case 'U':
            if (!strokes.empty()) {
                strokes.pop_back();
                printf("Undo last stroke\n");
            }
            break;
        case '+':
            curWidth += 1.0f;
            printf("Brush size: %.1f\n", curWidth);
            break;
        case '-':
            curWidth = std::max(1.0f, curWidth - 1.0f);
            printf("Brush size: %.1f\n", curWidth);
            break;
        case 'p':
            savePPM("paint_capture.ppm");
            break;
        default:
            break;
    }
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(winW, winH);
    glutCreateWindow("Simple OpenGL Paint App");

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutKeyboardFunc(keyboard);

    printf("Instructions:\n");
    printf("- Click a color from the top bar to select\n");
    printf("- Click & drag to draw\n");
    printf("- +/- to change brush size\n");
    printf("- c=clear, u=undo, p=save ppm, q=quit\n");

    glutMainLoop();
    return 0;
}
