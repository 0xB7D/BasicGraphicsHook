#include "Config.hpp"

#if ENABLE_IMGUI
// Compile exactly the selected Dear ImGui renderer implementation. Keeping
// these includes in one TU also prevents Visual Studio and CMake source lists
// from accidentally linking multiple renderer backends simultaneously.
#if GRAPHICS_API == 0
    #include "../../Ext/ImGui/backends/imgui_impl_vulkan.cpp"
#elif GRAPHICS_API == 1
    // See ImGuiOpenGL2Backend.cpp and ImGuiOpenGL3Backend.cpp.
#elif GRAPHICS_API == 9
    #include "../../Ext/ImGui/backends/imgui_impl_dx9.cpp"
#elif GRAPHICS_API == 10
    #include "../../Ext/ImGui/backends/imgui_impl_dx10.cpp"
#elif GRAPHICS_API == 11
    #include "../../Ext/ImGui/backends/imgui_impl_dx11.cpp"
#elif GRAPHICS_API == 12
    #include "../../Ext/ImGui/backends/imgui_impl_dx12.cpp"
#endif
#endif
