// Runs Resolve.slang on a Vulkan device and compares it with CpuSession on the same inputs.
#include <volk.h>
#include <cyndof/vk/session.hpp>
#include <cynnl/vk/buffer.hpp>
#include <cynnl/vk/headless_host.hpp>
#include <cynnl/vk/profiler.hpp>
#include <fstream>
#include <functional>
#include <iostream>
using namespace cyndof;
#define CHECK(v)                                                                                             \
    do {                                                                                                     \
        if (!(v))                                                                                            \
            throw std::runtime_error(#v);                                                                    \
    } while (false)
struct Scene {
    std::string name;
    U w = 96, h = 64, n = w * h;
    LensParams lens{2, .1f, 1.05f, 12};
    std::vector<RGB> sharp = std::vector<RGB>(n, RGB{.1f, .1f, .1f});
    std::vector<Guide> guides = std::vector<Guide>(n, Guide{2});
    float exact = 0; // VkFrame::exactRadius, 0 to run without work memory
};
class Gpu {
    std::unique_ptr<cynnl::vk::HeadlessHost> host;
    VkShaderModule module = VK_NULL_HANDLE;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
    cynnl::vk::GpuBuffer create(size_t bytes, VkBufferUsageFlags usage, VkMemoryPropertyFlags memory) {
        auto b = cynnl::vk::GpuBuffer::create(host->ctx(), bytes, usage, memory);
        CHECK(b.ok());
        return std::move(b.value());
    }
    cynnl::vk::GpuBuffer staging(size_t bytes) {
        return create(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    }
    void copy(const cynnl::vk::GpuBuffer &from, const cynnl::vk::GpuBuffer &to) {
        CHECK(host->submitAndWait([&](VkCommandBuffer cmd) {
            VkBufferCopy all{0, 0, from.size()};
            vkCmdCopyBuffer(cmd, from.handle(), to.handle(), 1, &all);
        }).ok());
    }
    cynnl::vk::GpuBuffer buffer(size_t bytes, const void *data = nullptr) {
        auto b = create(bytes,
                        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT |
                            VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        if (data) {
            auto s = staging(bytes);
            CHECK(s.uploadHost(data, bytes).ok());
            copy(s, b);
        }
        return b;
    }

  public:
    bool open() {
        auto r = cynnl::vk::HeadlessHost::create({.printDeviceSummary = true});
        if (!r.ok()) {
            std::cout << "no device: " << r.status().message << "\n";
            return false;
        }
        host = std::move(r.value());
        std::ifstream in(CYNDOF_SPIRV, std::ios::binary);
        std::vector<char> code{std::istreambuf_iterator<char>(in), {}};
        CHECK(code.size() > 20 && code.size() % 4 == 0);
        VkShaderModuleCreateInfo m{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        m.codeSize = code.size();
        m.pCode = reinterpret_cast<const uint32_t *>(code.data());
        CHECK(vkCreateShaderModule(host->device(), &m, nullptr, &module) == VK_SUCCESS);
        VkPushConstantRange push{VK_SHADER_STAGE_COMPUTE_BIT, 0, VkSession::pushBytes};
        VkPipelineLayoutCreateInfo l{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        l.pushConstantRangeCount = 1;
        l.pPushConstantRanges = &push;
        CHECK(vkCreatePipelineLayout(host->device(), &l, nullptr, &layout) == VK_SUCCESS);
        VkComputePipelineCreateInfo p{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        p.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0,
                   VK_SHADER_STAGE_COMPUTE_BIT, module, "csResolve"};
        p.layout = layout;
        CHECK(vkCreateComputePipelines(host->device(), VK_NULL_HANDLE, 1, &p, nullptr, &pipeline) == VK_SUCCESS);
        return true;
    }
    ~Gpu() {
        if (!host)
            return;
        vkDestroyPipeline(host->device(), pipeline, nullptr);
        vkDestroyPipelineLayout(host->device(), layout, nullptr);
        vkDestroyShaderModule(host->device(), module, nullptr);
    }
    double ms = 0; // GPU time of the last resolve, best of the repetitions
    std::vector<std::array<float, 4>> resolve(const Scene &s, U repeat = 1) {
        const U n = s.n;
        std::vector<std::array<float, 4>> pixels(n);
        for (U i = 0; i < n; ++i)
            pixels[i] = {s.sharp[i].r, s.sharp[i].g, s.sharp[i].b, s.guides[i].z};
        auto input = buffer(n * 16, pixels.data()), output = buffer(n * 16);
        auto bind = [](const cynnl::vk::GpuBuffer &b) { return Binding{b.deviceAddress(), b.size()}; };
        VkFrame frame{s.w, s.h, 0, s.lens, bind(input), bind(output)};
        cynnl::vk::GpuBuffer work;
        if (s.exact) {
            frame.exactRadius = s.exact;
            work = buffer(frame.workBytes());
            frame.work = bind(work);
        }
        VkSession session(pipeline, layout, 1);
        auto clock = cynnl::vk::VkTimestampProfiler::create(host->ctx(), 2);
        CHECK(clock.ok());
        ms = INFINITY;
        while (repeat--) {
            session.beginFrame(0);
            CHECK(host->submitAndWait([&](VkCommandBuffer cmd) {
                clock.value().reset(cmd, 2);
                clock.value().writeTimestamp(cmd, 0);
                session.record(cmd, frame);
                clock.value().writeTimestamp(cmd, 1);
            }).ok());
            auto ticks = clock.value().readResults(2);
            CHECK(ticks.ok());
            ms = std::min(ms, clock.value().ticksToMs(ticks.value()[0], ticks.value()[1]));
        }
        auto back = staging(n * 16);
        copy(output, back);
        CHECK(back.downloadHost(pixels.data(), n * 16).ok());
        CHECK(!host->validationErrorCount());
        return pixels;
    }
};
// Largest difference, relative to the tolerance of the contract: 1e-4 + 1e-3 of the reference.
float compare(Gpu &gpu, Scene s) {
    if (!s.exact) { // the work memory must not change the result
        s.exact = 64;
        auto name = s.name;
        s.name += ", tiles";
        float tiled = compare(gpu, s);
        s.exact = 0;
        s.name = name;
        if (tiled > 1)
            return tiled;
    }
    CpuSession session;
    auto cpu = session.process({{s.w, s.h}, s.lens, Mode::Realtime, s.guides, s.sharp}, true);
    auto out = gpu.resolve(s);
    float worst = 0, expected = 0, got = 0;
    U at = 0;
    for (U i = 0; i < s.n; ++i)
        for (auto [a, b] : {std::pair{cpu.hdr[i].r, out[i][0]}, {cpu.hdr[i].g, out[i][1]},
                            {cpu.hdr[i].b, out[i][2]}, {cpu.debug[i].coverage, out[i][3]}}) {
            float e = std::abs(a - b) / (1e-4f + 1e-3f * std::abs(a));
            if (!(e <= worst))
                worst = e, at = i, expected = a, got = b;
        }
    std::cout << s.name << ": " << worst << " of the tolerance, at " << at % s.w << "," << at / s.w << " CPU "
              << expected << " GPU " << got << "\n";
    return worst;
}
float brightness(float x) { return std::log1p(x); }
// Large blurs read blocks of pixels. The light of a point must be kept, and an image with near, sharp and far
// objects must stay close to the exact filter.
bool blocks(Gpu &gpu) {
    bool ok = true;
    for (U blades : {0u, 5u})
        for (float radius : {-60.f, -20.f, -12.f, 12.f, 20.f, 60.f}) {
            Scene s{"point", 192, 160};
            // 1 m and infinity have the same radius when the focus is at 2 m.
            s.lens = {2, 4 * std::abs(radius) * std::tan(.525f) / s.h, 1.05f, 64, blades, .3f};
            s.guides.assign(s.n, Guide{radius < 0 ? 1.f : INFINITY});
            s.sharp.assign(s.n, {});
            s.sharp[79 * s.w + 95] = {5000, 5000, 5000};
            s.exact = 64;
            auto exact = gpu.resolve(s);
            s.exact = 8;
            auto fast = gpu.resolve(s);
            double e = 0, f = 0, common = 0, any = 0;
            for (U i = 0; i < s.n; ++i) {
                e += exact[i][0], f += fast[i][0];
                common += std::min(exact[i][0], fast[i][0]), any += std::max(exact[i][0], fast[i][0]);
            }
            std::cout << "point, " << blades << " blades, radius " << s.lens.coc(s.guides[0].z, s.h) << " px: light "
                      << e / 5000 << " exact, " << f / 5000 << " by blocks, overlap " << common / any << "\n";
            ok &= std::abs(f / e - 1) < .02 && common / any > .8;
        }
    for (float cap : {12.f, 24.f, 48.f}) {
        Scene s{"objects", 384, 216};
        s.lens = {2, 4 * cap * std::tan(.525f) / s.h, 1.05f, cap};
        for (U i = 0; i < s.n; ++i) {
            int x = i % s.w, y = i / s.w;
            bool nearObject = std::hypot(x - 100.f, y - 110.f) < 40 || std::abs(x - 250 - y / 4) < 3;
            bool sharpObject = (x / 24 + y / 24) % 5 == 0 || std::abs(x - 330) < 2;
            float v = .3f + .25f * std::sin(x * .5f) * std::sin(y * .4f);
            s.guides[i].z = nearObject ? 1 : sharpObject ? 2 : INFINITY;
            s.sharp[i] = nearObject ? RGB{v, .2f, .1f} : sharpObject ? RGB{.1f, v, .1f} : RGB{.1f, .2f, v};
            if ((x * 7 + y * 13) % 997 == 0)
                s.sharp[i] = {30, 25, 20};
        }
        s.exact = 64;
        auto exact = gpu.resolve(s);
        s.exact = 8;
        auto fast = gpu.resolve(s);
        double error = 0, change = 0;
        std::vector<float> all;
        for (U i = 0; i < s.n; ++i)
            for (int k = 0; k < 3; ++k) {
                float raw = k == 0 ? s.sharp[i].r : k == 1 ? s.sharp[i].g : s.sharp[i].b;
                all.push_back(std::abs(brightness(fast[i][k]) - brightness(exact[i][k])));
                error += all.back();
                change += std::abs(brightness(exact[i][k]) - brightness(raw));
            }
        std::sort(all.begin(), all.end());
        std::cout << "objects, cap " << cap << " px: error of the blocks " << error / all.size() << ", p99 "
                  << all[all.size() * 99 / 100] << ", largest " << all.back() << ", the filter itself changes "
                  << change / all.size() << "\n";
        ok &= error < .05 * change;
    }
    return ok;
}
// GPU time by kind of image and largest radius. Not part of the tests.
void bench(Gpu &gpu, U width, U height) {
    for (float cap : {7.f, 12.f, 24.f, 64.f})
        for (int kind = 0; kind < 4; ++kind) {
            const char *names[] = {"all in focus", "near object on a sixth", "far half", "all blurred"};
            Scene s{names[kind], width, height};
            // 1 m and infinity both reach the cap.
            s.lens = {2, 4 * cap * std::tan(.525f) / height, 1.05f, cap};
            for (U i = 0; i < s.n; ++i) {
                float x = float(i % width) / width, y = float(i / width) / height;
                s.sharp[i] = {x, y, (i * 37 % 101) * .01f};
                bool near = kind == 1 && std::abs(x - .5f) < .2f && std::abs(y - .5f) < .2f;
                s.guides[i].z = near ? 1 : kind == 3 || (kind == 2 && y < .5f) ? INFINITY : 2;
            }
            std::cout << width << "x" << height << " cap " << cap << " px, " << s.name << ":";
            for (float exact : {0.f, 64.f, 8.f}) {
                s.exact = exact;
                gpu.resolve(s, 20);
                std::cout << (exact == 0 ? " " : exact == 8 ? " ms, blocks " : " ms, tiles ") << gpu.ms;
            }
            std::cout << " ms\n";
        }
}
int main(int argc, char **argv) try {
    Gpu gpu;
    if (!gpu.open())
        return 77;
    if (argc == 4 && std::string(argv[1]) == "bench") {
        bench(gpu, U(std::stoul(argv[2])), U(std::stoul(argv[3])));
        return 0;
    }
    bool ok = true;
    // A bright sky over a sharp floor. Depth 0 means unavailable: such a pixel stays as it is and does not
    // spread.
    for (float sky : {INFINITY, 0.f}) {
        Scene s{sky ? "infinite sky" : "sky without depth"};
        for (U i = 0; i < s.n / 2; ++i)
            s.sharp[i] = {4, 4, 4}, s.guides[i].z = sky;
        ok &= compare(gpu, s) <= 1;
        for (U i = s.n * 3 / 4; i < s.n; ++i)
            s.guides[i].z = 1;
        s.name += " and near floor";
        ok &= compare(gpu, s) <= 1;
    }
    ok &= blocks(gpu);
    {
        // Large image, wide cap, nothing to blur: the cost must not depend on the cap any more.
        Scene s{"in focus", 1280, 720};
        s.lens.cap = 24;
        gpu.resolve(s, 10);
        double all = gpu.ms;
        s.exact = 8;
        gpu.resolve(s, 10);
        std::cout << "in focus: " << all << " ms without work memory, " << gpu.ms << " ms with it\n";
        ok &= gpu.ms < all / 4;
        // Work memory that is too small, or without any exact radius, is refused.
        for (bool small : {true, false}) {
            VkFrame frame{64, 64, 0, s.lens, {4096, 65536}, {1 << 20, 65536}};
            frame.work = {1 << 24, frame.workBytes() - small};
            frame.exactRadius = small ? 8.f : 0.f;
            VkSession session(VkPipeline(8), VkPipelineLayout(8), 1);
            session.beginFrame(0);
            bool refused = false;
            try {
                session.record(VkCommandBuffer(8), frame);
            } catch (const std::invalid_argument &) {
                refused = true;
            }
            ok &= refused;
        }
    }
    CHECK(ok);
    std::cout << "GPU OK\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
}
