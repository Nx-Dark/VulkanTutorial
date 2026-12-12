#pragma once

#include "GLFW/glfw3.h"

namespace Vk
{

	class VkApp
	{

		struct QueueFamilyIndices 
		{
			std::optional<uint32_t> m_GraphicsFamily{}; //index of the queue family which supports graphics commands;
			std::optional<uint32_t> m_PresentFamily{}; //index of the queue family which allows to present images to window surface;
			 
			bool isComplete() const
			{
				return m_GraphicsFamily.has_value() && m_PresentFamily.has_value();
			}
		};

		//data to check if the windowing system supports the swapchain;
		struct SwapChainSupportDetails
		{
			VkSurfaceCapabilitiesKHR capabilities{};
			std::vector<VkSurfaceFormatKHR> formats{};
			std::vector<VkPresentModeKHR> presentModes{};
		};

	private:
		
		//glfw stuff
		GLFWwindow* m_WindowHandle{};

		//vulkan stuff
		VkInstance m_VkInstance{ VK_NULL_HANDLE };
		VkSurfaceKHR m_VkWinSurface{ VK_NULL_HANDLE }; //window surface
		VkDebugUtilsMessengerEXT m_VkDebugMessenger{ VK_NULL_HANDLE };
		VkPhysicalDevice m_VkPhysicalDevice{ VK_NULL_HANDLE };
		VkDevice m_VkDevice{ VK_NULL_HANDLE };
		VkQueue m_GraphicsQueue{ VK_NULL_HANDLE }; //the handle for graphics command queue to submit graphics rendering commands;
		VkQueue m_PresentQueue{ VK_NULL_HANDLE };
		VkSwapchainKHR m_VkSwapchain{ VK_NULL_HANDLE };
		std::vector<VkImage> m_VkSwapchainImages{};
		std::vector<VkImageView> m_VkSwapchainImageViews{};
		VkFormat m_VkSwapchainImageFormat{};
		VkExtent2D m_VkSwapchainExtent{};
		VkRenderPass m_VkRenderPass{};
		VkPipelineLayout m_VkPipelineLayout{};
		VkPipeline m_VkGraphicsPipeline{};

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
		void create_vk_win_surface();
		void setup_vk_debug_messenger();
		void select_vk_physical_device();
		void create_vk_logical_device();
		void create_vk_swapchain();
		void create_vk_imageviews();
		void create_vk_renderpass();
		void create_vk_graphics_pipeline();
		
		//helpers
		std::vector<const char*> get_required_extensions();
		void populate_debug_messenger_createInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
		int is_vk_physical_device_suitable(VkPhysicalDevice device);
		bool check_vk_device_extension_support(VkPhysicalDevice device);
		QueueFamilyIndices find_vk_queue_families(VkPhysicalDevice device); //to find the graphics queue families of a specific physical device(gpu);
		SwapChainSupportDetails query_vk_swapchain_support(VkPhysicalDevice device);
		VkSurfaceFormatKHR choose_vk_swapchain_surface_format(const std::vector<VkSurfaceFormatKHR>& availableFormats);
		VkPresentModeKHR choose_vk_swapchain_surface_presentmode(const std::vector<VkPresentModeKHR>& availablePresentmodes);
		VkExtent2D choose_vk_swapchain_extent(const VkSurfaceCapabilitiesKHR& surfaceCapabilities);
		VkShaderModule create_vk_shader_module(const std::vector<char>& shaderCode); //shader code in byte format, not glsl, its SPIR-V
	};

}