// 2D City Traffic Scene Simulation (CSE 412: Computer Graphics)
// OpenGL + GLUT, 800 x 600, gluOrtho2D.
//
// Controls:  r / y / g  set the signal     a  automatic signal
//            space      pause / resume     + / -  speed       Esc  quit
#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/glut.h>
#include <cmath>
#include <cstdlib>

enum Light { RED, YELLOW, GREEN };

const float TRACK = 1000.0f;          // vehicles wrap around after this distance
const float STOP_LINES[2] = {450.0f, 730.0f};

float car1X = 260, car2X = 560, busX = 50, cloudX = 0;
float speed = 1.0f;
bool paused = false, autoSignal = true;
Light light = GREEN;
int lightTicks = 0;

// ---------- helpers ----------
void quad(float x1, float y1, float x2, float y2) {
    glBegin(GL_QUADS);
    glVertex2f(x1, y1); glVertex2f(x2, y1); glVertex2f(x2, y2); glVertex2f(x1, y2);
    glEnd();
}
void circle(float cx, float cy, float r) {
    glBegin(GL_POLYGON);
    for (int i = 0; i < 40; i++) {
        float a = i * 6.2831853f / 40;
        glVertex2f(cx + r * cos(a), cy + r * sin(a));
    }
    glEnd();
}
void line(float x1, float y1, float x2, float y2, float width) {
    glLineWidth(width);
    glBegin(GL_LINES); glVertex2f(x1, y1); glVertex2f(x2, y2); glEnd();
}

// ---------- scene ----------
void drawSky() {                                        // OBJ08, OBJ09
    glBegin(GL_QUADS);
    glColor3ub(92, 164, 235);  glVertex2f(0, 600); glVertex2f(800, 600);
    glColor3ub(150, 205, 245); glVertex2f(800, 450); glVertex2f(0, 450);
    glColor3ub(150, 205, 245); glVertex2f(0, 450); glVertex2f(800, 450);
    glColor3ub(214, 238, 252); glVertex2f(800, 245); glVertex2f(0, 245);
    glEnd();
}
void drawSun() {                                        // OBJ01, OBJ02
    glColor3ub(255, 196, 0);
    for (int i = 0; i < 12; i++) {
        float a = i * 6.2831853f / 12;
        line(710 + 48 * cos(a), 530 + 48 * sin(a), 710 + 63 * cos(a), 530 + 63 * sin(a), 3);
    }
    glColor3ub(255, 214, 40);
    circle(710, 530, 40);
}
void drawCloud() {                                      // OBJ03 - OBJ07
    glColor3ub(255, 255, 255);
    glPushMatrix();
    glTranslatef(cloudX, 0, 0);
    for (int copy = -1; copy <= 0; copy++) {            // second copy makes a smooth wrap
        glPushMatrix();
        glTranslatef(copy * TRACK, 0, 0);
        circle(150, 500, 20); circle(175, 508, 22); circle(196, 500, 20);
        circle(400, 530, 25); circle(430, 540, 27); circle(460, 530, 25);
        glPopMatrix();
    }
    glPopMatrix();
}
void drawGround() {                                     // OBJ10
    glColor3ub(104, 170, 80);
    quad(0, 0, 800, 270);
}
void drawBuildings() {                                  // OBJ11 - OBJ26
    const float x[7] = {20, 125, 225, 330, 440, 560, 670};
    const float w[7] = {85, 80, 85, 90, 95, 90, 100};
    const float h[7] = {130, 185, 110, 165, 140, 195, 120};
    const unsigned char c[7][3] = {{176,110,96},{112,128,160},{196,160,110},{100,140,140},
                                   {150,116,150},{120,120,132},{184,128,100}};
    for (int i = 0; i < 7; i++) {
        float top = 260 + h[i];
        glColor3ub(c[i][0], c[i][1], c[i][2]);
        quad(x[i], 260, x[i] + w[i], top);
        glColor3ub(110, 60, 55);
        glBegin(GL_TRIANGLES);
        glVertex2f(x[i] - 5, top); glVertex2f(x[i] + w[i] + 5, top); glVertex2f(x[i] + w[i] / 2, top + 35);
        glEnd();
        glColor3ub(255, 236, 160);                      // OBJ25, OBJ26: two window columns
        for (float y = 275; y + 18 < top; y += 30) {
            quad(x[i] + 15, y, x[i] + 33, y + 18);
            quad(x[i] + w[i] - 33, y, x[i] + w[i] - 15, y + 18);
        }
    }
}
void drawRoad() {                                       // OBJ27 - OBJ33
    glColor3ub(66, 68, 74);
    quad(0, 50, 800, 222);
    glColor3ub(240, 240, 240);
    line(0, 219, 800, 219, 3);
    line(0, 53, 800, 53, 3);
    glColor3ub(250, 204, 21);
    for (int i = 0; i < 4; i++) quad(40 + i * 200, 132, 160 + i * 200, 138);
}
void drawFootpath() {                                   // OBJ34
    glColor3ub(188, 188, 180);
    quad(0, 222, 800, 250);
    glColor3ub(150, 150, 144);
    for (int x = 0; x < 800; x += 40) line((float)x, 222, (float)x, 250, 1);
}
void drawSignalAt(float x) {
    glColor3ub(45, 45, 50);
    quad(x - 3, 130, x + 3, 250);                       // pole
    quad(x - 11, 178, x + 11, 252);                     // box
    if (light == RED)    glColor3ub(255, 40, 40);  else glColor3ub(90, 30, 30);
    circle(x, 238, 8);
    if (light == YELLOW) glColor3ub(255, 210, 0);  else glColor3ub(90, 75, 20);
    circle(x, 216, 8);
    if (light == GREEN)  glColor3ub(40, 230, 90);  else glColor3ub(25, 75, 40);
    circle(x, 194, 8);
}
void drawTrafficSignal() {                              // OBJ35 - OBJ44
    drawSignalAt(465);
    drawSignalAt(745);
}
void drawWheel(float x, float y, float r) {
    glColor3ub(20, 20, 20);    circle(x, y, r);
    glColor3ub(190, 190, 196); circle(x, y, r * 0.45f);
}
void drawCar(float x, float y, float r, float g, float b) {   // OBJ45 - OBJ50
    glColor3f(r, g, b);
    glBegin(GL_POLYGON);                                // six points from the project graph
    glVertex2f(x, y);        glVertex2f(x + 120, y);      glVertex2f(x + 120, y + 25);
    glVertex2f(x + 100, y + 50); glVertex2f(x + 20, y + 50); glVertex2f(x, y + 25);
    glEnd();
    glColor3ub(196, 232, 255);
    quad(x + 27, y + 28, x + 57, y + 44);
    quad(x + 63, y + 28, x + 93, y + 44);
    drawWheel(x + 25, y, 12);
    drawWheel(x + 95, y, 12);
}
void drawBus(float x) {                                 // OBJ51 - OBJ53
    glColor3ub(247, 185, 20);
    quad(x, 150, x + 200, 210);
    glColor3ub(196, 232, 255);
    for (int i = 0; i < 5; i++) quad(x + 10 + i * 31, 178, x + 35 + i * 31, 200);
    glColor3ub(120, 84, 20);
    quad(x + 168, 154, x + 192, 200);
    drawWheel(x + 35, 150, 15);
    drawWheel(x + 165, 150, 15);
}
void drawTree(float x) {                                // OBJ54, OBJ55
    glColor3ub(120, 80, 45);
    quad(x - 5, 240, x + 5, 280);
    glColor3ub(46, 128, 62);
    circle(x - 13, 285, 17); circle(x + 13, 285, 17); circle(x, 302, 20);
}
void drawPedestrian() {                                 // OBJ56
    glColor3ub(245, 200, 160); circle(375, 272, 7);
    glColor3ub(30, 60, 120);
    line(375, 265, 375, 242, 4);
    line(375, 258, 365, 248, 3); line(375, 258, 385, 248, 3);
    line(375, 242, 368, 227, 4); line(375, 242, 382, 227, 4);
}

