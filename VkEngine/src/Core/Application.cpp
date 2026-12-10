#include "vpch.h"
#include "Application.h"

#include "GLFW/glfw3native.h"

namespace Vk
{

	constexpr int WINDOW_WIDTH{ 960 };
	constexpr int WINDOW_HEIGHT{ 540 };

	//currently needed validation layers;
	const std::vector<const char*> vkValidationLayers{ "VK_LAYER_KHRONOS_validation" };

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
		select_vk_physical_device();
		create_vk_logical_device();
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

		//window system intergration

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
		for (const auto& device : physicalDevices)
		{
			std::println("Device 1:");
			int score{ is_vk_physical_device_suitable(device) };
			deviceCandidates.insert(std::make_pair(score, device));
		}

		//couldn't find a suitable physical device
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

		//specifying the queue family and no of queues for the logical device;
		VkDeviceQueueCreateInfo queueCreateInfo{};
		queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueCreateInfo.queueFamilyIndex = indices.m_GraphicsFamily.value();
		queueCreateInfo.queueCount = 1;

		float queuePriority{ 1.0f };
		queueCreateInfo.pQueuePriorities = &queuePriority;

		//device features
		VkPhysicalDeviceFeatures deviceFeatures{};

		//logical device creation
		VkDeviceCreateInfo deviceCreateInfo{};
		deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
		deviceCreateInfo.pQueueCreateInfos = &queueCreateInfo; //we can create multiple queue family
		deviceCreateInfo.queueCreateInfoCount = 1;

		deviceCreateInfo.pEnabledFeatures = &deviceFeatures;

		//maybe later when dealing with swapchains
		deviceCreateInfo.enabledExtensionCount = 0;

		if (vkCreateDevice(m_VkPhysicalDevice, &deviceCreateInfo, nullptr, &m_VkDevice) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create vk logical device!");
		}

		//retreiving the handle for the graphics command queue from the logical device;
		vkGetDeviceQueue(m_VkDevice, indices.m_GraphicsFamily.value(), 0, &m_GraphicsQueue);
	}

	void VkApp::cleanup_vulkan()
	{
		//destroying the debug messenger if enabled;
		if (vkEnableValidationLayers) {
			DestroyDebugUtilsMessengrEXT(m_VkInstance, m_VkDebugMessenger, nullptr);
		}

		//destroying the logical device object
		vkDestroyDevice(m_VkDevice, nullptr);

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
				if (strcmp(layerName, layerProperties.layerName))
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

		if (!deviceFeatures.geometryShader)
			return 0;

		QueueFamilyIndices indices{ find_vk_queue_families(device) };
		if (!indices.isComplete()) 
			return 0;

		return score;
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
			{
				indices.m_GraphicsFamily = i;
			}

			if (indices.isComplete())
				break;

			i++;
		}

		return indices;
	}

}