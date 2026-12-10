-- Vulkan SDK
local VULKAN_SDK = os.getenv("VULKAN_SDK")
assert(VULKAN_SDK, "Vulkan SDK not found in the system")

workspace "VulkanDev"
    architecture "x86_64"

    configurations {

        "Debug",
        "Release",
        "Dist"

    }

    startproject "VkEngine"

    filter "system:windows"
        buildoptions { "/utf-8" }

    filter {}

    
outputdir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"

IncludeDir = {}
IncludeDir["glfw"] = "%{wks.location}/VkEngine/vendor/GLFW/include"
IncludeDir["glm"] = "%{wks.location}/VoxelEngine/vendor/glm"

group "Dependencies"
    include "VkEngine/vendor/GLFW"
group ""

project "VkEngine"
    location "VkEngine"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++23"
    staticruntime "off"

    targetdir ("bin/" .. outputdir .. "/%{prj.name}")
    objdir ("bin-int/" .. outputdir .. "/%{prj.name}")

    pchheader "vpch.h"
    pchsource "%{prj.name}/src/vpch.cpp" 

    files {
        "%{prj.name}/src/**.h",
        "%{prj.name}/src/**.cpp",
        "%{IncludeDir.glm}/glm/**.hpp",
        "%{IncludeDir.glm}/glm/**.inl"
    }

    includedirs{
       "%{prj.name}/src",
       "%{IncludeDir.glfw}",
       "%{IncludeDir.glm}",
       VULKAN_SDK .. "/Include"
    }

    libdirs{
        VULKAN_SDK .. "/Lib"
    }

    filter "system:windows"
        systemversion "latest"

        defines {
            "GLM_ENABLE_EXPERTIMENTAL",
            "VK_USE_PLATFORM_WIN32_KHR",
            "GLFW_INCLUDE_VULKAN",
            "GLFW_EXPOSE_NATIVE_WIN32"
        }

        links {
            "winmm",
            "gdi32",
            "user32",
            "shell32",
            "shcore",
            "GLFW",
            "vulkan-1"
        }


    filter "configurations:Debug"
        defines "VK_DEBUG"
        runtime "Debug"
        symbols "On"
        editandcontinue "off"
        multiprocessorcompile "on"
        incrementallink "on"

    filter "configurations:Release"
        defines "VK_RELEASE"
        runtime "Release"
        optimize "on"
        incrementallink "off"

    filter "configurations:Dist"
        defines "VK_DIST"
        runtime "Release"
        optimize "Full"
        incrementallink "off"