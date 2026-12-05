package("optix")
    set_homepage("https://hexminds.github.io/optix")
    set_description("Production-quality C/C++ argument parsing library for modern applications")
    set_license("MIT")

    set_urls("https://github.com/hexminds/optix.git")

    add_versions("0.1.0", "main")

    on_install(function (package)
        import("package-manager.cmake.install")(package, {
            build_shared = package:config("shared"),
        })
    end)

    on_test(function (package)
        assert(package:check_cxxsnippets({embed = true}, [[
            #include <optix/optix.h>
            int main() {
                struct optix *p = optix_new("test", NULL);
                optix_free(p);
                return 0;
            }
        ]]))
    end)
