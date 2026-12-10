#pragma once

#include "GLFW/glfw3.h"

namespace Vk
{

	class VkApp
	{

		struct QueueFamilyIndices {
			std::optional<uint32_t> m_GraphicsFamily{}; //index of the queue family which supports graphics commands;
			 
			bool isComplete() const
			{
				return m_GraphicsFamily.has_value();
			}
		};

	private:
		
		//glfw stuff
		GLFWwindow* m_WindowHandle{};

		//vulkan stuff
		VkInstance m_VkInstance{ VK_NULL_HANDLE };
		VkSurfaceKHR m_VkWinSurface{ VK_NULL_HANDLE };
		VkDebugUtilsMessengerEXT m_VkDebugMessenger{ VK_NULL_HANDLE };
		VkPhysicalDevice m_VkPhysicalDevice{ VK_NULL_HANDLE };
		VkDevice m_VkDevice{ VK_NULL_HANDLE };
		VkQueue m_GraphicsQueue{ VK_NULL_HANDLE }; //the handle for graphics command queue to submit graphics rendering commands;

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
		void create_vk_logical_device();
		
		//helpers
		std::vector<const char*> get_required_extensions();
		void populate_debug_messenger_createInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
		int is_vk_physical_device_suitable(VkPhysicalDevice device);
		QueueFamilyIndices find_vk_queue_families(VkPhysicalDevice device); //to find the graphics queue families of a specific physical device(gpu);
	};

}