// AnalogClock_DarkCard_OmbreColor_CW_Realtime_FIXED.cpp
// Black background • rounded dark card • colorful animated ombré bezel & ticks
// Real-time (local) analog hands aligned with digital time; continuous repaint
// FreeGLUT-friendly (no glutSetOption), portable fullscreen

#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/glut.h>
#include <cmath>
#include <ctime>
#include <chrono>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cstring>   // strlen

// ---------- Config ----------
static int   winW = 1280, winH = 900;
static float faceRadius     = 0.62f;
static float pendulumLen    = 0.45f;
static float pendulumAmpDeg = 18.0f;
static float pendulumPeriod = 2.0f;
static bool  showNumerals   = true;
static bool  wantSmooth     = true;
static bool  wantMSAA       = true;
static bool  ombreEnabled   = true;    // colorful by default
static bool  sweepSeconds   = true;    // 'T' toggles sweep (true) vs tick (false)

// Card (rounded box)
static float cardW = 1.80f, cardH = 1.40f, cardR = 0.12f;

// Fullscreen state
static int  prevX = 100, prevY = 100, prevW = winW, prevH = winH;
static bool isFullscreen = false;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ---------- Prototypes ----------
void drawTextBitmap(float x, float y, const std::string& s, void* font = GLUT_BITMAP_HELVETICA_18);
void drawTextShadowed(float x, float y, const std::string& s, void* font = GLUT_BITMAP_HELVETICA_18,
                      float ox = 0.003f, float oy = -0.003f);
void idle();

// ---------- Utils ----------
float aspectX(){ float a=(float)winW/(float)winH; return a>=1.0f? a:1.0f; }
float aspectY(){ float a=(float)winW/(float)winH; return a>=1.0f? 1.0f:1.0f/a; }

void setOrtho(){
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    float a=(float)winW/(float)winH;
    if(a>=1.0f) glOrtho(-a,a,-1,1,-1,1);
    else        glOrtho(-1,1,-1.0f/a,1.0f/a,-1,1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
}

void drawLine(float x1,float y1,float x2,float y2,float w){
    glLineWidth(w); glBegin(GL_LINES); glVertex2f(x1,y1); glVertex2f(x2,y2); glEnd();
}
void drawRect(float x1,float y1,float x2,float y2){
    glBegin(GL_QUADS); glVertex2f(x1,y1); glVertex2f(x2,y1); glVertex2f(x2,y2); glVertex2f(x1,y2); glEnd();
}
void drawDisk(float cx,float cy,float r,int seg,float R,float G,float B,float A=1.0f){
    glColor4f(R,G,B,A); glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    for(int i=0;i<=seg;i++){ float th=2.0f*(float)M_PI*(float)i/(float)seg;
        glVertex2f(cx+r*std::cos(th), cy+r*std::sin(th)); }
    glEnd();
}

// Rounded-rectangle helpers
void drawArcFilled(float cx,float cy,float r,float a0,float a1,int seg,float R,float G,float B,float A=1.0f){
    glColor4f(R,G,B,A);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx,cy);
    for(int i=0;i<=seg;i++){
        float t = (float)i/(float)seg;
        float ang = a0 + t*(a1-a0);
        glVertex2f(cx + r*std::cos(ang), cy + r*std::sin(ang));
    }
    glEnd();
}
void drawRoundedRectFilled(float x1,float y1,float x2,float y2,float r,int seg,
                           float R,float G,float B,float A=1.0f){
    glColor4f(R,G,B,A);
    drawRect(x1+r, y1,   x2-r, y2);
    drawRect(x1,   y1+r, x2,   y2-r);
    drawArcFilled(x1+r, y1+r, r, (float)M_PI, (float)M_PI*1.5f, seg, R,G,B,A);
    drawArcFilled(x2-r, y1+r, r, (float)M_PI*1.5f, (float)M_PI*2.0f, seg, R,G,B,A);
    drawArcFilled(x2-r, y2-r, r, 0.0f, (float)M_PI*0.5f, seg, R,G,B,A);
    drawArcFilled(x1+r, y2-r, r, (float)M_PI*0.5f, (float)M_PI, seg, R,G,B,A);
}

