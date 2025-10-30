/*
 * Wireframe Cube — Black BG + Animated Ombré Edges
 * Build (MinGW on Windows):
 *   g++ OGL02Animation.cpp -std=c++17 -lfreeglut -lopengl32 -lglu32 -o cube_ombre.exe
 */

#include <windows.h>   // for MS Windows
#include <GL/glut.h>   // GLUT (gl.h, glu.h)
#include <cmath>

/* Globals */
char   title[]     = "Wire Cube — Animated Ombré (Black BG)";
GLfloat angleCube  = 0.0f;   // rotational angle for cube
int    refreshMills = 15;    // refresh interval (ms)
float  hueShift    = 0.0f;   // global hue phase [0,1), animates colors

/* ---------- HSV -> RGB helper ---------- */
static inline void hsv2rgb(float h, float s, float v, float& r, float& g, float& b) {
    // h in [0,1), s,v in [0,1]
    float H = h * 6.0f;
    int   i = (int)floorf(H);
    float f = H - i;
    float p = v * (1.0f - s);
    float q = v * (1.0f - s * f);
    float t = v * (1.0f - s * (1.0f - f));
    switch (i % 6) {
        case 0: r=v; g=t; b=p; break;
        case 1: r=q; g=v; b=p; break;
        case 2: r=p; g=v; b=t; break;
        case 3: r=p; g=q; b=v; break;
        case 4: r=t; g=p; b=v; break;
        case 5: r=v; g=p; b=q; break;
    }
}
static inline float fractf(float x) { return x - floorf(x); }

/* Per-vertex color (animated):
   Map each vertex sign pattern to one of 8 base hues, then add hueShift. */
static inline void colorForVertex(float x, float y, float z) {
    int code =
        (x > 0.0f ? 1 : 0) +
        (y > 0.0f ? 2 : 0) +
        (z > 0.0f ? 4 : 0);
    float base = code / 8.0f;                 // 8 evenly spaced hues
    float h = fractf(base + hueShift);        // animate by shifting hue over time
    float r,g,b; hsv2rgb(h, 1.0f, 1.0f, r,g,b);
    glColor3f(r,g,b);
}

/* Initialize OpenGL */
void initGL() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);  // BLACK background
    glClearDepth(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);              // nicer wireframe
    glLineWidth(2.0f);

    glShadeModel(GL_SMOOTH);               // interpolate vertex colors (ombré)
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
}

/* Draw a wireframe cube with per-vertex color (ombré edges). */
void drawWireCube(float s = 1.0f) {
    const float x = s, y = s, z = s;

    // Top (y = +s)
    glBegin(GL_LINE_LOOP);
        colorForVertex( x,  y, -z); glVertex3f( x,  y, -z);
        colorForVertex(-x,  y, -z); glVertex3f(-x,  y, -z);
        colorForVertex(-x,  y,  z); glVertex3f(-x,  y,  z);
        colorForVertex( x,  y,  z); glVertex3f( x,  y,  z);
    glEnd();

    // Bottom (y = -s)
    glBegin(GL_LINE_LOOP);
        colorForVertex( x, -y,  z); glVertex3f( x, -y,  z);
        colorForVertex(-x, -y,  z); glVertex3f(-x, -y,  z);
        colorForVertex(-x, -y, -z); glVertex3f(-x, -y, -z);
        colorForVertex( x, -y, -z); glVertex3f( x, -y, -z);
    glEnd();

    // Front (z = +s)
    glBegin(GL_LINE_LOOP);
        colorForVertex( x,  y,  z); glVertex3f( x,  y,  z);
        colorForVertex(-x,  y,  z); glVertex3f(-x,  y,  z);
        colorForVertex(-x, -y,  z); glVertex3f(-x, -y,  z);
        colorForVertex( x, -y,  z); glVertex3f( x, -y,  z);
    glEnd();

    // Back (z = -s)
    glBegin(GL_LINE_LOOP);
        colorForVertex( x, -y, -z); glVertex3f( x, -y, -z);
        colorForVertex(-x, -y, -z); glVertex3f(-x, -y, -z);
        colorForVertex(-x,  y, -z); glVertex3f(-x,  y, -z);
        colorForVertex( x,  y, -z); glVertex3f( x,  y, -z);
    glEnd();

    // Left (x = -s)
    glBegin(GL_LINE_LOOP);
        colorForVertex(-x,  y,  z); glVertex3f(-x,  y,  z);
        colorForVertex(-x,  y, -z); glVertex3f(-x,  y, -z);
        colorForVertex(-x, -y, -z); glVertex3f(-x, -y, -z);
        colorForVertex(-x, -y,  z); glVertex3f(-x, -y,  z);
    glEnd();

    // Right (x = +s)
    glBegin(GL_LINE_LOOP);
        colorForVertex( x,  y, -z); glVertex3f( x,  y, -z);
        colorForVertex( x,  y,  z); glVertex3f( x,  y,  z);
        colorForVertex( x, -y,  z); glVertex3f( x, -y,  z);
        colorForVertex( x, -y, -z); glVertex3f( x, -y, -z);
    glEnd();
}

/* Display callback */
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);

    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -5.0f);          // Move into view
    glRotatef(angleCube, 1.0f, 1.0f, 1.0f);   // Rotate about (1,1,1)
    drawWireCube(1.0f);

    glutSwapBuffers();

    // Animate rotation and color
    angleCube -= 0.15f;
    hueShift += 0.005f;           // tweak for faster/slower color cycling
    if (hueShift >= 1.0f) hueShift -= 1.0f;
}

/* Timer callback */
void timer(int) {
    glutPostRedisplay();
    glutTimerFunc(refreshMills, timer, 0);
}

/* Reshape callback */
void reshape(GLsizei width, GLsizei height) {
    if (height == 0) height = 1;
    GLfloat aspect = (GLfloat)width / (GLfloat)height;

    glViewport(0, 0, width, height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, aspect, 0.1f, 100.0f);
}

/* Main */
int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(640, 480);
    glutInitWindowPosition(50, 50);
    glutCreateWindow(title);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutTimerFunc(0, timer, 0);

    initGL();
    glutMainLoop();
    return 0;
}