// ---------- animation ----------
// How far a vehicle may move this frame without passing a red light
// or running into the vehicle ahead.
float allowedStep(float x, float length, float wanted) {
    float step = wanted;
    float front = x + length;
    if (light != GREEN)
        for (int i = 0; i < 2; i++) {
            float toLine = STOP_LINES[i] - front;
            if (toLine >= 0 && toLine < step) step = toLine;
        }
    const float others[3][2] = {{busX, 200}, {car1X, 120}, {car2X, 120}};
    for (int i = 0; i < 3; i++) {
        if (others[i][0] == x) continue;                // itself
        float ahead = fmod(others[i][0] - x + TRACK, TRACK);
        float gap = ahead - length - 10;
        if (gap < step) step = gap > 0 ? gap : 0;
    }
    return step;
}
void move(float &x, float length, float v) {
    x += allowedStep(x, length, v * speed);
    if (x > 800) x -= TRACK;
}
void updateCar1Position()  { move(car1X, 120, 2.0f); }  // ANIM01
void updateCar2Position()  { move(car2X, 120, 1.6f); }  // ANIM02
void updateBusPosition()   { move(busX, 200, 1.3f); }   // ANIM03
void updateCloudMovement() {                            // ANIM04
    cloudX += 0.3f * speed;
    if (cloudX > TRACK) cloudX -= TRACK;
}
void trafficSignalTimerCycle() {                        // ANIM05 (about 60 ticks a second)
    if (!autoSignal) return;
    lightTicks++;
    int limit = light == GREEN ? 300 : light == YELLOW ? 90 : 240;
    if (lightTicks >= limit) {
        light = light == GREEN ? YELLOW : light == YELLOW ? RED : GREEN;
        lightTicks = 0;
    }
}
void timer(int) {
    if (!paused) {
        trafficSignalTimerCycle();
        updateBusPosition();
        updateCar1Position();
        updateCar2Position();
        updateCloudMovement();
        glutPostRedisplay();
    }
    glutTimerFunc(16, timer, 0);
}
void keyboard(unsigned char key, int, int) {            // ANIM06
    if (key == 'r') { light = RED;    autoSignal = false; }
    if (key == 'y') { light = YELLOW; autoSignal = false; }
    if (key == 'g') { light = GREEN;  autoSignal = false; }
    if (key == 'a') { autoSignal = true; lightTicks = 0; }
    if (key == ' ') paused = !paused;
    if (key == '+' && speed < 3.0f) speed += 0.25f;
    if (key == '-' && speed > 0.25f) speed -= 0.25f;
    if (key == 27) exit(0);
    glutPostRedisplay();
}
void display() {                                        // ANIM07
    glClear(GL_COLOR_BUFFER_BIT);
    drawSky();
    drawSun();
    drawCloud();
    drawGround();
    drawBuildings();
    drawTree(115);
    drawTree(650);
    drawFootpath();
    drawPedestrian();
    drawRoad();
    drawTrafficSignal();
    drawBus(busX);
    drawCar(car1X, 140, 0.86f, 0.15f, 0.15f);
    drawCar(car2X, 155, 0.14f, 0.39f, 0.92f);
    glutSwapBuffers();
}
void reshape(int w, int h) {                            // ANIM08
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, 800, 0, 600);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}
int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(800, 600);
    glutInitWindowPosition(0, 0);
    glutCreateWindow("2D City Traffic Scene Simulation");
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}