// ---------- Text ----------
void drawTextBitmap(float x, float y, const std::string& s, void* font){
    glRasterPos2f(x, y);
    for(unsigned char c: s) glutBitmapCharacter(font, c);
}
void drawTextShadowed(float x,float y,const std::string& s, void* font,
                      float ox, float oy){
    glColor3f(0.0f,0.0f,0.0f);
    drawTextBitmap(x+ox, y+oy, s, font);
    glColor3f(0.92f,0.96f,1.0f);   // light ink on dark
    drawTextBitmap(x, y, s, font);
}

// ---------- Color helpers (HSL -> RGB) ----------
static inline void hsl2rgb(float h,float s,float l,float &r,float &g,float &b){
    auto hue2rgb = [](float p,float q,float t){
        if(t<0) t+=1; if(t>1) t-=1;
        if(t<1.0f/6.0f) return p+(q-p)*6.0f*t;
        if(t<1.0f/2.0f) return q;
        if(t<2.0f/3.0f) return p+(q-p)*(2.0f/3.0f - t)*6.0f;
        return p;
    };
    if(s==0){ r=g=b=l; return; }
    float q = l < 0.5f ? l*(1+s) : l + s - l*s;
    float p = 2*l - q;
    r = hue2rgb(p,q,h + 1.0f/3.0f);
    g = hue2rgb(p,q,h);
    b = hue2rgb(p,q,h - 1.0f/3.0f);
}
void setColorHSL(float h,float s,float l,float a=1.0f){
    float r,g,b; hsl2rgb(h,s,l,r,g,b); glColor4f(r,g,b,a);
}
void setOmbreByAngle(float ang, float t, float sat=0.85f, float light=0.62f, float alpha=1.0f){
    if(!ombreEnabled){ glColor4f(0.25f,0.55f,0.95f,alpha); return; } // fallback blue
    float h = fmodf((ang + (float)M_PI) / (2.0f*(float)M_PI) + 0.06f*t, 1.0f);
    float l = light + 0.06f*std::sin(t*1.7f + ang*2.0f);
    setColorHSL(h, sat, std::clamp(l, 0.45f, 0.80f), alpha);
}

// ---------- Time ----------
struct Now{ int h,m,s,ms, day,mon,year,wday; };
Now getNow(){
    using namespace std::chrono;
    auto now    = system_clock::now();
    auto msAll  = duration_cast<milliseconds>(now.time_since_epoch());
    auto secAll = duration_cast<seconds>(msAll);
    int ms = (int)((msAll - secAll).count());   // 0..999
    std::time_t tt = system_clock::to_time_t(now);
    std::tm* lt = std::localtime(&tt);
    return { lt->tm_hour, lt->tm_min, lt->tm_sec, ms,
             lt->tm_mday, lt->tm_mon+1, lt->tm_year+1900, lt->tm_wday };
}

// ---------- Scene ----------
void drawBlackBackground(){
    float ax=aspectX(), ay=aspectY();
    glBegin(GL_QUADS);
    glColor3f(0.0f,0.0f,0.0f); glVertex2f(-ax, ay);
    glColor3f(0.0f,0.0f,0.0f); glVertex2f( ax, ay);
    glColor3f(0.0f,0.0f,0.0f); glVertex2f( ax,-ay);
    glColor3f(0.0f,0.0f,0.0f); glVertex2f(-ax,-ay);
    glEnd();
    drawDisk(0,0,1.25f*std::min(ax,ay), 220, 1,1,1, 0.06f); // vignette
}

void drawCard(){
    float cx=0.0f, cy=0.05f;
    float halfW = cardW*0.5f, halfH = cardH*0.5f;
    float x1 = cx - halfW, y1 = cy - halfH;
    float x2 = cx + halfW, y2 = cy + halfH;

    drawRoundedRectFilled(x1+0.02f, y1-0.03f, x2+0.02f, y2-0.03f, cardR*1.05f, 28,
                          0.0f,0.0f,0.0f, 0.40f); // shadow
    drawRoundedRectFilled(x1, y1, x2, y2, cardR, 40, 0.08f,0.10f,0.15f, 1.0f); // card
    glColor4f(1,1,1,0.08f);
    drawRoundedRectFilled(x1, y2-0.08f, x2, y2, cardR, 24, 1,1,1,0.08f); // top highlight
    glColor4f(0.45f,0.55f,0.85f, 0.08f);
    drawRoundedRectFilled(x1, y1, x2, y2, cardR, 40, 0.45f,0.55f,0.85f, 0.08f); // border glow
}

