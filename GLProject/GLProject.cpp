#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <cmath>

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

HDC hDC;
HGLRC hRC;
HWND hWnd;
bool running = true;

// Motion
float earthAngle = 0.0f;
float moonAngle = 0.0f;

// Eclipse
bool solarEclipse = false;
bool lunarEclipse = false;

// Camera
float camX = 0.0f, camY = 5.0f, camZ = 25.0f;
float camYaw = 0.0f;

// ---------------- Orbit ----------------
void drawOrbit(float r)
{
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 360; i++)
    {
        float a = i * 3.1415926f / 180.0f;
        glVertex3f(cos(a) * r, 0, sin(a) * r);
    }
    glEnd();
}

// ---------------- Earth (FIXED) ----------------
void drawEarth()
{
    float radius = 1.5f;
    int stacks = 24;
    int slices = 32;

    for (int i = 0; i < stacks; i++)
    {
        float lat0 = 3.1415926f * (-0.5f + (float)i / stacks);
        float lat1 = 3.1415926f * (-0.5f + (float)(i + 1) / stacks);

        float y0 = sin(lat0);
        float y1 = sin(lat1);
        float r0 = cos(lat0);
        float r1 = cos(lat1);

        // Color by latitude (simple Earth look)
        if (fabs(y0) < 0.25f)
            glColor3f(0.1f, 0.6f, 0.2f);   // Green land
        else
            glColor3f(0.1f, 0.4f, 0.8f);   // Blue ocean

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices; j++)
        {
            float lng = 2 * 3.1415926f * (float)j / slices;
            float x = cos(lng);
            float z = sin(lng);

            glNormal3f(x * r0, y0, z * r0);
            glVertex3f(radius * x * r0, radius * y0, radius * z * r0);

            glNormal3f(x * r1, y1, z * r1);
            glVertex3f(radius * x * r1, radius * y1, radius * z * r1);
        }
        glEnd();
    }
}

// ---------------- Render ----------------
void render()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    float lx = sin(camYaw);
    float lz = -cos(camYaw);

    gluLookAt(camX, camY, camZ,
        camX + lx, camY, camZ + lz,
        0, 1, 0);

    // Light (Sun)
    GLfloat lightPos[] = { 0, 0, 0, 1 };
    GLfloat lightCol[] = { 1.0f, 1.0f, 0.8f, 1 };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightCol);

    GLUquadric* q = gluNewQuadric();

    // Sun
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.9f, 0.2f);
    gluSphere(q, 3.0, 40, 40);
    glEnable(GL_LIGHTING);

    // Earth orbit
    glDisable(GL_LIGHTING);
    glColor3f(1, 1, 1);
    drawOrbit(12.0f);
    glEnable(GL_LIGHTING);

    // Earth
    glPushMatrix();
    glRotatef(earthAngle, 0, 1, 0);
    glTranslatef(12.0f, 0, 0);
    drawEarth();

    // Moon orbit
    glDisable(GL_LIGHTING);
    drawOrbit(3.5f);
    glEnable(GL_LIGHTING);

    // Moon
    glRotatef(moonAngle, 0, 1, 0);
    glTranslatef(3.5f, 0, 0);
    glColor3f(0.7f, 0.7f, 0.7f);
    gluSphere(q, 0.6, 24, 24);

    glPopMatrix();

    gluDeleteQuadric(q);
    SwapBuffers(hDC);
}

// ---------------- Update ----------------
void update()
{
    if (!solarEclipse && !lunarEclipse)
    {
        earthAngle += 0.2f;
        moonAngle += 1.0f;
    }
}

// ---------------- Keyboard ----------------
void handleKey(WPARAM key)
{
    float speed = 0.8f;
    float lx = sin(camYaw);
    float lz = -cos(camYaw);

    if (key == 'W') { camX += lx * speed; camZ += lz * speed; }
    if (key == 'S') { camX -= lx * speed; camZ -= lz * speed; }
    if (key == 'A') { camX -= lz * speed; camZ += lx * speed; }
    if (key == 'D') { camX += lz * speed; camZ -= lx * speed; }
    if (key == 'Q') camY += speed;
    if (key == 'E') camY -= speed;

    if (key == VK_LEFT)  camYaw -= 0.05f;
    if (key == VK_RIGHT) camYaw += 0.05f;

    if (key == 'G') { solarEclipse = true;  lunarEclipse = false; }
    if (key == 'H') { lunarEclipse = true; solarEclipse = false; }
    if (key == 'J') { solarEclipse = lunarEclipse = false; }
}

// ---------------- Window ----------------
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_KEYDOWN) handleKey(wParam);
    if (msg == WM_CLOSE || msg == WM_DESTROY)
    {
        running = false;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// ---------------- Init ----------------
void initOpenGL()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glClearColor(0, 0, 0, 1);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45, 800.0 / 600.0, 1, 200);

    glMatrixMode(GL_MODELVIEW);
}

// ---------------- Main ----------------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int)
{
    WNDCLASSA wc = {};
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "OpenGLWindow";

    RegisterClassA(&wc);

    hWnd = CreateWindowA(
        "OpenGLWindow",
        "Sun Earth Moon - FINAL",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        100, 100, 900, 700,
        NULL, NULL, hInstance, NULL
    );

    hDC = GetDC(hWnd);

    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 24;
    pfd.cDepthBits = 16;

    int pf = ChoosePixelFormat(hDC, &pfd);
    SetPixelFormat(hDC, pf, &pfd);

    hRC = wglCreateContext(hDC);
    wglMakeCurrent(hDC, hRC);

    initOpenGL();

    MSG msg;
    while (running)
    {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        update();
        render();
        Sleep(16);
    }
    return 0;
}

int main()
{
    return WinMain(GetModuleHandle(NULL), NULL, GetCommandLineA(), SW_SHOW);
}
