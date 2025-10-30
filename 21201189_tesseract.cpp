// Rotating 4D Tesseract (GLUT / OpenGL, single file) — OMBRÉ EDGE COLORS (no axes)
// Build (MinGW on Windows):
//   g++ tesseract.cpp -lfreeglut -lopengl32 -lglu32 -o tesseract.exe
// Controls:
//   Space = pause/resume
//   R     = reset rotation
//   [ / ] = slower / faster
//   1..6  = toggle individual rotation planes (XY, XZ, XW, YZ, YW, ZW)
//   Esc   = quit

#include <windows.h>
#include <GL/glut.h>
#include <cmath>
#include <vector>
#include <utility>
#include <ctime>

// ---------- Math helpers ----------
struct Vec3 { float x,y,z; };
struct Vec4 { float x,y,z,w; };

static inline Vec4 rotPlane(const Vec4& v, int a, int b, float ang) {
    // Rotate in the plane spanned by axes a,b (0:X,1:Y,2:Z,3:W)
    float c = std::cos(ang), s = std::sin(ang);
    float comp[4] = {v.x, v.y, v.z, v.w};
    float ua = comp[a], ub = comp[b];
    comp[a] = c*ua - s*ub;
    comp[b] = s*ua + c*ub;
    return {comp[0], comp[1], comp[2], comp[3]};
}

static inline Vec3 project4Dto3D(const Vec4& v, float wEye) {
    // 4D perspective: eye on +W axis at w = wEye
    // scale = wEye / (wEye - w)
    float denom = (wEye - v.w);
    if (std::fabs(denom) < 1e-3f) denom = (denom < 0 ? -1e-3f : 1e-3f);
    float s = wEye / denom;
    return { v.x * s, v.y * s, v.z * s };
}

// ---------- Globals ----------
int   gW = 900, gH = 700;
bool  gPaused = false;
float gBaseSpeed = 0.7f;  // global speed multiplier
float gAngles[6] = {0,0,0, 0,0,0};     // XY, XZ, XW, YZ, YW, ZW
bool  gEnabled[6] = {true,true,true, true,true,true};
float gWeye = 3.0f;      // 4D camera position on +W
float gCameraZ = 7.0f;   // 3D camera distance

std::vector<Vec4> gVerts4;                // 16 vertices of tesseract
std::vector<std::pair<int,int>> gEdges;   // 32 edges (pairs of indices)

// ---------- Init geometry ----------
void buildTesseract() {
    gVerts4.clear(); gEdges.clear();
    // 16 vertices: all sign combinations of (+/-1, +/-1, +/-1, +/-1)
    for (int i=0;i<16;++i) {
        float x = (i&1)? 1.f : -1.f;
        float y = (i&2)? 1.f : -1.f;
        float z = (i&4)? 1.f : -1.f;
        float w = (i&8)? 1.f : -1.f;
        gVerts4.push_back({x,y,z,w});
    }
    // edges connect vertices that differ by exactly one bit
    for (int i=0;i<16;++i) {
        for (int bit=0; bit<4; ++bit) {
            int j = i ^ (1<<bit);
            if (j>i) gEdges.push_back({i,j});
        }
    }
}

// ---------- Frame advance ----------
void updateAngles(float dt) {
    const float s = gBaseSpeed * dt;
    // different rates per plane so motion feels rich
    if (gEnabled[0]) gAngles[0] += s * 1.00f; // XY
    if (gEnabled[1]) gAngles[1] += s * 0.83f; // XZ
    if (gEnabled[2]) gAngles[2] += s * 0.67f; // XW
    if (gEnabled[3]) gAngles[3] += s * 1.20f; // YZ
    if (gEnabled[4]) gAngles[4] += s * 0.91f; // YW
    if (gEnabled[5]) gAngles[5] += s * 1.11f; // ZW
    for (int k=0;k<6;++k) {
        if (gAngles[k] > 1000.0f) gAngles[k] = std::fmod(gAngles[k], 6.2831853f);
    }
}

// ---------- Color helpers (ombré) ----------
static inline void colorFromW(float w, float& r, float& g, float& b) {
    // Map W in [-1,1] to a vivid RGB using phase-shifted sines
    const float TAU = 6.2831853f;
    float t = 0.5f * (w + 1.0f);   // 0..1
    r = 0.6f + 0.4f * std::sin(TAU * (t + 0.00f));
    g = 0.6f + 0.4f * std::sin(TAU * (t + 0.33f));
    b = 0.6f + 0.4f * std::sin(TAU * (t + 0.66f));
}