void drawFace(){
    float rOut = faceRadius, rMid = rOut*0.94f, rIn = rMid*0.965f;

    glPushMatrix();
    glTranslatef(0.0f, 0.05f, 0.0f); // center on card

    drawDisk(0,0,rOut*1.03f,220, 0,0,0, 0.25f); // outer shadow

    // COLORFUL OMBRÉ BEZEL (clockwise mapping)
    float t = glutGet(GLUT_ELAPSED_TIME)*0.001f;
    glBegin(GL_TRIANGLE_STRIP);
    for(int i=0;i<=480;i++){
        float k=(float)i/480.0f;
        float ang = 2.0f*(float)M_PI*k - (float)M_PI; // -π..π
        float xo = rOut*std::cos(ang), yo = rOut*std::sin(ang);
        float xi = rMid*std::cos(ang), yi = rMid*std::sin(ang);
        setOmbreByAngle(ang, t, 0.98f, 0.72f, 1.0f); glVertex2f(xo,yo);
        setOmbreByAngle(ang, t, 0.90f, 0.58f, 1.0f); glVertex2f(xi,yi);
    }
    glEnd();

    // Inner dial
    drawDisk(0,0, rIn, 260, 0.10f,0.12f,0.18f);
    drawDisk(0,0, rIn, 260, 1.00f,1.00f,1.00f, 0.08f);

    // Ticks (12 at top; advance clockwise)
    for(int i=0;i<60;i++){
        float ang = (float)M_PI*0.5f - i*(float)M_PI/30.0f;
        bool major = (i%5==0);
        float r1 = rIn*0.985f;
        float r2 = rIn*(major?0.85f:0.915f);

        glLineWidth(major? 3.0f : 1.7f);
        glBegin(GL_LINES);
        setOmbreByAngle(ang, t, 0.95f, 0.76f); glVertex2f(std::cos(ang)*r1, std::sin(ang)*r1);
        setOmbreByAngle(ang, t, 0.90f, 0.60f); glVertex2f(std::cos(ang)*r2, std::sin(ang)*r2);
        glEnd();

        if(major){
            setOmbreByAngle(ang, t, 0.95f, 0.76f, 0.35f);
            drawDisk(std::cos(ang)*r2, std::sin(ang)*r2, rIn*0.0055f, 40, 1,1,1,0.35f);
        }
    }

    // Numerals (12 up, clockwise)
    if(showNumerals){
        static const char* nums[]={"12","1","2","3","4","5","6","7","8","9","10","11"};
        float rTxt=rIn*0.77f;
        for(int i=0;i<12;i++){
            float ang=(float)M_PI*0.5f - i*(float)M_PI/6.0f;
            float x=std::cos(ang)*rTxt, y=std::sin(ang)*rTxt - 0.01f;
            float w=0.018f*(float)strlen(nums[i]);
            glColor3f(0,0,0); drawTextBitmap(x-w+0.0025f, y-0.0025f, nums[i], GLUT_BITMAP_HELVETICA_18);
            glColor3f(0.92f,0.96f,1.0f); drawTextBitmap(x-w, y, nums[i], GLUT_BITMAP_HELVETICA_18);
        }
    }

    // Center hub
    drawDisk(0,0, rIn*0.016f, 60, 0.92f,0.96f,1.0f);
    drawDisk(0,0, rIn*0.011f, 60, 0.55f,0.70f,0.95f);

    glPopMatrix();
}

