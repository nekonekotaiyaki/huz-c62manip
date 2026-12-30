# src

# 画面を使わないもの。テストからも使う
add_library(c62manip_core STATIC
	app/types.h
	app/control.h
	app/control.cpp
	app/hostos.h
	app/hostos.cpp
	app/padcapture.h
	app/padcapture.cpp
	app/savedata.h
	app/savedata.cpp
	app/settings.h
	app/settings.cpp
)
target_include_directories(c62manip_core PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(c62manip_core PUBLIC
	nlohmann_json
)
if(WIN32)
	target_link_libraries(c62manip_core PUBLIC comdlg32 ws2_32)
endif()

# 実行ファイル。WIN32 は、コンソールを出さない印
add_executable(manip WIN32
	main.cpp
	app/manip_app.h
	app/manip_app.cpp
	app/resource.h
	app/resource.cpp
)

# 埋め込むファイルの場所。変わったら、作り直す
set(MANIP_ASSETS ${CMAKE_SOURCE_DIR}/assets)
set_source_files_properties(app/resource.cpp PROPERTIES
	COMPILE_DEFINITIONS "MANIP_ASSETS=\"${MANIP_ASSETS}\""
	OBJECT_DEPENDS "${MANIP_ASSETS}/font/DotGothic16-Regular.ttf;${MANIP_ASSETS}/image/bg.bmp;${MANIP_ASSETS}/image/splash.bmp"
)

if(MINGW)
	target_link_libraries(manip PRIVATE mingw32 SDL2::SDL2main)
endif()
target_link_libraries(manip PRIVATE
	c62manip_core
	imgui
)
