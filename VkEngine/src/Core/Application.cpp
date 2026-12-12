#include "vpch.h"
#include "Application.h"

#include "GLFW/glfw3native.h"

namespace Vk
{

	constexpr int WINDOW_WIDTH{ 960 };
	constexpr int WINDOW_HEIGHT{ 540 };

	//currently needed validation layers(for debugging and stuff);
	const std::vector<const char*> vkValidationLayers{
		"VK_LAYER_KHRONOS_validation"
	};

	//currently needed device extensions(extensions for the specific graphics cards(device));
	const std::vector<const char*> vkDeviceExtensions{
		VK_KHR_SWAPCHAIN_EXTENSION_NAME
	};

#ifdef VK_DEBUG
	constexpr bool vkEnableValidationLayers{ true };
#else
	constexpr bool vkEnableValidationLayers{ false };
#endif

	//uhh, debug callback function;
	static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
		VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
		VkDebugUtilsMessageTypeFlagsEXT messageType,
		const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
		void* pUserData) {

		std::cerr << "validation layer: " << pCallbackData->pMessage << std::endl;

		return VK_FALSE;
	}

	//create debug messenger function(loading the func)
	VkResult CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
		const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pDebugMessenger)
	{
		auto func{ (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT") };
		if (func != nullptr)
		{
			return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
		}
		else {
			return VK_ERROR_EXTENSION_NOT_PRESENT;
		}
	}
	//destroy debug messenger function(loading the func)
	void DestroyDebugUtilsMessengrEXT(VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger, const VkAllocationCallbacks* pAllocator)
	{
		auto func{ (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT") };
		if (func != nullptr)
		{
			func(instance, debugMessenger, pAllocator);
		}
	}

	//reading file
	static std::vector<char> readFile(const std::filesystem::path& filePath)
	{
		std::ifstream fileStream(filePath, std::ios::ate | std::ios::binary);

		if (!fileStream.is_open()) {
			throw std::runtime_error("Failed to open file!");
		}

		//reading the shader code;
		size_t fileSize{ static_cast<size_t>(fileStream.tellg()) };
		std::vector<char> buffer(fileSize);

		fileStream.seekg(0);
		fileStream.read(buffer.data(), fileSize);

		fileStream.close();

		return buffer;
	}

	void VkApp::run()
	{
		init_glfw();
		init_vulkan();
		main_loop();
		cleanup_vulkan();
		cleanup_glfw();
	}

	//vulkan boilerplate stuff
	void VkApp::init_glfw()
	{
		//initialize glfw
		if (!glfwInit())
		{
			throw std::runtime_error("Failed to Initialize GLFW!");
		}

		//create window
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API); //disabling opengl context creation on glfw;
		glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
		m_WindowHandle = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "VkEngine", nullptr, nullptr);
		if (!m_WindowHandle)
		{
			throw std::runtime_error("Failed to Create Window!");
		}
	}

	void VkApp::init_vulkan()
	{
		create_vk_instance();
		setup_vk_debug_messenger();
		create_vk_win_surface();
		select_vk_physical_device();
		create_vk_logical_device();
		create_vk_swapchain();
		create_vk_imageviews();
		create_vk_renderpass();
		create_vk_graphics_pipeline();
	}

	void VkApp::create_vk_instance()
	{
		//checking for validation layers
		if (vkEnableValidationLayers && !check_vk_validation_layer_support())
		{
			throw std::runtime_error("validation layers requested, but not available!");
		}

		//vk application info;
		VkApplicationInfo appInfo{};
		appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		appInfo.pApplicationName = "VkEngine";
		appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
		appInfo.pEngineName = "VkEngine";
		appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
		appInfo.apiVersion = VK_API_VERSION_1_2;

		//checking for available extensions and printing their names;
		uint32_t extension_count{};
		vkEnumerateInstanceExtensionProperties(nullptr, &extension_count, nullptr);
		std::vector<VkExtensionProperties> extensions(extension_count);
		vkEnumerateInstanceExtensionProperties(nullptr, &extension_count, extensions.data());

		std::println("VK: Available Extensions:");
		for (const auto& extension : extensions)
		{
			std::println("\t{}", extension.extensionName);
		}

		//vk instance create info
		VkInstanceCreateInfo createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		createInfo.pApplicationInfo = &appInfo;

		//glfw required extensions for window system interface and stuff
		auto glfwExtensions{ get_required_extensions() };
		createInfo.enabledExtensionCount = static_cast<uint32_t>(glfwExtensions.size());
		createInfo.ppEnabledExtensionNames = glfwExtensions.data();

		VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};

		//enabling validation layers while instance creation on debug mode
		if (vkEnableValidationLayers) {
			createInfo.enabledLayerCount = static_cast<uint32_t>(vkValidationLayers.size());
			createInfo.ppEnabledLayerNames = vkValidationLayers.data();

			populate_debug_messenger_createInfo(debugCreateInfo);
			createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT*)(&debugCreateInfo);
		}
		else {
			createInfo.enabledLayerCount = 0;
			createInfo.pNext = nullptr;
		}

		//creating vk instance
		if (vkCreateInstance(&createInfo, nullptr, &m_VkInstance) != VK_SUCCESS) {
			throw std::runtime_error("Failed to Create Vk Instance!");
		}
	}

	void VkApp::setup_vk_debug_messenger()
	{
		if (!vkEnableValidationLayers) return;

		VkDebugUtilsMessengerCreateInfoEXT createInfo{};
		populate_debug_messenger_createInfo(createInfo);

		if (CreateDebugUtilsMessengerEXT(m_VkInstance, &createInfo, nullptr, &m_VkDebugMessenger) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to setup vk debug messenger");
		}
	}

	void VkApp::create_vk_win_surface()
	{
		if (glfwCreateWindowSurface(m_VkInstance, m_WindowHandle, nullptr, &m_VkWinSurface) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create window surface!");
		}
	}

	void VkApp::select_vk_physical_device()
	{
		uint32_t deviceCount{};
		vkEnumeratePhysicalDevices(m_VkInstance, &deviceCount, nullptr);

		if (deviceCount == 0)
			throw std::runtime_error("Failed to find a physical device with vulkan support!");

		std::println("number of physical devices: {}", deviceCount);

		std::vector<VkPhysicalDevice> physicalDevices(deviceCount);
		vkEnumeratePhysicalDevices(m_VkInstance, &deviceCount, physicalDevices.data());

		std::multimap<int, VkPhysicalDevice> deviceCandidates{};

		//looping through the available physical devices and selecting one based on the requirements that we require
		std::println("Physical Device Specifications: ");
		int i{};
		for (const auto& device : physicalDevices)
		{
			std::println("Device {}:", i);
			int score{ is_vk_physical_device_suitable(device) };
			deviceCandidates.insert(std::make_pair(score, device));
			i++;
		}

		if (deviceCandidates.rbegin()->first > 0) {
			m_VkPhysicalDevice = deviceCandidates.rbegin()->second;
		}
		else {
			throw std::runtime_error("Failed to find a suitable GPU!");
		}

	}

	void VkApp::create_vk_logical_device()
	{
		QueueFamilyIndices indices{ find_vk_queue_families(m_VkPhysicalDevice) };

		std::vector<VkDeviceQueueCreateInfo> queueCreateInfos{};
		std::set<uint32_t> uniqueQueueFamilies{ indices.m_GraphicsFamily.value(), indices.m_PresentFamily.value() };

		float queuePriority{ 1.0f };
		for (uint32_t queueFamily : uniqueQueueFamilies)
		{
			//specifying the queue family and no of queues for the logical device;
			VkDeviceQueueCreateInfo queueCreateInfo{};
			queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
			queueCreateInfo.queueFamilyIndex = queueFamily;
			queueCreateInfo.queueCount = 1;
			queueCreateInfo.pQueuePriorities = &queuePriority;
			queueCreateInfos.push_back(queueCreateInfo);
		}

		//device features
		VkPhysicalDeviceFeatures deviceFeatures{};

		//logical device creation
		VkDeviceCreateInfo deviceCreateInfo{};
		deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
		deviceCreateInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
		deviceCreateInfo.pQueueCreateInfos = queueCreateInfos.data(); //we can create multiple queue family

		deviceCreateInfo.pEnabledFeatures = &deviceFeatures;

		deviceCreateInfo.enabledExtensionCount = static_cast<uint32_t>(vkDeviceExtensions.size());
		deviceCreateInfo.ppEnabledExtensionNames = vkDeviceExtensions.data();

		if (vkCreateDevice(m_VkPhysicalDevice, &deviceCreateInfo, nullptr, &m_VkDevice) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create vk logical device!");
		}

		//retreiving the handle for the graphics command queue and presentation command queue from the logical device;
		vkGetDeviceQueue(m_VkDevice, indices.m_GraphicsFamily.value(), 0, &m_GraphicsQueue);
		vkGetDeviceQueue(m_VkDevice, indices.m_PresentFamily.value(), 0, &m_PresentQueue);
	}

	void VkApp::create_vk_swapchain()
	{
		SwapChainSupportDetails swapChainSupport{ query_vk_swapchain_support(m_VkPhysicalDevice) };

		VkSurfaceFormatKHR surfaceFormat{ choose_vk_swapchain_surface_format(swapChainSupport.formats) };
		VkPresentModeKHR presentMode{ choose_vk_swapchain_surface_presentmode(swapChainSupport.presentModes) };
		VkExtent2D swapExtent{ choose_vk_swapchain_extent(swapChainSupport.capabilities) };

		uint32_t imageCount{ swapChainSupport.capabilities.minImageCount + 1 };

		if (swapChainSupport.capabilities.maxImageCount > 0 && imageCount > swapChainSupport.capabilities.maxImageCount)
			imageCount = swapChainSupport.capabilities.maxImageCount;

		//creating the swap chain
		VkSwapchainCreateInfoKHR createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		createInfo.surface = m_VkWinSurface;

		//specifying the details of swap chain images
		createInfo.minImageCount = imageCount;
		createInfo.imageFormat = surfaceFormat.format;
		createInfo.imageColorSpace = surfaceFormat.colorSpace;
		createInfo.imageExtent = swapExtent;
		createInfo.imageArrayLayers = 1;
		createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

		//queue family indices
		QueueFamilyIndices indices{ find_vk_queue_families(m_VkPhysicalDevice) };
		uint32_t queueFamilyIndices[2]{ indices.m_GraphicsFamily.value(), indices.m_PresentFamily.value() };

		if (indices.m_GraphicsFamily != indices.m_PresentFamily)
		{
			createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
			createInfo.queueFamilyIndexCount = 2;
			createInfo.pQueueFamilyIndices = queueFamilyIndices;
		}
		else
		{
			createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
			createInfo.queueFamilyIndexCount = 0;
			createInfo.pQueueFamilyIndices = nullptr;
		}

		createInfo.preTransform = swapChainSupport.capabilities.currentTransform;
		createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;

		createInfo.presentMode = presentMode;
		createInfo.clipped = VK_TRUE;

		//this is for when a swap chain is recreated when a window is resized and shi, null for now;
		createInfo.oldSwapchain = VK_NULL_HANDLE;

		//creating it
		if (vkCreateSwapchainKHR(m_VkDevice, &createInfo, nullptr, &m_VkSwapchain) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create vk swapchain!");
		}

		//retreiving the swap chain image handles to render to
		vkGetSwapchainImagesKHR(m_VkDevice, m_VkSwapchain, &imageCount, nullptr);
		m_VkSwapchainImages.resize(imageCount);
		vkGetSwapchainImagesKHR(m_VkDevice, m_VkSwapchain, &imageCount, m_VkSwapchainImages.data());

		//storing sm swapchain data
		m_VkSwapchainImageFormat = surfaceFormat.format;
		m_VkSwapchainExtent = swapExtent;
	}

	void VkApp::create_vk_imageviews()
	{
		m_VkSwapchainImageViews.resize(m_VkSwapchainImages.size());

		for (int i{}; i < m_VkSwapchainImages.size(); i++)
		{
			VkImageViewCreateInfo createInfo{};
			createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			createInfo.image = m_VkSwapchainImages[i];
			createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
			createInfo.format = m_VkSwapchainImageFormat;

			createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
			createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
			createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
			createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

			createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			createInfo.subresourceRange.baseMipLevel = 0;
			createInfo.subresourceRange.levelCount = 1;
			createInfo.subresourceRange.baseArrayLayer = 0;
			createInfo.subresourceRange.layerCount = 1;

			if (vkCreateImageView(m_VkDevice, &createInfo, nullptr, &m_VkSwapchainImageViews[i]) != VK_SUCCESS) {
				throw std::runtime_error("Failed to create image views!");
			}
		}
	}

	void VkApp::create_vk_renderpass()
	{
		//color attachment for the framebuffer;
		VkAttachmentDescription colorAttachment{};
		colorAttachment.format = m_VkSwapchainImageFormat;
		colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
		colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		//dont care cuz rn we dont have stencil buffers or shi like that
		colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

		//color attachment refs;
		VkAttachmentReference colorAttachmentRef{};
		colorAttachmentRef.attachment = 0;
		colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		//subpass
		VkSubpassDescription subpass{};
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &colorAttachmentRef;

		//renderpass object
		VkRenderPassCreateInfo renderPassInfo{};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		renderPassInfo.attachmentCount = 1;
		renderPassInfo.pAttachments = &colorAttachment;
		renderPassInfo.subpassCount = 1;
		renderPassInfo.pSubpasses = &subpass;

		if (vkCreateRenderPass(m_VkDevice, &renderPassInfo, nullptr, &m_VkRenderPass) != VK_SUCCESS)
			throw std::runtime_error("Failed to create vk renderpass!");
	}

	void VkApp::create_vk_graphics_pipeline()
	{
		auto vertexShaderCode{ readFile("assets/shaders/vertex.spv") };
		auto fragmentShaderCode{ readFile("assets/shaders/fragment.spv") };

		//std::println("VertexShaderCodeSize: {}", vertexShaderCode.size());
		//std::println("FragmentShaderCodeSize: {}", fragmentShaderCode.size());

		//shader module creation
		VkShaderModule vertexShaderModule{ create_vk_shader_module(vertexShaderCode) };
		VkShaderModule fragmentShaderModule{ create_vk_shader_module(fragmentShaderCode) };

		//shader stage creation
		//vertex shader
		VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
		vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
		vertShaderStageInfo.module = vertexShaderModule;
		vertShaderStageInfo.pName = "main";

		//fragment shader
		VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
		fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		fragShaderStageInfo.module = fragmentShaderModule;
		fragShaderStageInfo.pName = "main";

		VkPipelineShaderStageCreateInfo shaderStages[]{ vertShaderStageInfo, fragShaderStageInfo };

		//vertex input
		VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
		vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		vertexInputInfo.vertexBindingDescriptionCount = 0;
		vertexInputInfo.pVertexBindingDescriptions = nullptr;
		vertexInputInfo.vertexAttributeDescriptionCount = 0;
		vertexInputInfo.pVertexAttributeDescriptions = nullptr;

		//input assembly
		VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo{};
		inputAssemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		inputAssemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		inputAssemblyInfo.primitiveRestartEnable = VK_FALSE;

		//viewports and scissors
		VkViewport viewport{};
		viewport.x = 0.0f, viewport.y = 0.0f;
		viewport.width = static_cast<float>(m_VkSwapchainExtent.width);
		viewport.height = static_cast<float>(m_VkSwapchainExtent.height);
		viewport.minDepth = 0.0f, viewport.maxDepth = 1.0f;

		VkRect2D scissor{};
		scissor.offset = { 0, 0 };
		scissor.extent = m_VkSwapchainExtent;

		//dynamic state
		std::array<VkDynamicState, 2> dynamicStates {
			VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR
		};
		VkPipelineDynamicStateCreateInfo dynamicStateInfo{};
		dynamicStateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		dynamicStateInfo.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
		dynamicStateInfo.pDynamicStates = dynamicStates.data();

		//viewport state;
		VkPipelineViewportStateCreateInfo viewportStateInfo{};
		viewportStateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewportStateInfo.viewportCount = 1;
		viewportStateInfo.pViewports = &viewport;
		viewportStateInfo.scissorCount = 1;
		viewportStateInfo.pScissors = &scissor;

		//rasterizer state
		VkPipelineRasterizationStateCreateInfo rasterizer{};
		rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterizer.depthClampEnable = VK_FALSE;
		rasterizer.rasterizerDiscardEnable = VK_FALSE;
		rasterizer.lineWidth = 1.0f;
		rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
		rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
		rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;
		rasterizer.depthBiasEnable = VK_FALSE;
		rasterizer.depthBiasConstantFactor = 0.0f;
		rasterizer.depthBiasClamp = 0.0f;
		rasterizer.depthBiasSlopeFactor = 0.0f;

		//multisampling, rn its disabled, will be dealt with later when multisampling is required;
		VkPipelineMultisampleStateCreateInfo multisampleStateInfo{};
		multisampleStateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		multisampleStateInfo.sampleShadingEnable = VK_FALSE;
		multisampleStateInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
		multisampleStateInfo.minSampleShading = 1.0f;
		multisampleStateInfo.pSampleMask = nullptr;
		multisampleStateInfo.alphaToCoverageEnable = VK_FALSE;
		multisampleStateInfo.alphaToOneEnable = VK_FALSE;

		//TODO: depth and stencil testing at a later time;

		//color blending(disabled for now);
		//only 1 for now cuz we only have one framebuffer;
		VkPipelineColorBlendAttachmentState colorBlendAttachment{}; //per-framebuffer struct;
		colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
		colorBlendAttachment.blendEnable = VK_FALSE;
		colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
		colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO;
		colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
		colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
		colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
		colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
		//color blend info to attach all the per framebuffer blending attachments, it is also used to 
		//define the global color blending state;
		VkPipelineColorBlendStateCreateInfo colorBlendingInfo{};
		colorBlendingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		colorBlendingInfo.logicOpEnable = VK_FALSE;
		colorBlendingInfo.logicOp = VK_LOGIC_OP_COPY;
		colorBlendingInfo.attachmentCount = 1;
		colorBlendingInfo.pAttachments = &colorBlendAttachment; // per-framebuffer attachments;
		colorBlendingInfo.blendConstants[0] = 0.0f;
		colorBlendingInfo.blendConstants[1] = 0.0f;
		colorBlendingInfo.blendConstants[2] = 0.0f;
		colorBlendingInfo.blendConstants[3] = 0.0f;

		//pipeline layout(empty for now, used to setup uniform variables and stuff in shaders);
		VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
		pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipelineLayoutInfo.setLayoutCount = 0;
		pipelineLayoutInfo.pSetLayouts = nullptr;
		pipelineLayoutInfo.pushConstantRangeCount = 0;
		pipelineLayoutInfo.pPushConstantRanges = nullptr;

		if (vkCreatePipelineLayout(m_VkDevice, &pipelineLayoutInfo, nullptr, &m_VkPipelineLayout) != VK_SUCCESS)
			throw std::runtime_error("Failed to create vk pipeline layout!");

		//graphics pipeline creation
		VkGraphicsPipelineCreateInfo graphicsPipelineInfo{};
		graphicsPipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		graphicsPipelineInfo.stageCount = 2;
		graphicsPipelineInfo.pStages = shaderStages;
		graphicsPipelineInfo.pVertexInputState = &vertexInputInfo;
		graphicsPipelineInfo.pInputAssemblyState = &inputAssemblyInfo;
		graphicsPipelineInfo.pViewportState = &viewportStateInfo;
		graphicsPipelineInfo.pRasterizationState = &rasterizer;
		graphicsPipelineInfo.pMultisampleState = &multisampleStateInfo;
		graphicsPipelineInfo.pDepthStencilState = nullptr;
		graphicsPipelineInfo.pColorBlendState = &colorBlendingInfo;
		graphicsPipelineInfo.pDynamicState = &dynamicStateInfo;
		graphicsPipelineInfo.layout = m_VkPipelineLayout;
		graphicsPipelineInfo.renderPass = m_VkRenderPass;
		graphicsPipelineInfo.subpass = 0; //index of the subpas;
		graphicsPipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
		graphicsPipelineInfo.basePipelineIndex = -1;

		if (vkCreateGraphicsPipelines(m_VkDevice, VK_NULL_HANDLE, 1, &graphicsPipelineInfo, nullptr, &m_VkGraphicsPipeline) != VK_SUCCESS)
			throw std::runtime_error("Failed to create vk graphics pipeline!");

		//clean up
		vkDestroyShaderModule(m_VkDevice, vertexShaderModule, nullptr);
		vkDestroyShaderModule(m_VkDevice, fragmentShaderModule, nullptr);
	}

	void VkApp::cleanup_vulkan()
	{
		//destroying the debug messenger if enabled;
		if (vkEnableValidationLayers) {
			DestroyDebugUtilsMessengrEXT(m_VkInstance, m_VkDebugMessenger, nullptr);
		}

		//destroying the image view vulkan objects
		for (auto& imageview : m_VkSwapchainImageViews)
		{
			vkDestroyImageView(m_VkDevice, imageview, nullptr);
		}

		//destroying the graphics pipeline
		vkDestroyPipeline(m_VkDevice, m_VkGraphicsPipeline, nullptr);

		//destroying the pipeline layout
		vkDestroyPipelineLayout(m_VkDevice, m_VkPipelineLayout, nullptr);

		//destroying the renderpass
		vkDestroyRenderPass(m_VkDevice, m_VkRenderPass, nullptr);

		//destroying the swapchain
		vkDestroySwapchainKHR(m_VkDevice, m_VkSwapchain, nullptr);

		//destroying the logical device object
		vkDestroyDevice(m_VkDevice, nullptr);

		//destroying the window surface
		vkDestroySurfaceKHR(m_VkInstance, m_VkWinSurface, nullptr);

		//destroying the instance;
		vkDestroyInstance(m_VkInstance, nullptr);
	}

	void VkApp::cleanup_glfw()
	{
		//clean up glfw;
		glfwDestroyWindow(m_WindowHandle);
		glfwTerminate();
	}

	void VkApp::main_loop()
	{
		//main loop
		while (m_Run)
		{
			//checking if the window should close
			m_Run = !glfwWindowShouldClose(m_WindowHandle);

			//swapping buffers;
			glfwSwapBuffers(m_WindowHandle);
			glfwPollEvents();
		}
	}

	//helpers
	std::vector<const char*> VkApp::get_required_extensions()
	{
		uint32_t glfwExtensionCount{};
		const char** glfwExtensions{ glfwGetRequiredInstanceExtensions(&glfwExtensionCount) };

		std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

		if (vkEnableValidationLayers)
		{
			extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
		}

		return extensions;
	}

	//checking the support of validation layers if in debug mode
	bool VkApp::check_vk_validation_layer_support()
	{
		//retreiving the names of the available validation layers;
		uint32_t layerCount{};
		vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
		std::vector<VkLayerProperties> availableValidationLayer(layerCount);
		vkEnumerateInstanceLayerProperties(&layerCount, availableValidationLayer.data());

		//checking if all the validationlayers in availValLayer exists in validLayer
		for (const char* layerName : vkValidationLayers)
		{
			bool layerFound{};

			for (const auto& layerProperties : availableValidationLayer)
			{
				if (std::strcmp(layerName, layerProperties.layerName))
				{
					layerFound = true;
					break;
				}
			}

			if (!layerFound)
				return false;
		}

		return true;
	}

	void VkApp::populate_debug_messenger_createInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo)
	{
		createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
		createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
		createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
		createInfo.pfnUserCallback = debugCallback;
		createInfo.pUserData = nullptr;
	}

	int VkApp::is_vk_physical_device_suitable(VkPhysicalDevice device)
	{
		int score{};

		VkPhysicalDeviceProperties deviceProperties{};
		VkPhysicalDeviceFeatures deviceFeatures{};

		vkGetPhysicalDeviceProperties(device, &deviceProperties);
		vkGetPhysicalDeviceFeatures(device, &deviceFeatures);

		//displaying device properties
		std::println("\tDevice Name: {}", deviceProperties.deviceName);
		std::println("\tAPI Version: {}", deviceProperties.apiVersion);
		std::println("\tDriver Version: {}", deviceProperties.driverVersion);
		std::println();

		//discrete gpus are superior 
		if (deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
			score += 1000;

		//checking the max size of the 2d textures supported by the gpu;
		score += deviceProperties.limits.maxImageDimension2D;

		//geometry shader is required to render;
		if (!deviceFeatures.geometryShader)
			return 0;

		//checking is specificed/required extensions are available in the currently querying gpu;
		bool extensionsSupported{ check_vk_device_extension_support(device) };

		//swap chain support for the window surface
		bool swapchainAdequate{};
		if (extensionsSupported)
		{
			SwapChainSupportDetails swapChainSupport{ query_vk_swapchain_support(device) };
			swapchainAdequate = !swapChainSupport.formats.empty() && !swapChainSupport.presentModes.empty();
		}

		QueueFamilyIndices indices{ find_vk_queue_families(device) };
		if (!indices.isComplete() || !extensionsSupported || !swapchainAdequate)
			return 0;

		return score;
	}

	bool VkApp::check_vk_device_extension_support(VkPhysicalDevice device)
	{
		uint32_t extensionCount{};
		vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

		std::vector<VkExtensionProperties> availableExtensions(extensionCount);
		vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());

		std::set<std::string> requiredExtensions(vkDeviceExtensions.begin(), vkDeviceExtensions.end());

		for (const auto& extension : availableExtensions)
			requiredExtensions.erase(extension.extensionName);

		return requiredExtensions.empty();
	}

	VkApp::QueueFamilyIndices VkApp::find_vk_queue_families(VkPhysicalDevice device)
	{
		QueueFamilyIndices indices;

		uint32_t queueFamilyCount{};
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

		std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

		//checking for a queuefamily which supports graphics commands
		int i{};
		for (const auto& queueFamily : queueFamilies)
		{
			if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)
				indices.m_GraphicsFamily = i;

			VkBool32 presentSupport{};
			vkGetPhysicalDeviceSurfaceSupportKHR(device, i, m_VkWinSurface, &presentSupport);

			if (presentSupport)
				indices.m_PresentFamily = i;

			//checks if the requires queue family indices are complete and if the graphics family and the present family r the same(performance);
			if (indices.isComplete())
				break;

			i++;
		}

		return indices;
	}

	VkApp::SwapChainSupportDetails VkApp::query_vk_swapchain_support(VkPhysicalDevice device)
	{
		SwapChainSupportDetails scDetails{};

		//surface capabilities such as min/max image count per swapchain, image dimensions(min/max) etc, ie the swap extent(resolution of the images in swapchain);
		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, m_VkWinSurface, &scDetails.capabilities);

		//retreiving the surface formats of the physical device(gpu);
		uint32_t formatCount{};
		vkGetPhysicalDeviceSurfaceFormatsKHR(device, m_VkWinSurface, &formatCount, nullptr);

		if (formatCount != 0)
		{
			scDetails.formats.resize(formatCount);
			vkGetPhysicalDeviceSurfaceFormatsKHR(device, m_VkWinSurface, &formatCount, scDetails.formats.data());
		}

		//retreiving the presentation modes of the physical device(gpu);
		uint32_t presentModeCount{};
		vkGetPhysicalDeviceSurfacePresentModesKHR(device, m_VkWinSurface, &presentModeCount, nullptr);

		if (presentModeCount != 0)
		{
			scDetails.presentModes.resize(presentModeCount);
			vkGetPhysicalDeviceSurfacePresentModesKHR(device, m_VkWinSurface, &presentModeCount, scDetails.presentModes.data());
		}

		return scDetails;
	}

	VkSurfaceFormatKHR VkApp::choose_vk_swapchain_surface_format(const std::vector<VkSurfaceFormatKHR>& availableFormats)
	{
		for (const auto& availableFormat : availableFormats) {
			if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB && availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
				return availableFormat;
			}
		}

		return availableFormats[0];
	}

	VkPresentModeKHR VkApp::choose_vk_swapchain_surface_presentmode(const std::vector<VkPresentModeKHR>& availablePresentmodes)
	{
		for (const auto& availablePresentmode : availablePresentmodes)
		{
			if (availablePresentmode == VK_PRESENT_MODE_MAILBOX_KHR)
				return VK_PRESENT_MODE_MAILBOX_KHR;
		}

		return VK_PRESENT_MODE_FIFO_KHR;
	}

	VkExtent2D VkApp::choose_vk_swapchain_extent(const VkSurfaceCapabilitiesKHR& surfaceCapabilities)
	{
		if (surfaceCapabilities.currentExtent.width != 0xFFFFFFFF) {
			return surfaceCapabilities.currentExtent;
		}
		else {

			int width{}, height{};
			glfwGetFramebufferSize(m_WindowHandle, &width, &height);

			VkExtent2D actualExtent{ static_cast<uint32_t>(width), static_cast<uint32_t>(height) };

			actualExtent.width = std::clamp(actualExtent.width, surfaceCapabilities.minImageExtent.width, surfaceCapabilities.maxImageExtent.width);
			actualExtent.height = std::clamp(actualExtent.height, surfaceCapabilities.minImageExtent.height, surfaceCapabilities.maxImageExtent.height);

			return actualExtent;
		}
	}

	VkShaderModule VkApp::create_vk_shader_module(const std::vector<char>& shaderCode)
	{
		VkShaderModuleCreateInfo createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		createInfo.codeSize = shaderCode.size();
		createInfo.pCode = reinterpret_cast<const uint32_t*>(shaderCode.data());

		VkShaderModule shaderModule{};
		if (vkCreateShaderModule(m_VkDevice, &createInfo, nullptr, &shaderModule) != VK_SUCCESS)
			throw std::runtime_error("Failed to create vk shader module!");

		return shaderModule;
	}

}