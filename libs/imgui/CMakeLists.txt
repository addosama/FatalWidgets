add_library(imgui STATIC)

target_include_directories(
	imgui
	PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/include
	PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(
	imgui
	PUBLIC
	freetype
)

target_sources(
	imgui
	PRIVATE
	"src/imgui.cpp"
	"src/imgui_draw.cpp"
	"src/misc/freetype/imgui_freetype.cpp"
	"src/imgui_stdlib.cpp"
	"src/imgui_tables.cpp"
	"src/imgui_widgets.cpp"
	"src/im_anim.cpp"
)