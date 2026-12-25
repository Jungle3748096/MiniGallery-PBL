// 软件光栅化渲染管线练习：场景、相机、点光源、阴影、纹理、光照
// 纯 C++ 标准库，无第三方库。
// 输出 output.ppm（800×600）。

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <vector>

struct Vec2 {
    float x;
    float y;
};

struct Vec3 {
    float x;
    float y;
    float z;
};

struct Vec4 {
    float x;
    float y;
    float z;
    float w;
};

Vec2 operator+(const Vec2& a, const Vec2& b) {
    return Vec2{ a.x + b.x, a.y + b.y };
}

Vec2 operator-(const Vec2& a, const Vec2& b) {
    return Vec2{ a.x - b.x, a.y - b.y };
}

Vec2 operator*(const Vec2& a, float s) {
    return Vec2{ a.x * s, a.y * s };
}

Vec3 operator+(const Vec3& a, const Vec3& b) {
    return Vec3{ a.x + b.x, a.y + b.y, a.z + b.z };
}

Vec3 operator-(const Vec3& a, const Vec3& b) {
    return Vec3{ a.x - b.x, a.y - b.y, a.z - b.z };
}

Vec3 operator*(const Vec3& a, float s) {
    return Vec3{ a.x * s, a.y * s, a.z * s };
}

Vec3 operator*(float s, const Vec3& a) {
    return Vec3{ a.x * s, a.y * s, a.z * s };
}

Vec3 operator*(const Vec3& a, const Vec3& b) {
    return Vec3{ a.x * b.x, a.y * b.y, a.z * b.z };
}

float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3{
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

Vec3 normalize(const Vec3& v) {
    const float len = std::sqrt(dot(v, v));
    if (len < 1e-8f) {
        return Vec3{ 0.0f, 0.0f, 0.0f };
    }
    return v * (1.0f / len);
}

struct Mat4 {
    float m[4][4];

    Mat4() {
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                m[r][c] = (r == c) ? 1.0f : 0.0f;
            }
        }
    }
};

Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 out;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            out.m[r][c] = 0.0f;
            for (int k = 0; k < 4; ++k) {
                out.m[r][c] += a.m[r][k] * b.m[k][c];
            }
        }
    }
    return out;
}

Vec4 operator*(const Mat4& a, const Vec4& v) {
    return Vec4{
        a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z + a.m[0][3] * v.w,
        a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z + a.m[1][3] * v.w,
        a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z + a.m[2][3] * v.w,
        a.m[3][0] * v.x + a.m[3][1] * v.y + a.m[3][2] * v.z + a.m[3][3] * v.w
    };
}

Mat4 lookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
    const Vec3 f = normalize(center - eye);
    const Vec3 s = normalize(cross(f, up));
    const Vec3 u = cross(s, f);

    Mat4 m;
    m.m[0][0] = s.x; m.m[0][1] = s.y; m.m[0][2] = s.z; m.m[0][3] = -dot(s, eye);
    m.m[1][0] = u.x; m.m[1][1] = u.y; m.m[1][2] = u.z; m.m[1][3] = -dot(u, eye);
    m.m[2][0] = -f.x; m.m[2][1] = -f.y; m.m[2][2] = -f.z; m.m[2][3] = dot(f, eye);
    m.m[3][0] = 0.0f; m.m[3][1] = 0.0f; m.m[3][2] = 0.0f; m.m[3][3] = 1.0f;
    return m;
}

Mat4 perspective(float fovDegrees, float aspect,
                 float nearZ, float farZ) {
    constexpr float PI = 3.14159265358979323846f;
    const float f = 1.0f / std::tan(fovDegrees * 0.5f * PI / 180.0f);

    Mat4 m;
    m.m[0][0] = f / aspect;
    m.m[1][1] = f;
    m.m[2][2] = (farZ + nearZ) / (nearZ - farZ);
    m.m[2][3] = (2.0f * farZ * nearZ) / (nearZ - farZ);
    m.m[3][2] = -1.0f;
    m.m[3][3] = 0.0f;
    return m;
}

