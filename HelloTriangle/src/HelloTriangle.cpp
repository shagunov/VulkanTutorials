#define VULKAN_HPP_NO_EXCEPTIONS
#define VULKAN_HPP_NO_CONSTRUCTORS
#define VULKAN_HPP_DISPATCH_LOADER_DYNAMIC 1
#include <fstream>
#include <iostream>
#include <optional>
#include <utility>
#include <vector>
#include <SDL2/SDL.h>
#include <SDL2/SDL_vulkan.h>
#include <vulkan/vulkan.hpp>

VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE

class SdlLibrary {
	public:
	SdlLibrary() {
		if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
			throw std::runtime_error("Failed to initialize SDL");
		}
	}

	SdlLibrary(const SdlLibrary&) = delete;
	SdlLibrary& operator=(const SdlLibrary&) = delete;
	SdlLibrary(SdlLibrary&&) = delete;
	SdlLibrary& operator=(SdlLibrary&&) = delete;


	[[nodiscard]] static std::vector<char const*> getSurfaceRequiredExtensions() {
		uint32_t sdlExtensionCount = 0;
		if (!SDL_Vulkan_GetInstanceExtensions(nullptr, &sdlExtensionCount, nullptr)) {
			throw std::runtime_error("Failed to get SDL Vulkan extension count");
		}
		std::vector<char const*> extensions(sdlExtensionCount);
		if (!SDL_Vulkan_GetInstanceExtensions(nullptr, &sdlExtensionCount, extensions.data())) {
			throw std::runtime_error("Failed to get SDL Vulkan extensions");
		}
		return extensions;
	}

	~SdlLibrary() {
		SDL_Quit();
	}
};

class SdlWindow {
	public:
	SdlWindow(char const* title, int width, int height) {
		window = SDL_CreateWindow(
			title,
			SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
			width, height,
			SDL_WINDOW_VULKAN
		);
		if (!window) {
			throw std::runtime_error("Failed to create SDL window");
		}
	}

	[[nodiscard]] vk::SurfaceKHR createVulkanSurface(vk::Instance const& instance) const {
		VkSurfaceKHR surface = VK_NULL_HANDLE;
		if (!SDL_Vulkan_CreateSurface(window, instance, &surface)) {
			throw std::runtime_error("Failed to create Vulkan surface");
		}
		return surface;
	}

	[[nodiscard]] vk::UniqueSurfaceKHR createVulkanSurfaceUnique(vk::Instance const& instance) const {
		return vk::UniqueSurfaceKHR(createVulkanSurface(instance), instance);
	}

	// Delete copy and move constructors and assignment operators
	SdlWindow(SdlWindow const&) = delete;
	SdlWindow& operator=(SdlWindow const&) = delete;
	SdlWindow(SdlWindow&&) = delete;
	SdlWindow& operator=(SdlWindow&&) = delete;

	~SdlWindow() {
		SDL_DestroyWindow(window);
	}

	private:
	SDL_Window* window;
};

bool checkInstanceExtensionSupport(std::vector<char const*> const& requiredExtensions) {
	auto [result, availableExtensions] = vk::enumerateInstanceExtensionProperties();
	if (result != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to enumerate instance extension properties");
	}

	for (char const* requiredExtension : requiredExtensions) {
		bool found = false;
		for (auto const& [extensionName, _] : availableExtensions) {
			if (strcmp(requiredExtension, extensionName) == 0) {
				found = true;
				break;
			}
		}
		if (!found) {
			return false;
		}
	}
	return true;
}

bool checkInstanceLayersSupport(std::vector<char const*> const& requiredLayers) {
	auto [result, availableLayers] = vk::enumerateInstanceLayerProperties();
	if (result != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to enumerate instance layer properties");
	}
	for (char const* requiredLayer : requiredLayers) {
		bool found = false;
		for (auto const& [layerName, _1, _2, _3] : availableLayers) {
			if (strcmp(requiredLayer, layerName) == 0) {
				found = true;
				break;
			}
		}
		if (!found) {
			return false;
		}
	}
	return true;
}

