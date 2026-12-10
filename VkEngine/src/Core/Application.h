#pragma once

#include "GLFw/glfw3.h"

namespace Vk
{

	class VkApp
	{

	private:
		
		//glfw stuff
		GLFWwindow* m_WindowHandle{};

		//vulkan stuff
		VkInstance m_VkInstance{ VK_NULL_HANDLE };
		VkDebugUtilsMessengerEXT m_VkDebugMessenger{ VK_NULL_HANDLE };
		VkPhysicalDevice m_VkPhysicalDevice{ VK_NULL_HANDLE };

		//app stuff
		bool m_Run{ true };

	public:
		void run();

	private:
		void init_glfw();
		void init_vulkan();
		void main_loop();
		void cleanup_vulkan();
		void cleanup_glfw();

		//stuff
		void create_vk_instance();
		bool check_vk_validation_layer_support();
		void setup_vk_debug_messenger();
		void select_vk_physical_device();
		
		//helpers
		std::vector<const char*> get_required_extensions();
		void populate_debug_messenger_createInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
		int is_vk_physical_device_suitable(VkPhysicalDevice device);
	};

}