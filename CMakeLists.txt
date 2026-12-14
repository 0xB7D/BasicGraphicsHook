cmake_minimum_required(VERSION 3.24)
project(BasicGraphicsHook VERSION 1.25.0 LANGUAGES C CXX)

if(NOT WIN32)
    message(FATAL_ERROR "This graphics hook DLL supports Windows only")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Read the single #define Version
# from the same header Visual Studio and the application use.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/Src/Config.hpp" CONFIG_TEXT)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Src/Config.hpp")
string(REGEX MATCH "#[ \t]*define[ \t]+Version[ \t]+([0-9]+)" VERSION_MATCH "${CONFIG_TEXT}")
if(NOT VERSION_MATCH)
    message(FATAL_ERROR "Expected #define Version <number> in Src/Config.hpp")
endif()
set(SELECTED_API "${CMAKE_MATCH_1}")


file(GLOB_RECURSE MINHOOK_SOURCES CONFIGURE_DEPENDS
    "Ext/IMH/Minhook/src/*.c")

set(SOURCE_FILES
    Src/Main.cpp
    Src/App.cpp
    Src/Core/HookSupport.cpp
    Src/Core/Log.cpp
    Src/Core/Manager.cpp
    Src/Hooks/DX9.cpp
    Src/Hooks/DX10.cpp
    Src/Hooks/DX11.cpp
    Src/Hooks/DX12.cpp
    Src/Hooks/OpenGL.cpp
    Src/Hooks/Vulkan.cpp
    Src/UI/Platform.cpp
    Src/UI/Menu.cpp
    Src/UI/Nova.cpp
    Src/UI/DX9Overlay.cpp
    Src/UI/DX10Overlay.cpp
    Src/UI/DX11Overlay.cpp
    Src/UI/DX12Overlay.cpp
    Src/UI/OpenGLOverlay.cpp
    Src/UI/VulkanOverlay.cpp
    Src/UI/ImGuiWin32Backend.cpp
    Src/UI/ImGuiRenderBackend.cpp
    Src/UI/ImGuiOpenGL2Backend.cpp
    Src/UI/ImGuiOpenGL3Backend.cpp
    Ext/ImGui/imgui.cpp
    Ext/ImGui/imgui_draw.cpp
    Ext/ImGui/imgui_tables.cpp
    Ext/ImGui/imgui_widgets.cpp
)

add_library(BasicGraphicsHook SHARED ${SOURCE_FILES} ${MINHOOK_SOURCES})
target_include_directories(BasicGraphicsHook PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Src"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ext"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ext/ImGui"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ext/NovaUI/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ext/Vulkan/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/Ext/IMH/Minhook/include")
target_compile_definitions(BasicGraphicsHook PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(BasicGraphicsHook PRIVATE
    user32 gdi32 d3d9 d3d10 d3d11 d3d12 dxgi opengl32)


set_target_properties(BasicGraphicsHook PROPERTIES OUTPUT_NAME "GraphicsHook")
if(MSVC)
    target_compile_options(BasicGraphicsHook PRIVATE /W3 /EHsc $<$<CONFIG:Release>:/Gy> $<$<CONFIG:Release>:/Gw>)
    target_link_options(BasicGraphicsHook PRIVATE $<$<CONFIG:Release>:/OPT:REF> $<$<CONFIG:Release>:/OPT:ICF>)
endif()
