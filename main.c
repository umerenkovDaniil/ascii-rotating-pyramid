#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#ifndef _WIN32
#include <unistd.h>
#else
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
void usleep(__int64 usec)
{
    HANDLE timer;
    LARGE_INTEGER period;

    // negative values are for relative time
    period.QuadPart = -(10*usec);

    timer = CreateWaitableTimer(NULL, TRUE, NULL);
    SetWaitableTimer(timer, &period, 0, NULL, NULL, 0);
    WaitForSingleObject(timer, INFINITE);
    CloseHandle(timer);
}
#endif

#define width 160
#define height 44
#define surfaceWidth 40
#define K2 100 // distance from camera
#define UFO 0
#define inclinationRad 0.785398 // atan(1): height/width/2
#define inclinationSinCos 0.707107
#define step 0.3 // incr step between points
#define xInc 0.1
#define yInc 0.1
#define zInc 0.05

double xRad = 0; // current rotation in radians
double yRad = 0;
double zRad = 0;

double zBuffer[width * height]; // z-index buffer
char buffer[width * height]; // data

int backgroundASCIICode = '.';
// const double K1 = (double)width*K2/(surfaceWidth * surfaceWidth); // scaling factor
const double K1 = 30;

const double p0x = surfaceWidth; // points of the triangle, which is used in pyramid
const double p0y = surfaceWidth;
const double p1x = 0;
const double p1y = -surfaceWidth;
const double p2x = -surfaceWidth;
const double p2y = surfaceWidth;

const double halfArea = -0.25 / (surfaceWidth*surfaceWidth); // 0.25 *(-p1y*p2x + p0y*(-p1x + p2x) + p0x*(p1y - p2y) + p1x*p2y);

double xRotated, yRotated, zRotated;
double ooz;
int xProjected, yProjected;
int idx;
double sinX, cosX, cosY, sinY, cosZ, sinZ;
double yRr;

enum Direction {
    FRONT,
    BACK,
    RIGHT,
    LEFT,
};

// barycentric coords
bool pointInTriangle(const double x, const double y) {
    const double s = halfArea * (p0y * p2x - p0x * p2y + (p2y - p0y) * x + (p0x - p2x) * y);
    const double t = halfArea * (p0x * p1y - p0y * p1x + (p0y - p1y) * x + (p1x - p0x) * y);

    return s >= 0 && t >= 0 && 1-s-t >= 0;
}

void rotate(const double x, const double y, const double z, const char ch) {
    sinX = sin(xRad);
    cosX = cos(xRad);
    sinY = sin(yRad);
    cosY = cos(yRad);
    sinZ = sin(zRad);
    cosZ = cos(zRad);

    // rotation matrix
    xRotated = (y * sinX * sinY * cosZ) - (z * cosX * sinY * cosZ) + (y * cosX * sinZ) + (z * sinX * sinZ) + (x * cosY * cosZ);
    yRotated = (y * cosX * cosZ) + (z * sinX * cosZ) - (y * sinX * sinY * sinZ) + (z * cosX * sinY * sinZ) - (x * cosY * sinZ);
    zRotated = ((z * cosX * cosY) - (y * sinX * cosY) + (x * sinY)) + K2;

    ooz = 1 / zRotated;

    xProjected = (int)((double)width/2 + K1 * ooz * xRotated * 2); // width/2 and height/2 determine position. x2 multiplier for more rectangular view in the terminal
    yProjected = (int)((double)height/2 + K1 * ooz * yRotated); // projections. x' = k1*x/z

    idx = yProjected * width + xProjected;
    if (idx >= 0 && idx < width * height) {
        if (ooz > zBuffer[idx]) { // reassign value only on larger z-index
            zBuffer[idx] = ooz;
            buffer[idx] = ch;
        }
    }
}

void inclineAndRotate(double x, double y, double z, const char ch, const enum Direction d) {
    yRr = y;
    y += surfaceWidth;

    // vertex inclination defined by the side
    switch (d) {
        case FRONT: {
            z += surfaceWidth;

            y = y * inclinationSinCos + z * inclinationSinCos;
            z = z * inclinationSinCos - y * inclinationSinCos;

            break;
        }
        case BACK: {
            z -= surfaceWidth;

            y = y * inclinationSinCos - z * inclinationSinCos;
            z = y * inclinationSinCos + z * inclinationSinCos;

            break;
        }
        case RIGHT: {
            x -= surfaceWidth;

            y = y * inclinationSinCos - x * inclinationSinCos;
            x = x * inclinationSinCos + y * inclinationSinCos;

            break;
        }
        case LEFT: {
            x += surfaceWidth;

            y = y * inclinationSinCos + x * inclinationSinCos;
            x = x * inclinationSinCos - y * inclinationSinCos;

            break;
        }
    }

    if (!UFO) {
        y = yRr;
    }

    rotate(x, y, z, ch);
}

int main(void) {
    printf("\x1b[2J");

    while (1) {
        // clear buffers
        memset(buffer, backgroundASCIICode, width * height * sizeof(buffer[0]));
        memset(zBuffer, 0, width * height * sizeof(zBuffer[0]));

        for (double x = -surfaceWidth; x < surfaceWidth; x += step) {
            for (double y = -surfaceWidth; y < surfaceWidth; y += step) {
                if (pointInTriangle(x, y)) {
                    inclineAndRotate(x, y, -surfaceWidth, '@', FRONT);
                    inclineAndRotate(x, y, surfaceWidth, '#', BACK);

                    inclineAndRotate(surfaceWidth, y, x, '$', RIGHT);
                    inclineAndRotate(-surfaceWidth, y, -x, '~', LEFT);
                }

                rotate(x, surfaceWidth, y, '+');
            }
        }

        printf("\x1b[H");

        for (int k = 0; k < height; k++) {
            for (int j = 0; j < width; j++) {
                putchar(buffer[width * k + j]);
            }

            putchar('\n');
        }

        xRad += xInc;
        yRad += yInc;
        zRad += zInc;

        usleep(16660);
    }
}
