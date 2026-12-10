#include "vpch.h"

#include "Application.h"

int main(int argc, const char** argv)
{

	Vk::Scope<Vk::VkApp> vkApp{ Vk::CreateScope<Vk::VkApp>() };

	try
	{
		vkApp->run();
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}