void drawHand(float a,float len,float wB,float wT,float R,float G,float B,float glow=0.0f){
    glPushMatrix();
    glTranslatef(0.0f, 0.05f, 0.0f);
    glRotatef(a*180.0f/(float)M_PI,0,0,1);

    glColor4f(0,0,0,0.40f); // deeper shadow on dark theme
    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(-wB*0.5f,0.00f-0.006f); glVertex2f(wB*0.5f,0.00f-0.006f);
    glVertex2f(-wT*0.5f,len-0.006f);   glVertex2f(wT*0.5f,len-0.006f);
    glEnd();

    glColor3f(R,G,B);
    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(-wB*0.5f,0.00f); glVertex2f(wB*0.5f,0.00f);
    glVertex2f(-wT*0.5f,len);   glVertex2f(wT*0.5f,len);
    glEnd();

    if(glow>0.0f) drawDisk(0.0f,len,wT*1.8f,36,R,G,B,glow);
    glPopMatrix();
}

// ---------- FIXED: Real-time correct hand angles ----------
void drawHands(const Now& n){
    // Smooth vs tick seconds
    float s = sweepSeconds ? (n.s + n.ms/1000.0f) : (float)n.s;
    float m = n.m + s/60.0f;
    float h = (n.h%12) + m/60.0f;

    const float PI = (float)M_PI;

    // 12 o’clock = 0 rad; clockwise = negative rotation
    float aS = -(PI/30.0f)*s;   // seconds
    float aM = -(PI/30.0f)*m;   // minutes
    float aH = -(PI/ 6.0f)*h;   // hours

    float rIn=faceRadius*0.94f*0.965f;

    // Colorful seconds hand (match bezel hue)
    float t = glutGet(GLUT_ELAPSED_TIME)*0.001f;
    float thetaForHue = aS + PI*0.5f; // convert to bezel coordinate used by setOmbreByAngle
    float hue = fmodf(((thetaForHue + PI)/(2.0f*PI)) + 0.06f*t, 1.0f);
    float r,g,b; hsl2rgb(hue, 0.95f, 0.62f, r,g,b);

    // Draw hands
    drawHand(aH,rIn*0.50f,0.026f,0.012f,0.92f,0.96f,1.0f);
    drawHand(aM,rIn*0.73f,0.022f,0.010f,0.86f,0.92f,1.0f);
    drawHand(aS,rIn*0.82f,0.010f,0.004f,r,g,b, 0.28f);

    // Center pin
    glPushMatrix(); glTranslatef(0.0f, 0.05f, 0.0f);
    drawDisk(0,0,rIn*0.013f,64,0.96f,0.98f,1.0f);
    drawDisk(0,0,rIn*0.009f,64,0.62f,0.76f,0.98f);
    glPopMatrix();
}

void drawPendulum(){
    float t=glutGet(GLUT_ELAPSED_TIME)*0.001f;
    float th= (pendulumAmpDeg * std::cos(2.0f*(float)M_PI*(t/pendulumPeriod))) * (float)M_PI/180.0f;

    float anchorY = 0.05f - faceRadius*0.07f; // under the clock center
    float L = pendulumLen;

    float x2=std::sin(th)*L, y2=anchorY - std::cos(th)*L;

    glColor3f(0.85f,0.90f,1.0f);
    drawLine(0.0f, anchorY, x2, y2, 2.0f);
    glColor3f(0.45f,0.55f,0.85f);
    drawLine(0.0f, anchorY, x2*0.98f, y2*0.98f, 1.0f);

    float rb=0.040f;
    drawDisk(x2,y2-0.002f,rb*1.25f,64,0,0,0,0.40f);
    drawDisk(x2,y2,rb,80,0.92f,0.96f,1.0f);
    drawDisk(x2,y2,rb*0.72f,72,0.78f,0.86f,0.98f);
    drawDisk(x2,y2+rb*0.22f,rb*0.40f,48,1,1,1,0.25f);
}

