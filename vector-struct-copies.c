// A struct of three __m256 passed by value to small inline functions.
//   ftlc -O3 vector-struct-copies.c -o ftlc.exe     gcc -O2 -mavx2 vector-struct-copies.c -o gcc.exe
#include <immintrin.h>
#include <stdio.h>
#include <time.h>

typedef struct { __m256 x, y, z; } Vec3W;
typedef struct { Vec3W v, w; } Body;
typedef struct { Vec3W n, r, k; __m256 mass; } Point;

static inline Vec3W add(Vec3W a, Vec3W b)
{
    return (Vec3W){_mm256_add_ps(a.x, b.x), _mm256_add_ps(a.y, b.y), _mm256_add_ps(a.z, b.z)};
}
static inline Vec3W scale(Vec3W a, __m256 s)
{
    return (Vec3W){_mm256_mul_ps(a.x, s), _mm256_mul_ps(a.y, s), _mm256_mul_ps(a.z, s)};
}
static inline __m256 dot(Vec3W a, Vec3W b)
{
    return _mm256_add_ps(_mm256_add_ps(_mm256_mul_ps(a.x, b.x), _mm256_mul_ps(a.y, b.y)), _mm256_mul_ps(a.z, b.z));
}
static inline Vec3W cross(Vec3W a, Vec3W b)
{
    return (Vec3W){_mm256_sub_ps(_mm256_mul_ps(a.y, b.z), _mm256_mul_ps(a.z, b.y)),
                   _mm256_sub_ps(_mm256_mul_ps(a.z, b.x), _mm256_mul_ps(a.x, b.z)),
                   _mm256_sub_ps(_mm256_mul_ps(a.x, b.y), _mm256_mul_ps(a.y, b.x))};
}

__attribute__((noinline)) void solve(Body *body, const Point *points, int count)
{
    Body b = *body;
    for (int i = 0; i < count; ++i) {
        Vec3W r = points[i].r;
        Vec3W u = cross(r, points[i].n);
        __m256 speed = _mm256_add_ps(dot(points[i].n, b.v), dot(u, b.w));
        __m256 impulse = _mm256_mul_ps(speed, points[i].mass);
        b.v = add(b.v, scale(points[i].n, impulse));
        b.w = add(b.w, scale(cross(points[i].k, u), impulse));
    }
    *body = b;
}

int main(void)
{
    static Point points[64];
    for (int i = 0; i < 64; ++i) {
        float *f = (float *)&points[i];
        for (int j = 0; j < (int)(sizeof(Point) / 4); ++j) f[j] = ((i * 37 + j * 11) % 17 - 8) * 0.05f;
        points[i].mass = _mm256_set1_ps(-0.01f);
    }
    Body body;
    float *f = (float *)&body;
    for (int j = 0; j < 48; ++j) f[j] = j * 0.1f - 2;
    struct timespec a, b;
    clock_gettime(CLOCK_MONOTONIC, &a);
    Body start = body;
    for (int i = 0; i < 300000; ++i) {
        body = start;
        solve(&body, points, 64);
    }
    clock_gettime(CLOCK_MONOTONIC, &b);
    double ns = (b.tv_sec - a.tv_sec) * 1e9 + (b.tv_nsec - a.tv_nsec);
    printf("%.2f ns per point (%g)\n", ns / (300000.0 * 64), f[0]);
}
