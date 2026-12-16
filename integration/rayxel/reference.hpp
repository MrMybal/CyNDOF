#pragma once
#include <cyndof/train/data.hpp>
namespace cyndof {
// CPU transcription of gatherDof on the pre-integration shader, given axial depth.
inline std::vector<RGB> rayxelReference(const Capture &a) {
    int w = a.frame.width, h = a.frame.height;
    auto lens = a.lens;
    lens.cap = 24;
    std::vector<float> radius;
    for (auto &g : a.guide)
        radius.push_back(lens.coc(g.z, h));
    std::vector<RGB> dst = a.sharp;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int i = y * w + x;
            float c = radius[i], r = std::abs(c);
            RGB center = a.sharp[i];
            auto index = [&](int u, int v) {
                return std::clamp(y + v, 0, h - 1) * w + std::clamp(x + u, 0, w - 1);
            };
            for (int j = 0; j < 8; j++) {
                int u = int(std::round(4 * std::cos(j * .78539816f))),
                    v = int(std::round(4 * std::sin(j * .78539816f)));
                r = std::max({r, -radius[index(u, v)], -radius[index(3 * u, 3 * v)]});
            }
            if (r < .55f)
                continue;
            float nw = 0, fw = 0;
            RGB near{}, far{};
            Vec2 dir{1, 0};
            int taps = r < 4 ? 20 : r < 9 ? 36 : 64;
            for (int j = 0; j < taps; j++) {
                float d = std::sqrt((j + .5f) / taps) * r;
                int k = index(int(std::round(dir.x * d)), int(std::round(dir.y * d)));
                dir = {-.73736888f * dir.x - .67549029f * dir.y, .67549029f * dir.x - .73736888f * dir.y};
                float s = radius[k];
                float wt = sat(std::abs(s) - d + .5f) * std::min(12.f, r * r / std::max(1.f, s * s));
                if (s < -.5f) {
                    near = near + a.sharp[k] * wt;
                    nw += wt;
                } else {
                    float m = sat(std::abs(c) - d + .5f) * (s >= c ? 1 : wt);
                    far = far + a.sharp[k] * m;
                    fw += m;
                }
            }
            dst[i] = c < -.5f ? mix(center, (near + far + center) / (nw + fw + 1), sat(-c - .5f))
                              : mix(mix(center, (far + center) / (fw + 1), sat(c - .5f)),
                                    near / std::max(nw, 1e-5f), sat(nw / taps));
        }
    return dst;
}
} // namespace cyndof
