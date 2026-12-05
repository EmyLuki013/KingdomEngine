project "FastGltf"
	kind "StaticLib"
	language "C++"

	targetdir ("build/")
	objdir ("build/obj/")

	files
	{
		"include/**.h",
		"src/**.cpp"
	}

	includedirs
	{
		"include",
		"include/fastgltf"
	}
	
	postbuildcommands
	{
		'copy /Y "build\\FastGltf.lib" "..\\..\\bin"'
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