// ---------- Drawing ----------
static void setNiceGL() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glDisable(GL_LIGHTING);
    glShadeModel(GL_SMOOTH);   // per-vertex color interpolation for ombré lines
    glLineWidth(2.0f);
    glEnable(GL_DEPTH_TEST);
}

static void setProjection() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)gW / (float)gH;
    gluPerspective(60.0, aspect, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(0,0,gCameraZ,  0,0,0,  0,1,0);
}

void renderTesseract() {
    // 1) Rotate all vertices in 4D, then 2) project to 3D
    std::vector<Vec3> v3(gVerts4.size());
    std::vector<float> wvals(gVerts4.size());

    for (size_t i=0;i<gVerts4.size();++i) {
        Vec4 v = gVerts4[i];
        // apply 4D rotations in sequence (planes: XY, XZ, XW, YZ, YW, ZW)
        v = rotPlane(v, 0,1, gAngles[0]); // XY
        v = rotPlane(v, 0,2, gAngles[1]); // XZ
        v = rotPlane(v, 0,3, gAngles[2]); // XW
        v = rotPlane(v, 1,2, gAngles[3]); // YZ
        v = rotPlane(v, 1,3, gAngles[4]); // YW
        v = rotPlane(v, 2,3, gAngles[5]); // ZW

        wvals[i] = v.w;
        v3[i] = project4Dto3D(v, gWeye);
    }

    // ----- draw edges with OMBRÉ (per-vertex colors) -----
    glBegin(GL_LINES);
    for (auto &e : gEdges) {
        int a = e.first, b = e.second;

        // color at endpoint A
        float ra,ga,ba; colorFromW(wvals[a], ra,ga,ba);
        glColor3f(ra,ga,ba);
        glVertex3f(v3[a].x, v3[a].y, v3[a].z);

        // color at endpoint B
        float rb,gb,bb; colorFromW(wvals[b], rb,gb,bb);
        glColor3f(rb,gb,bb);
        glVertex3f(v3[b].x, v3[b].y, v3[b].z);
    }
    glEnd();

    // optional: draw 3D points (use their own colors)
    glPointSize(4.0f);
    glBegin(GL_POINTS);
    for (size_t i=0;i<v3.size();++i) {
        float r,g,b; colorFromW(wvals[i], r,g,b);
        glColor3f(r,g,b);
        glVertex3f(v3[i].x, v3[i].y, v3[i].z);
    }
    glEnd();
}

// ---------- GLUT callbacks ----------
void display() {
    glClearColor(0.03f,0.03f,0.06f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    setProjection();
    setNiceGL();

    // (axes removed)
    renderTesseract();

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h==0) h=1;
    gW = w; gH = h;
    glViewport(0,0,w,h);
}

void timer(int) {
    static int prev = glutGet(GLUT_ELAPSED_TIME);
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - prev) / 1000.0f;   // seconds
    prev = now;

    if (!gPaused) updateAngles(dt);

    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

void keyboard(unsigned char key, int, int) {
    switch (key) {
        case 27: std::exit(0); break; // Esc
        case ' ': gPaused = !gPaused; break;
        case 'r': case 'R':
            for (float &a : gAngles) a = 0.0f;
            break;
        case '[': gBaseSpeed = std::max(0.05f, gBaseSpeed - 0.1f); break;
        case ']': gBaseSpeed = std::min(5.0f,  gBaseSpeed + 0.1f); break;
        case '1': gEnabled[0] = !gEnabled[0]; break; // XY
        case '2': gEnabled[1] = !gEnabled[1]; break; // XZ
        case '3': gEnabled[2] = !gEnabled[2]; break; // XW
        case '4': gEnabled[3] = !gEnabled[3]; break; // YZ
        case '5': gEnabled[4] = !gEnabled[4]; break; // YW
        case '6': gEnabled[5] = !gEnabled[5]; break; // ZW
        default: break;
    }
}

// ---------- main ----------
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(gW, gH);
    glutInitWindowPosition(80, 60);
    glutCreateWindow("Rotating 4D Tesseract (GLUT) — Ombre Edges");

    buildTesseract();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(0, timer, 0);

    glutMainLoop();
    return 0;
}