// ============================================================
// 纹理
// ============================================================

struct Texture {
    int width = 0;
    int height = 0;
    std::vector<Vec3> pixels;

    Vec3 sample(float u, float v) const {
        if (width <= 0 || height <= 0 || pixels.empty()) {
            return Vec3{ 1.0f, 1.0f, 1.0f };
        }

        u = u - std::floor(u);
        v = v - std::floor(v);

        const float x = u * width - 0.5f;
        const float y = v * height - 0.5f;
        const int x0 = static_cast<int>(std::floor(x));
        const int y0 = static_cast<int>(std::floor(y));
        const float fx = x - x0;
        const float fy = y - y0;

        auto texel = [&](int ix, int iy) -> Vec3 {
            ix %= width;
            if (ix < 0) ix += width;
            iy %= height;
            if (iy < 0) iy += height;
            return pixels[static_cast<std::size_t>(iy) * width + ix];
        };

        const Vec3 c00 = texel(x0, y0);
        const Vec3 c10 = texel(x0 + 1, y0);
        const Vec3 c01 = texel(x0, y0 + 1);
        const Vec3 c11 = texel(x0 + 1, y0 + 1);

        auto lerp = [](const Vec3& a, const Vec3& b, float t) {
            return a + (b - a) * t;
        };

        return lerp(lerp(c00, c10, fx), lerp(c01, c11, fx), fy);
    }
};

std::vector<Texture> gTextures;

Texture makeTexture(int w, int h, int kind) {
    Texture t;
    t.width = w;
    t.height = h;
    t.pixels.resize(static_cast<std::size_t>(w) * h);

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            Vec3 c{ 1.0f, 1.0f, 1.0f };
            if (kind == 0) {
                // 草地棋盘纹理
                const bool a = ((x / 8) + (y / 8)) & 1;
                c = a ? Vec3{ 0.52f, 0.78f, 0.42f }
                      : Vec3{ 0.56f, 0.81f, 0.45f };
            }
            else if (kind == 1) {
                // 树干竖条纹
                const bool a = ((x / 4) & 1) != 0;
                c = a ? Vec3{ 0.58f, 0.15f, 0.11f }
                      : Vec3{ 0.45f, 0.10f, 0.08f };
            }
            else if (kind == 2) {
                // 树冠绿色纹理
                const bool a = ((x / 4) + (y / 16)) & 1;
                c = a ? Vec3{ 0.05f, 0.67f, 0.15f }
                      : Vec3{ 0.03f, 0.55f, 0.11f };
            }
            else {
                // 雪人白蓝纹理
                const bool a = ((x / 4) + (y / 4)) & 1;
                c = a ? Vec3{ 0.92f, 0.94f, 0.97f }
                      : Vec3{ 0.85f, 0.89f, 0.94f };
            }
            t.pixels[static_cast<std::size_t>(y) * w + x] = c;
        }
    }
    return t;
}

// ============================================================
// 材质、顶点、三角形
// ============================================================

struct Material {
    Vec3 color;
    Vec3 specular;
    float shininess;
    int texture;
};

struct Vertex {
    Vec3 position;
    Vec3 normal;
    Vec2 uv;
};

struct Triangle {
    Vertex v[3];
    int material;
};

std::vector<Triangle> gTriangles;
std::vector<Material> gMaterials;

void addTriangle(const Vertex& a, const Vertex& b, const Vertex& c,
                 int material) {
    gTriangles.push_back(Triangle{ { a, b, c }, material });
}

void addQuad(const Vertex& a, const Vertex& b, const Vertex& c, const Vertex& d,
             int material) {
    addTriangle(a, b, c, material);
    addTriangle(a, c, d, material);
}

// ============================================================
// 场景几何：地面、圆柱树干、圆锥树冠、球体雪人
// ============================================================

