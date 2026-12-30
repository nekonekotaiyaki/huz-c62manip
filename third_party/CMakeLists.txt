# third_party

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE
	${CMAKE_CURRENT_SOURCE_DIR}
)

add_library(imgui STATIC
	imgui/imgui.cpp
	imgui/imgui_draw.cpp
	imgui/imgui_tables.cpp
	imgui/imgui_widgets.cpp
	imgui/imgui_impl_sdl2.cpp
	imgui/imgui_impl_sdlrenderer2.cpp
)
target_include_directories(imgui PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/imgui
)

# 部品のほうは、SDL.h を直に読む。自分のソースは SDL2/SDL.h と書く
if(MINGW)
	target_link_libraries(imgui PUBLIC SDL2::SDL2-static)
else()
	target_link_libraries(imgui PUBLIC SDL2::SDL2)
endif()