bool checkDeviceExtensionsSupport(vk::PhysicalDevice const& physicalDevice, std::vector<char const*> const& requiredExtensions) {
	auto [result, availableExtensions] = physicalDevice.enumerateDeviceExtensionProperties();
	if (result != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to enumerate device extension properties");
	}
	for (char const* requiredExtension : requiredExtensions) {
		bool found = false;
		for (auto const& [extensionName, _] : availableExtensions) {
			if (strcmp(requiredExtension, extensionName) == 0) {
				found = true;
				break;
			}
		}
		if (!found) {
			return false;
		}
	}
	return true;
}

int main(int argc, char** argv) {

	SdlLibrary sdlLibrary; // Ensure SDL is initialized and cleaned up properly
	VULKAN_HPP_DEFAULT_DISPATCHER.init();

	auto const window = SdlWindow("Hello Triangle", 800, 600);

	auto requiredInstanceExtensions = SdlLibrary::getSurfaceRequiredExtensions();

	requiredInstanceExtensions.push_back("VK_EXT_debug_utils");
	auto const validationLayer = "VK_LAYER_KHRONOS_validation";

	if (!checkInstanceExtensionSupport(requiredInstanceExtensions)) {
		throw std::runtime_error("Required instance extensions are not supported");
	}

	if (!checkInstanceLayersSupport(std::vector{validationLayer} )) {
		throw std::runtime_error("Validation layer is not supported");
	}

	constexpr vk::ApplicationInfo applicationInfo{
		.pApplicationName = "Hello Triangle",
		.applicationVersion = vk::makeVersion(1, 0, 0),
		.pEngineName = "No Engine",
		.engineVersion = vk::makeVersion(1, 0, 0),
		.apiVersion = vk::ApiVersion10
	};

	vk::StructureChain instanceCreateInfoStructureChain{
		vk::InstanceCreateInfo{
			.pApplicationInfo = &applicationInfo,
			.enabledLayerCount = 1,
			.ppEnabledLayerNames = &validationLayer,
			.enabledExtensionCount = static_cast<uint32_t>(requiredInstanceExtensions.size()),
			.ppEnabledExtensionNames = requiredInstanceExtensions.data(),
		},
		vk::DebugUtilsMessengerCreateInfoEXT{
			.messageSeverity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eError,
			.messageType = vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation,
			.pfnUserCallback = [](vk::DebugUtilsMessageSeverityFlagBitsEXT,
				vk::DebugUtilsMessageTypeFlagsEXT,
				vk::DebugUtilsMessengerCallbackDataEXT const* pCallbackData,
				void*) -> vk::Bool32 {
				std::cerr << "Validation layer: " << pCallbackData->pMessage << '\n';
				return VK_FALSE;
			},
			.pUserData = nullptr
		}
	};

	auto [result, uniqueInstance] = vk::createInstanceUnique(instanceCreateInfoStructureChain.get());
	if (result != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to create Vulkan instance");
	}

	VULKAN_HPP_DEFAULT_DISPATCHER.init(uniqueInstance.get());
	auto const uniqueSurface = window.createVulkanSurfaceUnique(*uniqueInstance);
	
	auto [enumeratePhysicalDevicesResult, physicalDevices] = uniqueInstance.get().enumeratePhysicalDevices();
	if (enumeratePhysicalDevicesResult != vk::Result::eSuccess || physicalDevices.empty()) {
		throw std::runtime_error("Failed to find a suitable GPU");
	}


	std::vector requiredDeviceExtensions = {
		vk::KHRSwapchainExtensionName
	};

	std::vector<uint32_t> graphicFamilyIndices{};
	std::vector<uint32_t> presentationFamilyIndices{};
	vk::PhysicalDevice physicalDevice = VK_NULL_HANDLE;

	for (auto physicalDevice1: physicalDevices) {
		bool requiredExtensionsSupported = checkDeviceExtensionsSupport(physicalDevice1, requiredDeviceExtensions);
		std::vector<uint32_t> physicalDevicePresentationFamilyIndices;
		std::vector<uint32_t> physicalDeviceGraphicFamilyIndices;
		
		auto physicalDeviceQueueFamilyProperties = physicalDevice1.getQueueFamilyProperties();

		for (int queueFamilyIndex = 0U; auto queueFamilyProperties: physicalDeviceQueueFamilyProperties) {
			if (queueFamilyProperties.queueFlags & vk::QueueFlagBits::eGraphics) physicalDeviceGraphicFamilyIndices.push_back(queueFamilyIndex);
			if (physicalDevice1.getSurfaceSupportKHR(queueFamilyIndex, *uniqueSurface).value) physicalDevicePresentationFamilyIndices.push_back(queueFamilyIndex);
			queueFamilyIndex++;
		}

		if (requiredExtensionsSupported && !physicalDeviceGraphicFamilyIndices.empty() && !physicalDevicePresentationFamilyIndices.empty()) {
			physicalDevice = physicalDevice1;
			graphicFamilyIndices = physicalDeviceGraphicFamilyIndices;
			presentationFamilyIndices = physicalDevicePresentationFamilyIndices;
			break;
		}
	}

	if (physicalDevice == VK_NULL_HANDLE) {
		throw std::runtime_error("Failed to find a suitable GPU with required extensions and queue families");
	}

	std::vector<vk::DeviceQueueCreateInfo> deviceQueueCreateInfos{};
	std::array queuePriorities = {1.0f, 1.0f};
	std::pair<uint32_t, uint32_t> graphicQueueIndex;
	std::pair<uint32_t, uint32_t> presentationQueueIndex;

	bool queueConfigured = false;
	for (auto graphicFamilyIndex: graphicFamilyIndices) {
		for (auto presentationFamilyIndex: presentationFamilyIndices) {
			if (graphicFamilyIndex == presentationFamilyIndex) {
				deviceQueueCreateInfos.push_back(
					vk::DeviceQueueCreateInfo{
						.queueFamilyIndex = graphicFamilyIndex,
						.queueCount = 1,
						.pQueuePriorities = queuePriorities.data()
					}
				);
				graphicQueueIndex = { graphicFamilyIndex, 0 };
				presentationQueueIndex = { presentationFamilyIndex, 0 };
				queueConfigured = true;
				break;
			}
		}
		if (queueConfigured) break;
	}

	if (!queueConfigured) {
		graphicQueueIndex = { graphicFamilyIndices[0], 0 };
		deviceQueueCreateInfos.push_back(
			vk::DeviceQueueCreateInfo{
				.queueFamilyIndex = graphicFamilyIndices[0],
				.queueCount = 1,
				.pQueuePriorities = queuePriorities.data()
			}
		);
		presentationQueueIndex = { presentationFamilyIndices[0], 0 };
		deviceQueueCreateInfos.push_back(
			vk::DeviceQueueCreateInfo{
				.queueFamilyIndex = presentationFamilyIndices[0],
				.queueCount = 1,
				.pQueuePriorities = queuePriorities.data()
			}
		);
	}

	auto [createDeviceResult, uniqueDevice] = physicalDevice.createDeviceUnique(
		vk::DeviceCreateInfo{
			.queueCreateInfoCount = static_cast<uint32_t>(deviceQueueCreateInfos.size()),
			.pQueueCreateInfos = deviceQueueCreateInfos.data(),
			.enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtensions.size()),
			.ppEnabledExtensionNames = requiredDeviceExtensions.data(),
		});
	if (createDeviceResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to create logical device");
	}

	vk::Queue graphicQueue = uniqueDevice->getQueue(graphicQueueIndex.first, graphicQueueIndex.second);
	vk::Queue presentationQueue = uniqueDevice->getQueue(presentationQueueIndex.first, presentationQueueIndex.second);

	auto [getSurfaceCapabilitiesResult, physicalDeviceSurfaceCapabilities] = physicalDevice.getSurfaceCapabilitiesKHR(uniqueSurface.get());
	if (getSurfaceCapabilitiesResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to get surface capabilities");
	}
	auto [getSurfaceFormatsResult, surfaceFormats] = physicalDevice.getSurfaceFormatsKHR(uniqueSurface.get());
	if (getSurfaceFormatsResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to get surface formats");
	}
	auto [getSurfacePresentModesResult, surfacePresentModes] = physicalDevice.getSurfacePresentModesKHR(uniqueSurface.get());
	if (getSurfacePresentModesResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to get surface present modes");
	}

	auto swapchainImageFormat = surfaceFormats.front().format;
	auto swapchainColorSpace = surfaceFormats.front().colorSpace;
	auto swapchainExtent = physicalDeviceSurfaceCapabilities.currentExtent;
	auto swapchainPresentMode = std::ranges::find(surfacePresentModes, vk::PresentModeKHR::eFifo) != surfacePresentModes.end() ? vk::PresentModeKHR::eFifo : surfacePresentModes.front();

	auto [createSwapchainResult, uniqueSwapchain] = uniqueDevice->createSwapchainKHRUnique(
		vk::SwapchainCreateInfoKHR{
			.surface = *uniqueSurface,
			.minImageCount = physicalDeviceSurfaceCapabilities.minImageCount,
			.imageFormat = swapchainImageFormat,
			.imageColorSpace = swapchainColorSpace,
			.imageExtent = swapchainExtent,
			.imageArrayLayers = 1,
			.imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
			.imageSharingMode = vk::SharingMode::eExclusive,
			.queueFamilyIndexCount = 0,
			.pQueueFamilyIndices = nullptr,
			.preTransform = physicalDeviceSurfaceCapabilities.currentTransform,
			.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
			.presentMode = swapchainPresentMode,
			.clipped = vk::True,
			.oldSwapchain = nullptr
		}
	);
	if (createSwapchainResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to create swapchain");
	}

	auto [getSwapchainImagesResult, swapchainImages] = uniqueDevice->getSwapchainImagesKHR(*uniqueSwapchain);
	if (getSwapchainImagesResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to get swapchain images");
	}
	auto imageCount = static_cast<uint32_t>(swapchainImages.size());

	std::vector<vk::UniqueImageView> uniqueImageViews{};
	uniqueImageViews.reserve(swapchainImages.size());
	for (auto image: swapchainImages) {
		auto [createImageViewResult, uniqueImageView] = uniqueDevice->createImageViewUnique(
			vk::ImageViewCreateInfo{
				.image = image,
				.viewType = vk::ImageViewType::e2D,
				.format = swapchainImageFormat,
				.components = vk::ComponentMapping{
					.r = vk::ComponentSwizzle::eIdentity,
					.g = vk::ComponentSwizzle::eIdentity,
					.b = vk::ComponentSwizzle::eIdentity,
					.a = vk::ComponentSwizzle::eIdentity
				},
				.subresourceRange = vk::ImageSubresourceRange{
					.aspectMask = vk::ImageAspectFlagBits::eColor,
					.baseMipLevel = 0,
					.levelCount = 1,
					.baseArrayLayer = 0,
					.layerCount = 1
				}
			});
		if (createImageViewResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to create image view");
		}
		uniqueImageViews.push_back( std::move(uniqueImageView));
	}

	vk::AttachmentDescription swapchainAttachmentDescription{
		.format = swapchainImageFormat,
		.samples = vk::SampleCountFlagBits::e1,
		.loadOp = vk::AttachmentLoadOp::eClear,
		.storeOp = vk::AttachmentStoreOp::eStore,
		.stencilLoadOp = vk::AttachmentLoadOp::eDontCare,
		.stencilStoreOp = vk::AttachmentStoreOp::eDontCare,
		.initialLayout = vk::ImageLayout::eUndefined,
		.finalLayout = vk::ImageLayout::ePresentSrcKHR
	};

	vk::AttachmentReference swapchainAttachmentReference{
		.attachment = 0,
		.layout = vk::ImageLayout::eColorAttachmentOptimal
	};

	vk::SubpassDescription swapchainSubpassDescription{
		.pipelineBindPoint = vk::PipelineBindPoint::eGraphics,
		.colorAttachmentCount = 1,
		.pColorAttachments = &swapchainAttachmentReference
	};

	std::array swapchainSubpassDependencies{
		vk::SubpassDependency{
			.srcSubpass = vk::SubpassExternal,
			.dstSubpass = 0,
			.srcStageMask = vk::PipelineStageFlagBits::eTopOfPipe,
			.dstStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput,
			.srcAccessMask = {},
			.dstAccessMask = vk::AccessFlagBits::eColorAttachmentWrite,
			.dependencyFlags = vk::DependencyFlagBits::eByRegion
		},
		vk::SubpassDependency{
			.srcSubpass = 0,
			.dstSubpass = vk::SubpassExternal,
			.srcStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput,
			.dstStageMask = vk::PipelineStageFlagBits::eBottomOfPipe,
			.srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite,
			.dstAccessMask = {},
			.dependencyFlags = vk::DependencyFlagBits::eByRegion
		}
	};

	auto [renderPassCreateResult, uniqueRenderPass] = uniqueDevice->createRenderPassUnique(
		vk::RenderPassCreateInfo{
			.attachmentCount = 1,
			.pAttachments = &swapchainAttachmentDescription,
			.subpassCount = 1,
			.pSubpasses = &swapchainSubpassDescription,
			.dependencyCount = static_cast<uint32_t>(swapchainSubpassDependencies.size()),
			.pDependencies = swapchainSubpassDependencies.data()
		}
	);
	if (renderPassCreateResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to create render pass");
	}

	std::vector<vk::UniqueFramebuffer> uniqueFramebuffers{};
	uniqueFramebuffers.reserve(imageCount);
	for (auto& imageView: uniqueImageViews) {
		auto [createFramebufferResult, uniqueFramebuffer] = uniqueDevice->createFramebufferUnique(
			vk::FramebufferCreateInfo{
				.renderPass = *uniqueRenderPass,
				.attachmentCount = 1,
				.pAttachments = &imageView.get(),
				.width = swapchainExtent.width,
				.height = swapchainExtent.height,
				.layers = 1
			}
		);
		if (createFramebufferResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to create framebuffer");
		}
		uniqueFramebuffers.push_back(std::move(uniqueFramebuffer));
	}

	std::array triangleVertices{ 
		 // positions|colors
		 0.0f, -0.5f, 1.0f, 0.0f, 0.0f,
		 0.5f,  0.5f, 0.0f, 1.0f, 0.0f,
		-0.5f,  0.5f, 0.0f, 0.0f, 1.0f
	};

	auto [createBufferResult, uniqueVertexBuffer] = uniqueDevice->createBufferUnique(
		vk::BufferCreateInfo{
		.size = sizeof(triangleVertices),
		.usage = vk::BufferUsageFlagBits::eVertexBuffer,
		.sharingMode = vk::SharingMode::eExclusive
		});
	if (createBufferResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to create vertex buffer");
	}

	auto vertexBufferMemoryRequirements = uniqueDevice->getBufferMemoryRequirements(*uniqueVertexBuffer);
	auto memoryProperties = physicalDevice.getMemoryProperties();

	std::optional<uint32_t> vertexBufferMemoryTypeIndex{0};
	for (uint32_t memoryTypeIndex = 0; memoryTypeIndex < memoryProperties.memoryTypeCount; memoryTypeIndex++) {
		if (vertexBufferMemoryRequirements.memoryTypeBits & 1 << memoryTypeIndex &&
			memoryProperties.memoryTypes[memoryTypeIndex].propertyFlags & vk::MemoryPropertyFlagBits::eHostVisible &&
			memoryProperties.memoryTypes[memoryTypeIndex].propertyFlags & vk::MemoryPropertyFlagBits::eHostCoherent) {
			vertexBufferMemoryTypeIndex = memoryTypeIndex;
			break;
		}
	}
	if (!vertexBufferMemoryTypeIndex.has_value()) {
		throw std::runtime_error("Failed to find suitable memory type for vertex buffer");
	}

	auto [allocateMemoryResult, uniqueVertexBufferMemory] = uniqueDevice->allocateMemoryUnique(
		vk::MemoryAllocateInfo{
			.allocationSize = vertexBufferMemoryRequirements.size,
			.memoryTypeIndex = vertexBufferMemoryTypeIndex.value()
		}
	);
	if (allocateMemoryResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to allocate vertex buffer memory");
	}

	if (auto allocateVertexBufferMemoryResult = uniqueDevice->bindBufferMemory(*uniqueVertexBuffer, *uniqueVertexBufferMemory, 0); allocateVertexBufferMemoryResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to bind vertex buffer memory");
	}

	// Map memory and copy vertex data
	auto [mapMemoryResult, vertexBufferData] = uniqueDevice->mapMemory(uniqueVertexBufferMemory.get(), 0, vertexBufferMemoryRequirements.size);
	if (mapMemoryResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to map vertex buffer memory");
	}
	std::memcpy(vertexBufferData, triangleVertices.data(), sizeof(triangleVertices));
	uniqueDevice->unmapMemory(uniqueVertexBufferMemory.get());

	std::fstream vertexShaderFile("shaders/triangle.vert.spv", std::ios::binary | std::ios::ate | std::ios::in);
	if (!vertexShaderFile.is_open()) {
		throw std::runtime_error("Failed to open vertex shader file");
	}
	auto vertexShaderFileSize = vertexShaderFile.tellg();
	std::vector<char> vertexShaderCode(vertexShaderFileSize);
	vertexShaderFile.seekg(0);
	vertexShaderFile.read(vertexShaderCode.data(), vertexShaderFileSize);

	auto [vertexShaderModuleCreateResult, uniqueVertexShaderModule] = uniqueDevice->createShaderModuleUnique(
		vk::ShaderModuleCreateInfo{
			.codeSize = vertexShaderCode.size(),
			.pCode = reinterpret_cast<uint32_t const*>(vertexShaderCode.data())
		}
	);
	if (vertexShaderModuleCreateResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to create vertex shader module");
	}

	std::fstream fragmentShaderModule("shaders/triangle.frag.spv", std::ios::binary | std::ios::ate | std::ios::in);
	if (!fragmentShaderModule.is_open()) {
		throw std::runtime_error("Failed to open fragment shader file");
	}
	auto fragmentShaderFileSize = fragmentShaderModule.tellg();
	std::vector<char> fragmentShaderCode(fragmentShaderFileSize);
	fragmentShaderModule.seekg(0);
	fragmentShaderModule.read(fragmentShaderCode.data(), fragmentShaderFileSize);

	auto [fragmentShaderModuleCreateResult, uniqueFragmentShaderModule] = uniqueDevice->createShaderModuleUnique(
		vk::ShaderModuleCreateInfo{
			.codeSize = fragmentShaderCode.size(),
			.pCode = reinterpret_cast<uint32_t const*>(fragmentShaderCode.data())
		}
	);
	if (fragmentShaderModuleCreateResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to create fragment shader module");
	}

	std::vector shaderStages = {
		vk::PipelineShaderStageCreateInfo {
			.stage = vk::ShaderStageFlagBits::eVertex,
			.module = *uniqueVertexShaderModule,
			.pName = "main"
		},
		vk::PipelineShaderStageCreateInfo {
			.stage = vk::ShaderStageFlagBits::eFragment,
			.module = *uniqueFragmentShaderModule,
			.pName = "main"
		}
	};

	auto [createPipelineLayoutResult, uniquePipelineLayout] = uniqueDevice->createPipelineLayoutUnique(
		vk::PipelineLayoutCreateInfo{}
	);
	if (createPipelineLayoutResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to create pipeline layout");
	}

	vk::VertexInputBindingDescription vertexInputBinding{
		.binding = 0,
		.stride = sizeof(float) * 5,
		.inputRate = vk::VertexInputRate::eVertex
	};

	vk::VertexInputAttributeDescription vertexInputAttributes[2]{
		{
			.location = 0,
			.binding = 0,
			.format = vk::Format::eR32G32Sfloat,
			.offset = 0
		},
		{
			.location = 1,
			.binding = 0,
			.format = vk::Format::eR32G32B32Sfloat,
			.offset = 2 * sizeof(float)
		}
	};

	vk::PipelineVertexInputStateCreateInfo vertexInputStateCreateInfo{
		.vertexBindingDescriptionCount = 1,
		.pVertexBindingDescriptions = &vertexInputBinding,
		.vertexAttributeDescriptionCount = 2,
		.pVertexAttributeDescriptions = vertexInputAttributes
	};

	vk::PipelineInputAssemblyStateCreateInfo inputAssemblyStateCreateInfo{
		.topology = vk::PrimitiveTopology::eTriangleList,
		.primitiveRestartEnable = vk::False
	};

	vk::PipelineRasterizationStateCreateInfo rasterizationStateCreateInfo{
		.depthClampEnable = vk::False ,
		.rasterizerDiscardEnable = vk::False,
		.polygonMode = vk::PolygonMode::eFill,
		.cullMode = vk::CullModeFlagBits::eBack,
		.frontFace = vk::FrontFace::eClockwise,
		.depthBiasEnable = vk::False,
		.lineWidth = 1.0f
	};

	vk::PipelineMultisampleStateCreateInfo multisampleStateCreateInfo{
		.rasterizationSamples = vk::SampleCountFlagBits::e1,
		.sampleShadingEnable = vk::False
	};

	vk::PipelineDepthStencilStateCreateInfo depthStencilStateCreateInfo{
		.depthTestEnable = vk::False,
		.stencilTestEnable = vk::False
	};

	vk::PipelineColorBlendAttachmentState colorBlendAttachmentState{
		.blendEnable = vk::False,
		.colorWriteMask = vk::ColorComponentFlagBits::eR |
						  vk::ColorComponentFlagBits::eG |
						  vk::ColorComponentFlagBits::eB |
						  vk::ColorComponentFlagBits::eA
	};

	vk::PipelineColorBlendStateCreateInfo colorBlendStateCreateInfo{
		.logicOpEnable = vk::False,
		.attachmentCount = 1,
		.pAttachments = &colorBlendAttachmentState
	};

	vk::Viewport viewport{
		.x = 0.0f,
		.y = 0.0f,
		.width = static_cast<float>(swapchainExtent.width),
		.height = static_cast<float>(swapchainExtent.height),
		.minDepth = 0.0f,
		.maxDepth = 1.0f
	};

	vk::Rect2D scissor{
		.offset = vk::Offset2D{0, 0},
		.extent = swapchainExtent
	};

	vk::PipelineViewportStateCreateInfo viewPortStateCreateInfo{
		.viewportCount = 1,
		.pViewports = &viewport,
		.scissorCount = 1,
		.pScissors = &scissor
	};

	auto [uniqueGraphicsPipelineResult, uniqueGraphicsPipeline] = uniqueDevice->createGraphicsPipelineUnique(
		nullptr,
		vk::GraphicsPipelineCreateInfo{
			.stageCount = static_cast<uint32_t>(shaderStages.size()),
			.pStages = shaderStages.data(),
			.pVertexInputState = &vertexInputStateCreateInfo,
			.pInputAssemblyState = &inputAssemblyStateCreateInfo,
			.pViewportState = &viewPortStateCreateInfo,
			.pRasterizationState = &rasterizationStateCreateInfo,
			.pMultisampleState = &multisampleStateCreateInfo,
			.pDepthStencilState = &depthStencilStateCreateInfo,
			.pColorBlendState = &colorBlendStateCreateInfo,
			.layout = uniquePipelineLayout.get(),
			.renderPass = uniqueRenderPass.get(),
			.subpass = 0
		}
	);
	if (uniqueGraphicsPipelineResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to create graphics pipeline.");
	}

	auto [createCommandPoolResult, uniqueCommandPool] = uniqueDevice->createCommandPoolUnique(
		vk::CommandPoolCreateInfo{
			.queueFamilyIndex = graphicQueueIndex.first
		}
	);
	if (createCommandPoolResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to create command pool");
	}

	auto [allocateCommandBuffersResult, uniqueCommandBuffer] = uniqueDevice->allocateCommandBuffersUnique(
		vk::CommandBufferAllocateInfo{
			.commandPool = *uniqueCommandPool,
			.level = vk::CommandBufferLevel::ePrimary,
			.commandBufferCount = imageCount
		}
	);
	if (allocateCommandBuffersResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to allocate command buffers");
	}

	vk::ClearValue clearValue{
		.color = vk::ClearColorValue{std::array{0.0f, 0.0f, 0.0f, 1.0f}}
	};

	for (uint32_t frameIndex = 0U; auto& commandBuffer : uniqueCommandBuffer) {
		if (auto beginCommandBufferResult = commandBuffer->begin(vk::CommandBufferBeginInfo{
			.flags = vk::CommandBufferUsageFlagBits::eSimultaneousUse
		}); beginCommandBufferResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to begin recording command buffer");
		}
		commandBuffer->beginRenderPass(
			vk::RenderPassBeginInfo{
				.renderPass = *uniqueRenderPass,
				.framebuffer = uniqueFramebuffers[frameIndex].get(),
				.renderArea = vk::Rect2D{
					.offset = vk::Offset2D{ .x = 0, .y = 0},
					.extent = swapchainExtent
				},
				.clearValueCount = 1,
				.pClearValues = &clearValue
			},
			vk::SubpassContents::eInline
		);
		commandBuffer->bindPipeline(vk::PipelineBindPoint::eGraphics, *uniqueGraphicsPipeline);
		commandBuffer->bindVertexBuffers(0, {*uniqueVertexBuffer}, {0});
		commandBuffer->draw(triangleVertices.size() / 5, 1, 0, 0);
		commandBuffer->endRenderPass();
		if (auto endCommandBufferResult = commandBuffer->end(); endCommandBufferResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to end recording command buffer");
		}
		frameIndex++;
	}

	// Main loop
	// In the main loop
	SDL_Event event;
	bool running = true;
	uint32_t currentFrame = 0U;
	std::vector<vk::UniqueSemaphore> imageAvailableSemaphores{};
	std::vector<vk::UniqueSemaphore> renderFinishedSemaphores{};
	std::vector<vk::UniqueFence> inFlightFences{};
	imageAvailableSemaphores.reserve(imageCount);
	renderFinishedSemaphores.reserve(imageCount);
	inFlightFences.reserve(imageCount);
	for (uint32_t i = 0; i < imageCount; i++) {
		auto [createImageAvailableSemaphoreResult, imageAvailableSemaphore] = uniqueDevice->createSemaphoreUnique({});
		if (createImageAvailableSemaphoreResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to create image available semaphore");
		}
		imageAvailableSemaphores.push_back(std::move(imageAvailableSemaphore));
		auto [createRenderFinishedSemaphoreResult, renderFinishedSemaphore] = uniqueDevice->createSemaphoreUnique({});
		if (createRenderFinishedSemaphoreResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to create render finished semaphore");
		}
		renderFinishedSemaphores.push_back(std::move(renderFinishedSemaphore));
		auto [createInFlightFenceResult, inFlightFence] = uniqueDevice->createFenceUnique(vk::FenceCreateInfo{ .flags = vk::FenceCreateFlagBits::eSignaled });
		if (createInFlightFenceResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to create in-flight fence");
		}
		inFlightFences.push_back(std::move(inFlightFence));
	}

	vk::PipelineStageFlags pipelineStageFlags = vk::PipelineStageFlagBits::eColorAttachmentOutput;

	while (running){

		while (SDL_PollEvent(&event)) {
			switch (event.type) {
			case SDL_QUIT:
				running = false;
				break;
			case SDL_KEYDOWN:
				if (event.key.keysym.sym == SDLK_ESCAPE) {
					running = false;
				}
			default: break;
			}
		}

		if (auto waitFenceResult = uniqueDevice->waitForFences(*inFlightFences[currentFrame], vk::True, UINT64_MAX); waitFenceResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to wait for fence");
		}
		if (auto resetFenceResult = uniqueDevice->resetFences(*inFlightFences[currentFrame]); resetFenceResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to reset fence");
		}

		auto [acquireNextImageResult, currentImageIndex] = uniqueDevice->acquireNextImageKHR(*uniqueSwapchain, UINT64_MAX, *imageAvailableSemaphores[currentFrame], nullptr);
		if (acquireNextImageResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to acquire next image");
		}

		auto submitResult = graphicQueue.submit(
			{ vk::SubmitInfo{
				.waitSemaphoreCount = 1,
				.pWaitSemaphores = &imageAvailableSemaphores[currentFrame].get(),
				.pWaitDstStageMask = &pipelineStageFlags,
				.commandBufferCount = 1,
				.pCommandBuffers = &uniqueCommandBuffer[currentImageIndex].get(),
				.signalSemaphoreCount = 1,
				.pSignalSemaphores = &renderFinishedSemaphores[currentFrame].get()
			} }, inFlightFences[currentFrame].get());
		if (submitResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to submit draw command buffer");
		}
		auto presentResult = presentationQueue.presentKHR(
			vk::PresentInfoKHR{
				.waitSemaphoreCount = 1,
				.pWaitSemaphores = &renderFinishedSemaphores[currentFrame].get(),
				.swapchainCount = 1,
				.pSwapchains = &uniqueSwapchain.get(),
				.pImageIndices = &currentImageIndex
			}
		);
		if (presentResult != vk::Result::eSuccess) {
			throw std::runtime_error("Failed to present swapchain image");
		}
		currentFrame = currentFrame + 1 < imageCount ? currentFrame + 1 : 0;
	}
	if (auto waitIdleResult = uniqueDevice->waitIdle(); waitIdleResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to wait for device idle");
	}
	return 0;
}