void addCylinder(const Vec3& baseCenter, float radius, float height,
                 int segments, int material) {
    const float PI = 3.14159265358979323846f;
    for (int i = 0; i < segments; ++i) {
        const float a0 = 2.0f * PI * i / segments;
        const float a1 = 2.0f * PI * (i + 1) / segments;
        const float c0 = std::cos(a0);
        const float s0 = std::sin(a0);
        const float c1 = std::cos(a1);
        const float s1 = std::sin(a1);

        const Vec3 p00{ baseCenter.x + c0 * radius, baseCenter.y, baseCenter.z + s0 * radius };
        const Vec3 p01{ baseCenter.x + c1 * radius, baseCenter.y, baseCenter.z + s1 * radius };
        const Vec3 p10{ p00.x, baseCenter.y + height, p00.z };
        const Vec3 p11{ p01.x, baseCenter.y + height, p01.z };

        const Vec3 n0 = normalize(Vec3{ c0, 0.0f, s0 });
        const Vec3 n1 = normalize(Vec3{ c1, 0.0f, s1 });

        const float u0 = static_cast<float>(i) / segments;
        const float u1 = static_cast<float>(i + 1) / segments;

        const Vertex a{ p00, n0, Vec2{ u0, 0.0f } };
        const Vertex b{ p01, n1, Vec2{ u1, 0.0f } };
        const Vertex c{ p11, n1, Vec2{ u1, 1.0f } };
        const Vertex d{ p10, n0, Vec2{ u0, 1.0f } };
        addQuad(a, b, c, d, material);
    }
}

void addCone(const Vec3& baseCenter, float radius, float height,
             int segments, int material) {
    const float PI = 3.14159265358979323846f;
    const Vec3 apex{ baseCenter.x, baseCenter.y + height, baseCenter.z };

    for (int i = 0; i < segments; ++i) {
        const float a0 = 2.0f * PI * i / segments;
        const float a1 = 2.0f * PI * (i + 1) / segments;
        const float c0 = std::cos(a0);
        const float s0 = std::sin(a0);
        const float c1 = std::cos(a1);
        const float s1 = std::sin(a1);

        const Vec3 p0{ baseCenter.x + c0 * radius, baseCenter.y, baseCenter.z + s0 * radius };
        const Vec3 p1{ baseCenter.x + c1 * radius, baseCenter.y, baseCenter.z + s1 * radius };

        const Vec3 n0 = normalize(Vec3{ c0 * height, radius, s0 * height });
        const Vec3 n1 = normalize(Vec3{ c1 * height, radius, s1 * height });
        const Vec3 nm = normalize(Vec3{
            (c0 + c1) * 0.5f * height, radius, (s0 + s1) * 0.5f * height
        });

        const float u0 = static_cast<float>(i) / segments;
        const float u1 = static_cast<float>(i + 1) / segments;

        const Vertex a{ p0, n0, Vec2{ u0, 0.0f } };
        const Vertex b{ p1, n1, Vec2{ u1, 0.0f } };
        const Vertex c{ apex, nm, Vec2{ (u0 + u1) * 0.5f, 1.0f } };
        addTriangle(a, b, c, material);
    }
}

void addSphere(const Vec3& center, float radius, int latCount, int lonCount,
               int material) {
    const float PI = 3.14159265358979323846f;
    for (int lat = 0; lat < latCount; ++lat) {
        const float theta0 = PI * lat / latCount;
        const float theta1 = PI * (lat + 1) / latCount;
        for (int lon = 0; lon < lonCount; ++lon) {
            const float phi0 = 2.0f * PI * lon / lonCount;
            const float phi1 = 2.0f * PI * (lon + 1) / lonCount;

            auto point = [&](float theta, float phi) -> Vec3 {
                return Vec3{
                    center.x + radius * std::sin(theta) * std::cos(phi),
                    center.y + radius * std::cos(theta),
                    center.z + radius * std::sin(theta) * std::sin(phi)
                };
            };
            auto normalAt = [&](const Vec3& p) -> Vec3 {
                return normalize(p - center);
            };

            const Vec3 p00 = point(theta0, phi0);
            const Vec3 p10 = point(theta1, phi0);
            const Vec3 p11 = point(theta1, phi1);
            const Vec3 p01 = point(theta0, phi1);

            const Vec2 uv00{ static_cast<float>(lon) / lonCount,
                             static_cast<float>(lat) / latCount };
            const Vec2 uv10{ static_cast<float>(lon) / lonCount,
                             static_cast<float>(lat + 1) / latCount };
            const Vec2 uv11{ static_cast<float>(lon + 1) / lonCount,
                             static_cast<float>(lat + 1) / latCount };
            const Vec2 uv01{ static_cast<float>(lon + 1) / lonCount,
                             static_cast<float>(lat) / latCount };

            addTriangle(
                Vertex{ p00, normalAt(p00), uv00 },
                Vertex{ p10, normalAt(p10), uv10 },
                Vertex{ p11, normalAt(p11), uv11 },
                material);
            addTriangle(
                Vertex{ p00, normalAt(p00), uv00 },
                Vertex{ p11, normalAt(p11), uv11 },
                Vertex{ p01, normalAt(p01), uv01 },
                material);
        }
    }
}

