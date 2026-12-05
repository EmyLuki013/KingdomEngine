workspace "KingdomEngine"
	startproject "KingdomEditor"
	architecture "x64"

	configurations
	{
		"Debug",
		"Release"
	}

group "Libs"
	include "ThirdParty/ImGui"
	include "ThirdParty/FastGltf"
group ""

project "KingdomEngine"
	location "KingdomEngine"
	kind "StaticLib"
	language "C++"

	targetdir ("build/")
	objdir ("build/obj/")

	files
	{
		"%{prj.name}/include/**.h",
		"%{prj.name}/src/**.h",
		"%{prj.name}/src/**.cpp",
		"ThirdParty/glad/src/glad.c",
		"ThirdParty/stb/src/stb_image.cpp"
	}

	defines
	{
		"_CRT_SECURE_NO_WARNINGS",
		"_SILENCE_ALL_MS_EXT_DEPRECATION_WARNINGS",
		"_SILENCE_STDEXT_ARR_ITERS_DEPRECATION_WARNING",
		"GLM_ENABLE_EXPERIMENTAL",
		"GLEW_STATIC"
	}

	includedirs
	{
		"%{prj.name}/include",
		"ThirdParty/spdlog/include",
		"ThirdParty/ImGui/include",
		"ThirdParty/SDL2/include",
		"ThirdParty/GLM/include",
		"ThirdParty/GLEW/include",
		"ThirdParty/glad/include",
		"ThirdParty/stb/include",
		"ThirdParty/rapidjson/include",
		"ThirdParty/FastNoiseLite/include",
		"ThirdParty/Lua/include"
	}

	postbuildcommands
	{
		'copy /Y "..\\build\\KingdomEngine.lib" "..\\bin"'
	}

	filter "system:windows"
		cppdialect "C++17"
		systemversion "latest"

	filter "configurations:Debug"
		defines "KE_DEBUG"
		symbols "On"

	filter "configurations:Release"
		defines "KE_RELEASE"
		optimize "On"

project "KingdomEditor"
	location "KingdomEditor"
	kind "ConsoleApp"
	language "C++"

	targetdir ("build/")
	objdir ("build/obj/")

	files
	{
		"%{prj.name}/include/**.h",
		"%{prj.name}/src/**.cpp"
	}

	defines
	{
		"_CRT_SECURE_NO_WARNINGS",
		"_SILENCE_ALL_MS_EXT_DEPRECATION_WARNINGS",
		"_SILENCE_STDEXT_ARR_ITERS_DEPRECATION_WARNING"
	}

	includedirs
	{
		"%{prj.name}/include",
		"KingdomEngine/include",
		"ThirdParty/ImGui/include",
		"ThirdParty/md4c/include",
		"ThirdParty/spdlog/include",
		"ThirdParty/SDL2/include",
		"ThirdParty/GLM/include",
		"ThirdParty/GLEW/include",
		"ThirdParty/glad/include",
		"ThirdParty/stb/include",
		"ThirdParty/rapidjson/include",
		"ThirdParty/Lua/include"
	}

	links
	{
		"KingdomEngine",
		"DearImGui",
		"ThirdParty/SDL2/lib/SDL2main.lib",
		"ThirdParty/SDL2/lib/SDL2_ttf.lib",
		"ThirdParty/SDL2/lib/SDL2_mixer.lib",
		"ThirdParty/SDL2/lib/SDL2.lib",
		"ThirdParty/Lua/lua55.lib",
		"opengl32.lib",
		"gdi32.lib",
		"Winmm.lib",
		"Imm32.lib",
		"Version.lib",
		"Setupapi.lib",
		"Ole32.lib",
		"OleAut32.lib",
		"Comdlg32.lib",
		"Shell32.lib",
		"Dinput8.lib",
		"Dxguid.lib",
		"User32.lib",
		"Kernel32.lib",
		"Advapi32.lib"
	}
	
	postbuildcommands
	{
		'copy /Y "..\\build\\KingdomEditor.exe" "..\\bin"',
		'copy /Y "..\\ThirdParty\\SDL2\\lib\\SDL2.dll" "..\\bin"',
		'copy /Y "..\\ThirdParty\\SDL2\\lib\\SDL2_ttf.dll" "..\\bin"',
		'copy /Y "..\\ThirdParty\\SDL2\\lib\\SDL2_mixer.dll" "..\\bin"'
	}
	
	filter "system:windows"
		cppdialect "C++17"
		systemversion "latest"

	filter "configurations:Debug"
		defines "KE_DEBUG"
		symbols "On"

	filter "configurations:Release"
		defines "KE_RELEASE"
		optimize "On"