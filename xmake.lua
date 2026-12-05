add_rules("mode.debug", "mode.release")

target("optix")
    set_kind("$(shell if is_mode(shared) then return \"shared\" else return \"static\" end)")
    add_files("src/*.c", "src/*.cpp")
    add_includedirs("include", "src")
    set_targetdir("$(buildir)")
    set_targetfile("optix")
    add_headerfiles("include/optix/*.h", "include/optix/*.hpp")
    set_languages("c99", "cpp20")

    if is_plat("windows") then
        add_cflags("/W4")
        add_cxxflags("/W4")
    else
        add_cflags("-Wall", "-Wextra", "-Wpedantic")
        add_cxxflags("-Wall", "-Wextra", "-Wpedantic")
    end