void addTree(float x, float z, float scale) {
    const int bark = 1;
    const int leaf = 2;
    addCylinder(Vec3{ x, 0.0f, z }, 0.28f * scale, 1.2f * scale, 24, bark);
    addCone(Vec3{ x, 1.05f * scale, z }, 1.0f * scale, 2.5f * scale, 40, leaf);
}

// ============================================================
// 光照和阴影
// ============================================================

const Vec3 gEye{ 0.0f, 2.8f, 11.0f };
const Vec3 gEyeTarget{ 0.0f, 1.6f, 0.5f };
const Vec3 gLightPos{ 4.0f, 7.0f, 5.0f };
const Vec3 gLightColor{ 1.0f, 0.97f, 0.90f };
const Vec3 gAmbientColor{ 0.16f, 0.18f, 0.20f };
const float gLightIntensity = 2.8f;

constexpr int SHADOW_SIZE = 1024;

Mat4 gLightView;
Mat4 gLightProj;
std::vector<float> gShadowDepth;

void renderShadowMap() {
    gShadowDepth.assign(
        static_cast<std::size_t>(SHADOW_SIZE) * SHADOW_SIZE, 1e30f);

    const float fov = 110.0f;
    gLightView = lookAt(gLightPos, Vec3{ 0.0f, 1.0f, 0.0f },
                        Vec3{ 0.0f, 1.0f, 0.0f });
    gLightProj = perspective(fov, 1.0f, 1.0f, 40.0f);

    auto project = [&](const Vec3& p, float& x, float& y, float& z) -> bool {
        const Vec4 clip = gLightProj * (gLightView * Vec4{ p.x, p.y, p.z, 1.0f });
        if (clip.w <= 1e-5f) {
            return false;
        }
        const float invW = 1.0f / clip.w;
        const float nx = clip.x * invW;
        const float ny = clip.y * invW;
        z = clip.z * invW;
        x = (nx * 0.5f + 0.5f) * SHADOW_SIZE;
        y = (1.0f - (ny * 0.5f + 0.5f)) * SHADOW_SIZE;
        return true;
    };

    for (const Triangle& tri : gTriangles) {
        float x[3], y[3], z[3];
        bool ok = true;
        for (int i = 0; i < 3; ++i) {
            ok = ok && project(tri.v[i].position, x[i], y[i], z[i]);
        }
        if (!ok) {
            continue;
        }

        const float area = (x[1] - x[0]) * (y[2] - y[0])
                         - (y[1] - y[0]) * (x[2] - x[0]);
        if (std::fabs(area) < 1e-8f) {
            continue;
        }

        const int minX = std::max(0, static_cast<int>(std::floor(
            std::min(x[0], std::min(x[1], x[2])))));
        const int maxX = std::min(SHADOW_SIZE - 1, static_cast<int>(std::ceil(
            std::max(x[0], std::max(x[1], x[2])))));
        const int minY = std::max(0, static_cast<int>(std::floor(
            std::min(y[0], std::min(y[1], y[2])))));
        const int maxY = std::min(SHADOW_SIZE - 1, static_cast<int>(std::ceil(
            std::max(y[0], std::max(y[1], y[2])))));

        for (int py = minY; py <= maxY; ++py) {
            for (int px = minX; px <= maxX; ++px) {
                const float cx = static_cast<float>(px) + 0.5f;
                const float cy = static_cast<float>(py) + 0.5f;

                const float w0 = ((x[1] - cx) * (y[2] - cy)
                                - (y[1] - cy) * (x[2] - cx)) / area;
                const float w1 = ((x[2] - cx) * (y[0] - cy)
                                - (y[2] - cy) * (x[0] - cx)) / area;
                const float w2 = ((x[0] - cx) * (y[1] - cy)
                                - (y[0] - cy) * (x[1] - cx)) / area;

                if (w0 < -1e-5f || w1 < -1e-5f || w2 < -1e-5f) {
                    continue;
                }

                const float depth = w0 * z[0] + w1 * z[1] + w2 * z[2];
                const std::size_t idx =
                    static_cast<std::size_t>(py) * SHADOW_SIZE + px;
                if (depth < gShadowDepth[idx]) {
                    gShadowDepth[idx] = depth;
                }
            }
        }
    }
}