void drawHUD(const Now& n){
    static const char* wdays[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
    static const char* mons[] ={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    int mi=std::clamp(n.mon-1,0,11), wi=std::clamp(n.wday,0,6);

    std::ostringstream tss,dss;
    tss<<std::setfill('0')<<std::setw(2)<<(n.h%24)<<":"<<std::setw(2)<<n.m<<":"<<std::setw(2)<<n.s;
    dss<<wdays[wi]<<", "<<std::setw(2)<<n.day<<" "<<mons[mi]<<" "<<n.year;

    float ax=aspectX(), ay=aspectY();
    float pw=cardW*0.85f, ph=0.14f;
    float cx=0.0f, cy=-ay*0.78f;

    float rx = pw*0.06f;
    drawRoundedRectFilled(cx - pw*0.5f, cy - ph*0.5f, cx + pw*0.5f, cy + ph*0.5f, rx, 28,
                          0.05f,0.06f,0.10f, 0.80f);
    glColor4f(0.60f,0.70f,0.95f, 0.18f);
    drawRoundedRectFilled(cx - pw*0.5f, cy - ph*0.5f, cx + pw*0.5f, cy + ph*0.5f, rx, 28,
                          0.60f,0.70f,0.95f, 0.05f);

    drawTextShadowed(cx - pw*0.45f, cy + 0.01f, tss.str(), GLUT_BITMAP_HELVETICA_18, 0.003f, -0.003f);
    drawTextShadowed(cx - pw*0.05f, cy + 0.01f, dss.str(), GLUT_BITMAP_HELVETICA_18, 0.003f, -0.003f);
}

// ---------- GLUT ----------
void display(){
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    drawBlackBackground();
    drawCard();
    drawFace();
    Now now=getNow();
    drawHands(now);
    drawPendulum();
    drawHUD(now);

    glutSwapBuffers();
}

void reshape(int w,int h){ winW=(w<1?1:w); winH=(h<1?1:h); glViewport(0,0,winW,winH); setOrtho(); }
void timer(int){ glutPostRedisplay(); glutTimerFunc(16,timer,0); }
void idle(){ glutPostRedisplay(); }   // continuous repaint for real-time sweep

// Manual fullscreen
void enterFullscreen(){
    prevX = glutGet(GLUT_WINDOW_X); prevY = glutGet(GLUT_WINDOW_Y);
    prevW = glutGet(GLUT_WINDOW_WIDTH); prevH = glutGet(GLUT_WINDOW_HEIGHT);
    glutFullScreen(); isFullscreen = true;
}
void leaveFullscreen(){
    glutReshapeWindow(prevW, prevH);
    glutPositionWindow(prevX, prevY);
    isFullscreen = false;
}

void keyboard(unsigned char key,int,int){
    switch(key){
        case 27: if(isFullscreen) leaveFullscreen(); else exit(0); break;
        case 'f': case 'F': if(isFullscreen) leaveFullscreen(); else enterFullscreen(); break;
        case 'n': case 'N': showNumerals=!showNumerals; break;
        case 't': case 'T': sweepSeconds=!sweepSeconds; break;
        case 'm': case 'M':
#ifdef GL_MULTISAMPLE
            wantMSAA=!wantMSAA;
            if(wantMSAA) glEnable(GL_MULTISAMPLE);
            else         glDisable(GL_MULTISAMPLE);
#endif
            break;
        case 'o': case 'O': ombreEnabled = !ombreEnabled; break;
        case '+': pendulumAmpDeg=std::min(30.0f, pendulumAmpDeg+1.0f); break;
        case '-': pendulumAmpDeg=std::max( 5.0f, pendulumAmpDeg-1.0f); break;
    }
}

void initGL(){
    glClearColor(0,0,0,1);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if(wantSmooth){
        glEnable(GL_LINE_SMOOTH); glEnable(GL_POINT_SMOOTH);
        glHint(GL_LINE_SMOOTH_HINT,GL_NICEST);
        glHint(GL_POINT_SMOOTH_HINT,GL_NICEST);
        glHint(GL_POLYGON_SMOOTH_HINT,GL_NICEST);
    }
#ifdef GL_MULTISAMPLE
    if(wantMSAA) glEnable(GL_MULTISAMPLE);
#endif
    setOrtho();
}

int main(int argc,char** argv){
    glutInit(&argc, argv);
    unsigned int mode = GLUT_DOUBLE | GLUT_RGBA;
#ifdef GLUT_MULTISAMPLE
    mode |= GLUT_MULTISAMPLE;   // only if available
#endif
    glutInitDisplayMode(mode);
    glutInitWindowSize(winW,winH);
    glutCreateWindow("Analog Clock – Colorful Ombre (CW, Dark Card, Black BG, Real-time)");

    initGL();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutIdleFunc(idle);          // continuous real-time updates
    glutTimerFunc(0,timer,0);    // fallback heartbeat

    glutMainLoop();
    return 0;
}
