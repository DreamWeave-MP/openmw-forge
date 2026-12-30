#include <vulkan/vulkan.h>

#include <cstdio>
#include <string_view>
#include <vector>

int main(int argc, char** argv)
{
    const bool hardware = argc == 2 && std::string_view(argv[1]) == "--hardware";
    if (argc != 1 && !hardware)
        return 2;

    VkInstanceCreateInfo instanceInfo{};
    instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    VkInstance instance{};
    if (vkCreateInstance(&instanceInfo, nullptr, &instance) != VK_SUCCESS)
        return std::fprintf(stderr, "vkCreateInstance failed\n"), 1;
    uint32_t count = 0;
    if (vkEnumeratePhysicalDevices(instance, &count, nullptr) != VK_SUCCESS || count == 0)
        return std::fprintf(stderr, "no Vulkan devices\n"), 1;
    std::vector<VkPhysicalDevice> physical(count);
    if (vkEnumeratePhysicalDevices(instance, &count, physical.data()) != VK_SUCCESS)
        return 1;

    for (auto device : physical)
    {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(device, &properties);
        const bool preferred = hardware
            ? properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU
                || properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU
            : properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU;
        if (!preferred)
            continue;
        uint32_t queueCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueCount, nullptr);
        std::vector<VkQueueFamilyProperties> queues(queueCount);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueCount, queues.data());
        for (uint32_t index = 0; index < queueCount; ++index)
        {
            if ((queues[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) == 0)
                continue;
            float priority = 1.f;
            VkDeviceQueueCreateInfo queue{};
            queue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queue.queueFamilyIndex = index;
            queue.queueCount = 1;
            queue.pQueuePriorities = &priority;
            VkDeviceCreateInfo info{};
            info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
            info.queueCreateInfoCount = 1;
            info.pQueueCreateInfos = &queue;
            VkDevice logical{};
            if (vkCreateDevice(device, &info, nullptr, &logical) != VK_SUCCESS)
                return std::fprintf(stderr, "vkCreateDevice failed\n"), 1;
            const auto idle = vkDeviceWaitIdle(logical);
            vkDestroyDevice(logical, nullptr);
            vkDestroyInstance(instance, nullptr);
            if (idle != VK_SUCCESS)
                return 1;
            std::printf("PASS Vulkan %s device initialized: %s\n",
                hardware ? "hardware" : "software", properties.deviceName);
            return 0;
        }
    }
    vkDestroyInstance(instance, nullptr);
    return std::fprintf(stderr, "no %s graphics queue\n", hardware ? "hardware" : "software"), 1;
}