bool inShadow(const Vec3& worldPos, const Vec3& normal) {
    const Vec4 clip = gLightProj
        * (gLightView * Vec4{ (worldPos + normal * 0.02f).x,
                              (worldPos + normal * 0.02f).y,
                              (worldPos + normal * 0.02f).z, 1.0f });
    if (clip.w <= 1e-5f) {
        return false;
    }
    const float invW = 1.0f / clip.w;
    const float nx = clip.x * invW;
    const float ny = clip.y * invW;
    const float nz = clip.z * invW;
    if (nx < -1.0f || nx > 1.0f || ny < -1.0f || ny > 1.0f) {
        return false;
    }
    if (nz < -1.0f || nz > 1.0f) {
        return false;
    }

    const int sx = static_cast<int>((nx * 0.5f + 0.5f) * (SHADOW_SIZE - 1));
    const int sy = static_cast<int>((1.0f - (ny * 0.5f + 0.5f)) * (SHADOW_SIZE - 1));
    const std::size_t idx =
        static_cast<std::size_t>(sy) * SHADOW_SIZE + sx;

    return nz - 0.003f > gShadowDepth[idx];
}

Vec3 shade(const Vec3& worldPos, const Vec3& normal, const Vec2& uv,
           const Material& material) {
    Vec3 base = material.color;
    if (material.texture >= 0 &&
        material.texture < static_cast<int>(gTextures.size())) {
        base = base * gTextures[material.texture].sample(uv.x, uv.y);
    }

    const Vec3 N = normalize(normal);
    const Vec3 V = normalize(gEye - worldPos);
    const Vec3 toLight = gLightPos - worldPos;
    const float lightDistance = std::sqrt(dot(toLight, toLight));
    const Vec3 L = normalize(toLight);

    Vec3 color = base * gAmbientColor;

    const float ndotl = std::max(0.0f, dot(N, L));
    if (ndotl > 0.0f && !inShadow(worldPos, N)) {
        const float attenuation =
            gLightIntensity / (1.0f + 0.01f * lightDistance * lightDistance);

        color = color + base * gLightColor * (attenuation * ndotl);

        const Vec3 H = normalize(L + V);
        const float ndoth = std::max(0.0f, dot(N, H));
        const float spec = std::pow(ndoth, material.shininess);
        color = color + material.specular * gLightColor * (attenuation * spec);
    }

    return color;
}

// ============================================================
// 主渲染：视锥裁剪 + 扫描线光栅化 + Z-buffer + 纹理/光照/阴影
// ============================================================

constexpr int OUT_W = 800;
constexpr int OUT_H = 600;
constexpr int RENDER_W = 1600;
constexpr int RENDER_H = 1200;

