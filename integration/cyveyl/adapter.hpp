#pragma once
#include <cyndof/core/session.hpp>
#include <cyveyl/renderer/RenderSettings.h>
namespace cyndof::cyveyl_host {
using Settings = cyveyl::renderer::RenderSettings;
inline LensParams lens(const Settings &s) {
    return thinLens(s.dofFocusDistance, s.dofFocalLengthMm, s.dofApertureFStop,
                    std::min(s.dofMaxBlurPixels, 7.f));
}
#if defined(CYVEYL_ENABLE_CYNDOF)
// upload must return an aligned device address and retain the buffer through the last fence.
template <class Upload> void attach(Settings &s, const std::filesystem::path &path, Upload upload) {
    s.cyndofWeights = 0;
    (void)lens(s);
    auto net = loadModel(path, Mode::Realtime);
    // The host pipeline has a fixed 32-wide ABI. Expand narrower networks
    // without changing their predictions or introducing a second model file.
    const U width = net.config().mlp.hiddenWidth;
    const auto &src = net.mlpMasterParams();
    std::array<float, 1443> padded{};
    U from = 0, to = 0;
    auto layer = [&](U cols, U rows, U dstCols, U dstRows) {
        for (U j = 0; j < rows; ++j)
            std::copy_n(src.data() + from + j * cols, cols, padded.data() + to + j * dstCols);
        from += rows * cols;
        to += dstRows * dstCols;
        std::copy_n(src.data() + from, rows, padded.data() + to);
        from += rows;
        to += dstRows;
    };
    layer(8, width, 8, 32);
    layer(width, width, 32, 32);
    layer(width, 3, 32, 3);
    auto addr = upload(std::span<const float>(padded));
    if (!addr || (addr & 7))
        throw std::invalid_argument("model address");
    s.cyndofWeights = addr;
}
#endif
} // namespace cyndof::cyveyl_host
