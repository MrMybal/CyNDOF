#pragma once
#include <cyndof/core/session.hpp>
#include <cynnl/vk/network.hpp>
namespace cyndof {
struct Binding {
    VkDeviceAddress address;
    VkDeviceSize bytes;
};
struct VkFrame {
    U width, height, spp;
    LensParams lens;
    Binding input, output, model, samples;
    U hidden = 0;
    // Optional memory of workBytes(), written by the GPU only. With it, a pixel reads the neighbours that can
    // reach it instead of all those within the cap, and an image in focus costs next to nothing. Unused with
    // samples.
    Binding work{};
    // With work memory, a blur up to this radius in pixels reads every neighbour. A larger one reads blocks of
    // 2 pixels, then of 4 pixels from twice this radius. From lens.cap on, every result is exact.
    float exactRadius = 8;
    VkDeviceSize workBytes() const;
};
// Borrows a compatible pipeline and layout. The application owns the queue and transitions. record adds the
// barriers between its own steps, not those of the input and of the output.
class VkSession {
    VkPipeline pipeline;
    VkPipelineLayout layout;
    U slots;
    bool ready = false;

  public:
    static constexpr U pushBytes = 84; // compute push constants of the pipeline layout
    VkSession(VkPipeline p, VkPipelineLayout l, U count) : pipeline(p), layout(l), slots(count) {}
    void beginFrame(U slot);
    void record(VkCommandBuffer, const VkFrame &);
    // Optional batched inference for hosts that prepare separate feature buffers.
    static cynnl::Status infer(cynnl::vk::VkNetwork &, VkCommandBuffer, U slot, cynnl::vk::BufferSlice,
                               cynnl::vk::BufferSlice, U count);
};
} // namespace cyndof