struct ClipVertex {
    Vec3 view;
    Vec3 world;
    Vec3 normal;
    Vec2 uv;
};

float planeDistance(const ClipVertex& v, int plane,
                    float nearZ, float farZ,
                    float tanHalf, float aspect) {
    const Vec3& p = v.view;
    switch (plane) {
    case 0: return -nearZ - p.z;
    case 1: return p.z + farZ;
    case 2: return p.x - p.z * tanHalf * aspect;
    case 3: return -p.x - p.z * tanHalf * aspect;
    case 4: return p.y - p.z * tanHalf;
    default: return -p.y - p.z * tanHalf;
    }
}

ClipVertex interpolate(const ClipVertex& a, const ClipVertex& b, float t) {
    ClipVertex out;
    out.view = a.view + (b.view - a.view) * t;
    out.world = a.world + (b.world - a.world) * t;
    out.normal = a.normal + (b.normal - a.normal) * t;
    out.uv = a.uv + (b.uv - a.uv) * t;
    return out;
}

void clipPolygon(std::vector<ClipVertex>& poly, int plane,
                 float nearZ, float farZ, float tanHalf, float aspect) {
    if (poly.size() < 3) {
        return;
    }

    std::vector<ClipVertex> out;
    out.reserve(poly.size() + 1);

    for (std::size_t i = 0; i < poly.size(); ++i) {
        const ClipVertex& a = poly[i];
        const ClipVertex& b = poly[(i + 1) % poly.size()];
        const float da = planeDistance(a, plane, nearZ, farZ, tanHalf, aspect);
        const float db = planeDistance(b, plane, nearZ, farZ, tanHalf, aspect);
        const bool ina = da >= 0.0f;
        const bool inb = db >= 0.0f;

        if (ina) {
            out.push_back(a);
        }
        if (ina != inb && std::fabs(da - db) > 1e-9f) {
            out.push_back(interpolate(a, b, da / (da - db)));
        }
    }
    poly.swap(out);
}

struct ScreenVertex {
    Vec2 screen;
    float q;
    Vec3 world;
    Vec3 normal;
    Vec2 uv;
};

float edge(const Vec2& a, const Vec2& b, float px, float py) {
    return (px - a.x) * (b.y - a.y) - (py - a.y) * (b.x - a.x);
}

void rasterTriangle(const ScreenVertex& a, const ScreenVertex& b,
                    const ScreenVertex& c, int width, int height,
                    int material, std::vector<float>& zBuffer,
                    std::vector<Vec3>& colorBuffer) {
    const float area = edge(a.screen, b.screen, c.screen.x, c.screen.y);
    if (std::fabs(area) < 1e-8f) {
        return;
    }

    const int minX = std::max(0, static_cast<int>(std::floor(
        std::min(a.screen.x, std::min(b.screen.x, c.screen.x)))));
    const int maxX = std::min(width - 1, static_cast<int>(std::ceil(
        std::max(a.screen.x, std::max(b.screen.x, c.screen.x)))));
    const int minY = std::max(0, static_cast<int>(std::floor(
        std::min(a.screen.y, std::min(b.screen.y, c.screen.y)))));
    const int maxY = std::min(height - 1, static_cast<int>(std::ceil(
        std::max(a.screen.y, std::max(b.screen.y, c.screen.y)))));

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;

            const float w0 = edge(b.screen, c.screen, px, py) / area;
            const float w1 = edge(c.screen, a.screen, px, py) / area;
            const float w2 = edge(a.screen, b.screen, px, py) / area;

            if (w0 < -1e-5f || w1 < -1e-5f || w2 < -1e-5f) {
                continue;
            }

            const float q = w0 * a.q + w1 * b.q + w2 * c.q;
            if (q <= 0.0f) {
                continue;
            }

            const std::size_t index =
                static_cast<std::size_t>(y) * width + x;
            if (q <= zBuffer[index]) {
                continue;
            }

            const float invQ = 1.0f / q;
            const Vec3 world =
                (a.world * (w0 * a.q) + b.world * (w1 * b.q)
                 + c.world * (w2 * c.q)) * invQ;
            const Vec3 normal =
                (a.normal * (w0 * a.q) + b.normal * (w1 * b.q)
                 + c.normal * (w2 * c.q)) * invQ;
            const Vec2 uv{
                (w0 * a.q * a.uv.x + w1 * b.q * b.uv.x
                 + w2 * c.q * c.uv.x) * invQ,
                (w0 * a.q * a.uv.y + w1 * b.q * b.uv.y
                 + w2 * c.q * c.uv.y) * invQ
            };

            colorBuffer[index] = shade(world, normal, uv, gMaterials[material]);
            zBuffer[index] = q;
        }
    }
}

