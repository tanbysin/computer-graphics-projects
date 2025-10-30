

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <ctime>


int winW = 640, winH = 480;
const int FPS_MS = 16; // ~60 FPS


const int MARGIN = 20; 
int leftX, rightX, bottomY, topY; 


float ballX, ballY;        // center (px)
float ballVX = 4.0f;       // px per frame
float ballVY = 3.0f;       // px per frame
float ballR  = 28.0f;      // radius (px)


float br=1, bg=1, bb=1;    // boundary color
float ballColor1[3];       // First gradient color for the ball
float ballColor2[3];       // Second gradient color for the ball
int consecHits = 0;         // grow after 3 consecutive hits
int totalHits  = 0;         // shrink after 5 total, reset both


void updateLimits() {
    leftX   = MARGIN + (int)std::ceil(ballR);
    rightX  = winW - MARGIN - (int)std::ceil(ballR);
    bottomY = MARGIN + (int)std::ceil(ballR);
    topY    = winH - MARGIN - (int)std::ceil(ballR);
    
    if (ballX < leftX) ballX = (float)leftX;
    if (ballX > rightX) ballX = (float)rightX;
    if (ballY < bottomY) ballY = (float)bottomY;
    if (ballY > topY) ballY = (float)topY;
}

void randomBoundaryColor() {
    br = (float)rand() / RAND_MAX;
    bg = (float)rand() / RAND_MAX;
    bb = (float)rand() / RAND_MAX;
}

void randomBallColors() {
   
    ballColor1[0] = (float)rand() / RAND_MAX;
    ballColor1[1] = (float)rand() / RAND_MAX;
    ballColor1[2] = (float)rand() / RAND_MAX;

  
    ballColor2[0] = (float)rand() / RAND_MAX;
    ballColor2[1] = (float)rand() / RAND_MAX;
    ballColor2[2] = (float)rand() / RAND_MAX;
}


void drawBoundary() {
    glLineWidth(2.0f);
    glColor3f(br, bg, bb);
    glBegin(GL_LINE_LOOP);
        glVertex2i(MARGIN, MARGIN);
        glVertex2i(winW - MARGIN, MARGIN);
        glVertex2i(winW - MARGIN, winH - MARGIN);
        glVertex2i(MARGIN, winH - MARGIN);
    glEnd();
}

void drawGradientBall(float cx, float cy, float r) {
    const int SEG = 72;
    glBegin(GL_TRIANGLE_FAN);
        
        glColor3fv(ballColor1);
        glVertex2f(cx, cy);
        for (int i = 0; i <= SEG; ++i) {
            float a = (float)i * 2.0f * 3.1415926535f / SEG;
            float x = cx + std::cos(a) * r;
            float y = cy + std::sin(a) * r;
            
            glColor3fv(ballColor2);
            glVertex2f(x, y);
        }
    glEnd();
}

void drawText(float x, float y, const char* s) {
    glRasterPos2f(x, y);
    while (*s) glutBitmapCharacter(GLUT_BITMAP_9_BY_15, *s++);
}


void handleCollisionAndCounters() {
    bool collided = false;

    if (ballX > rightX)  { ballX = (float)rightX;  ballVX = -std::fabs(ballVX); collided = true; }
    if (ballX < leftX)   { ballX = (float)leftX;   ballVX =  std::fabs(ballVX); collided = true; }
    if (ballY > topY)    { ballY = (float)topY;    ballVY = -std::fabs(ballVY); collided = true; }
    if (ballY < bottomY) { ballY = (float)bottomY; ballVY =  std::fabs(ballVY); collided = true; }

    if (collided) {
        randomBoundaryColor();
        randomBallColors(); 
        consecHits++;
        totalHits++;

        if (consecHits == 3) {          
            ballR *= 1.05f;
            updateLimits();
        }
        if (totalHits == 5) {           
            ballR *= 0.95f;
            updateLimits();
            consecHits = 0;
            totalHits  = 0;
        }
    }
}


void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    drawBoundary();
    drawGradientBall(ballX, ballY, ballR);

    // HUD
    char buf[128];
    std::snprintf(buf, sizeof(buf), "Consecutive: %d  Total: %d  Radius(px): %.1f",
                  consecHits, totalHits, ballR);
    glColor3f(1,1,1);
    drawText(10, winH - 18, buf);

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    winW = w; winH = h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    
    gluOrtho2D(0, w, 0, h);

    updateLimits();
}

void timer(int) {
    ballX += ballVX;
    ballY += ballVY;
    handleCollisionAndCounters();
    glutPostRedisplay();
    glutTimerFunc(FPS_MS, timer, 0);
}

int main(int argc, char** argv) {
    srand(time(0)); 
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE);
    glutInitWindowSize(winW, winH);
    glutInitWindowPosition(50, 50);
    glutCreateWindow("Bouncing Ball (Mac)");
    glClearColor(0, 0, 0, 1);

    // start ball in middle
    ballX = winW * 0.5f;
    ballY = winH * 0.5f;
    updateLimits();
    randomBallColors(); 

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutTimerFunc(0, timer, 0);
    glutMainLoop();
    return 0;
}