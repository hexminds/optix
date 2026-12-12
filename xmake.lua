add_rules("mode.debug", "mode.release")

target("optix")
    set_kind("static")
    add_files("src/*.c", "src/*.cpp")
    add_includedirs("include", "src")
    set_targetdir("$(builddir)")
    set_basename("optix")
    add_headerfiles("include/optix/*.h", "include/optix/*.hpp")
    set_languages("c99", "cxx20")
    add_defines("OPTIX_STATIC_DEFINE")

    if is_plat("windows") then
        add_cflags("/W4")
        add_cxxflags("/W4")
    else
        add_cflags("-Wall", "-Wextra", "-Wpedantic")
        add_cxxflags("-Wall", "-Wextra", "-Wpedantic")
    end