bool writePPM(const char* filename, int width, int height,
              const std::vector<unsigned char>& rgb) {
    std::ofstream out(filename, std::ios::binary);
    if (!out.is_open()) {
        return false;
    }
    out << "P6\n" << width << " " << height << "\n255\n";
    out.write(reinterpret_cast<const char*>(rgb.data()),
              static_cast<std::streamsize>(rgb.size()));
    return out.good();
}

int main() {
    constexpr int OUT_W = 800;
    constexpr int OUT_H = 600;
    constexpr int RENDER_W = 1600;
    constexpr int RENDER_H = 1200;

    // 纹理与材质
    gTextures.push_back(makeTexture(64, 64, 0)); // 地面
    gTextures.push_back(makeTexture(32, 64, 1)); // 树干
    gTextures.push_back(makeTexture(32, 64, 2)); // 树冠
    gTextures.push_back(makeTexture(32, 32, 3)); // 雪人

    gMaterials.push_back(Material{ Vec3{1,1,1}, Vec3{0,0,0}, 1.0f, 0 });
    gMaterials.push_back(Material{ Vec3{1,1,1}, Vec3{0.08f,0.08f,0.08f}, 16.0f, 1 });
    gMaterials.push_back(Material{ Vec3{1,1,1}, Vec3{0.12f,0.12f,0.12f}, 16.0f, 2 });
    gMaterials.push_back(Material{ Vec3{1,1,1}, Vec3{0.25f,0.25f,0.25f}, 32.0f, 3 });

    const int groundMat = 0;
    const int barkMat = 1;
    const int leafMat = 2;
    const int snowMat = 3;

    // 地面
    addQuad(
        Vertex{ Vec3{-8,0,-8}, Vec3{0,1,0}, Vec2{0,0} },
        Vertex{ Vec3{ 8,0,-8}, Vec3{0,1,0}, Vec2{4,0} },
        Vertex{ Vec3{ 8,0, 8}, Vec3{0,1,0}, Vec2{4,4} },
        Vertex{ Vec3{-8,0, 8}, Vec3{0,1,0}, Vec2{0,4} },
        groundMat);

    // 四棵树
    addTree(-3.1f, 2.4f, 1.10f);
    addTree(-1.5f, 0.2f, 0.85f);
    addTree( 1.7f, 0.0f, 0.85f);
    addTree( 3.1f, 2.2f, 1.15f);

    // 雪人：三个球
    addSphere(Vec3{ 0.0f, 0.34f, 1.2f }, 0.34f, 10, 18, snowMat);
    addSphere(Vec3{ 0.0f, 0.82f, 1.2f }, 0.26f, 10, 18, snowMat);
    addSphere(Vec3{ 0.0f, 1.16f, 1.2f }, 0.19f, 8, 16, snowMat);

    renderShadowMap();

    const float aspect = static_cast<float>(RENDER_W) / RENDER_H;
    const float fov = 42.0f;
    const float nearZ = 0.1f;
    const float farZ = 50.0f;
    const float tanHalf = std::tan(fov * 0.5f * 3.14159265358979323846f / 180.0f);

    const Vec3 eye = gEye;
    const Vec3 target = gEyeTarget;
    const Vec3 up{ 0.0f, 1.0f, 0.0f };

    const Mat4 V = lookAt(eye, target, up);
    const Mat4 P = perspective(fov, aspect, nearZ, farZ);

    std::vector<float> zBuffer(
        static_cast<std::size_t>(RENDER_W) * RENDER_H, 0.0f);
    std::vector<Vec3> colorBuffer(
        static_cast<std::size_t>(RENDER_W) * RENDER_H, Vec3{0,0,0});

    for (const Triangle& tri : gTriangles) {
        std::vector<ClipVertex> poly;
        poly.reserve(3);

        for (int i = 0; i < 3; ++i) {
            const Vec4 vc = V * Vec4{ tri.v[i].position.x,
                                      tri.v[i].position.y,
                                      tri.v[i].position.z, 1.0f };
            ClipVertex cv;
            cv.view = Vec3{ vc.x, vc.y, vc.z };
            cv.world = tri.v[i].position;
            cv.normal = tri.v[i].normal;
            cv.uv = tri.v[i].uv;
            poly.push_back(cv);
        }

        for (int plane = 0; plane < 6 && poly.size() >= 3; ++plane) {
            clipPolygon(poly, plane, nearZ, farZ, tanHalf, aspect);
        }
        if (poly.size() < 3) {
            continue;
        }

        std::vector<ScreenVertex> screen;
        screen.reserve(poly.size());
        for (const ClipVertex& cv : poly) {
            const Vec4 clip = P * Vec4{ cv.view.x, cv.view.y, cv.view.z, 1.0f };
            if (clip.w <= 1e-6f) {
                continue;
            }
            const float invW = 1.0f / clip.w;
            const float nx = clip.x * invW;
            const float ny = clip.y * invW;

            ScreenVertex sv;
            sv.screen = Vec2{
                (nx * 0.5f + 0.5f) * RENDER_W,
                (1.0f - (ny * 0.5f + 0.5f)) * RENDER_H
            };
            sv.q = 1.0f / std::max(1e-6f, -cv.view.z);
            sv.world = cv.world;
            sv.normal = cv.normal;
            sv.uv = cv.uv;
            screen.push_back(sv);
        }

        for (std::size_t i = 1; i + 1 < screen.size(); ++i) {
            rasterTriangle(screen[0], screen[i], screen[i + 1],
                           RENDER_W, RENDER_H, tri.material,
                           zBuffer, colorBuffer);
        }
    }

    std::vector<unsigned char> image(
        static_cast<std::size_t>(OUT_W) * OUT_H * 3);

    for (int y = 0; y < OUT_H; ++y) {
        for (int x = 0; x < OUT_W; ++x) {
            Vec3 c{ 0, 0, 0 };
            for (int dy = 0; dy < 2; ++dy) {
                for (int dx = 0; dx < 2; ++dx) {
                    c = c + colorBuffer[
                        static_cast<std::size_t>(y * 2 + dy) * RENDER_W
                        + (x * 2 + dx)];
                }
            }
            c = c * 0.25f;
            c.x = std::max(0.0f, std::min(1.0f, c.x));
            c.y = std::max(0.0f, std::min(1.0f, c.y));
            c.z = std::max(0.0f, std::min(1.0f, c.z));

            const std::size_t i =
                (static_cast<std::size_t>(y) * OUT_W + x) * 3;
            image[i + 0] = static_cast<unsigned char>(
                std::pow(c.x, 1.0f / 2.2f) * 255.0f + 0.5f);
            image[i + 1] = static_cast<unsigned char>(
                std::pow(c.y, 1.0f / 2.2f) * 255.0f + 0.5f);
            image[i + 2] = static_cast<unsigned char>(
                std::pow(c.z, 1.0f / 2.2f) * 255.0f + 0.5f);
        }
    }

    const bool saved = writePPM("output.ppm", OUT_W, OUT_H, image);
    std::cout << "Render finish. Framebuffer size: "
              << OUT_W << "x" << OUT_H << "\n";
    if (saved) {
        std::cout << "Output file: output.ppm\n";
    }
    else {
        std::cout << "Failed to write output.ppm\n";
    }
    std::cout.flush();
    system("pause");
    return 0;
}
