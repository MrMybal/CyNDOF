// Runs Resolve.slang on a Vulkan device and compares it with CpuSession on the same inputs.
#include <volk.h>
#include <cyndof/vk/session.hpp>
#include <cynnl/vk/buffer.hpp>
#include <cynnl/vk/headless_host.hpp>
#include <fstream>
#include <functional>
#include <iostream>
using namespace cyndof;
#define CHECK(v)                                                                                             \
    do {                                                                                                     \
        if (!(v))                                                                                            \
            throw std::runtime_error(#v);                                                                    \
    } while (false)
constexpr U w = 96, h = 64, n = w * h;
struct Scene {
    std::string name;
    LensParams lens{2, .1f, 1.05f, 12};
    std::vector<RGB> sharp = std::vector<RGB>(n, RGB{.1f, .1f, .1f});
    std::vector<Guide> guides = std::vector<Guide>(n, Guide{2});
};
class Gpu {
    std::unique_ptr<cynnl::vk::HeadlessHost> host;
    VkShaderModule module = VK_NULL_HANDLE;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
    cynnl::vk::GpuBuffer buffer(size_t bytes, const void *data = nullptr) {
        auto b = cynnl::vk::GpuBuffer::create(
            host->ctx(), bytes,
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        CHECK(b.ok());
        if (data)
            CHECK(b.value().uploadHost(data, bytes).ok());
        return std::move(b.value());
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
    std::vector<std::array<float, 4>> resolve(const Scene &s) {
        std::vector<std::array<float, 4>> pixels(n);
        for (U i = 0; i < n; ++i)
            pixels[i] = {s.sharp[i].r, s.sharp[i].g, s.sharp[i].b, s.guides[i].z};
        auto input = buffer(n * 16, pixels.data()), output = buffer(n * 16);
        auto bind = [](const cynnl::vk::GpuBuffer &b) { return Binding{b.deviceAddress(), b.size()}; };
        VkFrame frame{w, h, 0, s.lens, bind(input), bind(output)};
        VkSession session(pipeline, layout, 1);
        session.beginFrame(0);
        CHECK(host->submitAndWait([&](VkCommandBuffer cmd) {
            session.record(cmd, frame);
            VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT,
                                    VK_ACCESS_HOST_READ_BIT};
            vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1,
                                 &barrier, 0, nullptr, 0, nullptr);
        }).ok());
        CHECK(output.downloadHost(pixels.data(), n * 16).ok());
        CHECK(!host->validationErrorCount());
        return pixels;
    }
};
// Largest difference, relative to the tolerance of the contract: 1e-4 + 1e-3 of the reference.
float compare(Gpu &gpu, const Scene &s) {
    CpuSession session;
    auto cpu = session.process({{w, h}, s.lens, Mode::Realtime, s.guides, s.sharp}, true);
    auto out = gpu.resolve(s);
    float worst = 0, expected = 0, got = 0;
    U at = 0;
    for (U i = 0; i < n; ++i)
        for (auto [a, b] : {std::pair{cpu.hdr[i].r, out[i][0]}, {cpu.hdr[i].g, out[i][1]},
                            {cpu.hdr[i].b, out[i][2]}, {cpu.debug[i].coverage, out[i][3]}}) {
            float e = std::abs(a - b) / (1e-4f + 1e-3f * std::abs(a));
            if (!(e <= worst))
                worst = e, at = i, expected = a, got = b;
        }
    std::cout << s.name << ": " << worst << " of the tolerance, at " << at % w << "," << at / w << " CPU "
              << expected << " GPU " << got << "\n";
    return worst;
}
int main() try {
    Gpu gpu;
    if (!gpu.open())
        return 77;
    bool ok = true;
    // A bright sky over a sharp floor. Depth 0 means unavailable: such a pixel stays as it is and does not
    // spread.
    for (float sky : {INFINITY, 0.f}) {
        Scene s{sky ? "infinite sky" : "sky without depth"};
        for (U i = 0; i < n / 2; ++i)
            s.sharp[i] = {4, 4, 4}, s.guides[i].z = sky;
        ok &= compare(gpu, s) <= 1;
        for (U i = n * 3 / 4; i < n; ++i)
            s.guides[i].z = 1;
        s.name += " and near floor";
        ok &= compare(gpu, s) <= 1;
    }
    CHECK(ok);
    std::cout << "GPU OK\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
}
