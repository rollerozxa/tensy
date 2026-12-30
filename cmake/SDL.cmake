
if(NINTENDO_SWITCH)
	set(DEP_SDL_VER "69c1e47162c0951f952ca420cf5eb8d51cce88f1")
	download_dep_tarball(
		"SDL-switch"
		"${DEP_SDL_VER}"
		"https://github.com/rollerozxa/SDL/archive/${DEP_SDL_VER}.tar.gz"
		"SKIP"
	)
elseif(NINTENDO_WII)
	# TODO: put my changes for the SDL3 wii port in another fork branch
else()
	set(DEP_SDL_VER "f03f80ae8e0f86bb788e3cf92095c322c2da9bd9")
	download_dep_tarball(
		"SDL"
		"${DEP_SDL_VER}"
		"https://github.com/libsdl-org/SDL/archive/${DEP_SDL_VER}.tar.gz"
		"b0681474ac4bece1a7340cd874e655000cfaef2323bf60ed78d157119e8bc239"
	)
endif()

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)

set(DISABLED_FEATURES CAMERA GPU HAPTIC SENSOR TESTS VULKAN)

if(NINTENDO_WII)
	set(SDL_OPENGL OFF CACHE BOOL "" FORCE)
endif()

# liburing is broken in the old debian version we use for linux CI
set(SDL_LIBURING OFF CACHE BOOL "" FORCE)

if(WIN32 OR LINUX OR (APPLE AND NOT IOS))
	list(APPEND DISABLED_FEATURES OPENGLES)
endif()

foreach(feature ${DISABLED_FEATURES})
	set(SDL_${feature} OFF CACHE BOOL "" FORCE)
endforeach()

if(ANDROID OR HAIKU)
	enable_language(CXX)
endif()

if(HAIKU)
	add_definitions(-fPIC)
endif()

if(NOT NINTENDO_3DS)
	add_definitions(-DSDL_LEAN_AND_MEAN=1)
endif()

if(NINTENDO_SWITCH)
	add_definitions(-DSDL_HAVE_STB=1)
	add_subdirectory(lib/SDL-switch EXCLUDE_FROM_ALL)
elseif(NINTENDO_WII)
	add_subdirectory(lib/SDL-wii EXCLUDE_FROM_ALL)
else()
	add_subdirectory(lib/SDL EXCLUDE_FROM_ALL)
endif()
