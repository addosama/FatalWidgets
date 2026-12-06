add_executable(
        menu
        src/backend/imgui_impl_win32.cpp
        src/backend/imgui_impl_dx12.cpp

        src/click_gui.cpp
        src/main.cpp
)

target_include_directories(
        menu
        PRIVATE
        src
)

target_link_libraries(
        menu
        PUBLIC
        imgui

        d3d12
        dxgi
        dwmapi
        d3dcompiler
)
