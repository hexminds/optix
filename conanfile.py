from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout, CMakeDeps, CMakeToolchain
from conan.tools.files import copy, get
import os

class OptixConan(ConanFile):
    name = "optix"
    version = "0.1.0"
    license = "MIT"
    author = "Muhammad Fiaz"
    url = "https://github.com/hexminds/optix"
    homepage = "https://hexminds.github.io/optix"
    description = "Production-quality C/C++ argument parsing library for modern applications"
    topics = ("argument-parsing", "cli", "c-library", "cpp")
    settings = "os", "compiler", "build_type", "arch"
    options = {"shared": [True, False], "fPIC": [True, False]}
    default_options = {"shared": False, "fPIC": True}
    exports_sources = "CMakeLists.txt", "src/*", "include/*", "cmake/*", "optix.pc.in"
    exports = "LICENSE", "README.md"

    def config_options(self):
        if self.settings.os == "Windows":
            del self.options.fPIC

    def configure(self):
        if self.options.shared:
            self.options.rm("fPIC")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()
        tc = CMakeToolchain(self)
        tc.cache_variables["OPTIX_BUILD_SHARED"] = self.options.shared
        tc.cache_variables["OPTIX_BUILD_STATIC"] = not self.options.shared
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        copy(self, "LICENSE", dst=os.path.join(self.package_folder, "licenses"), src=self.source_folder)
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        self.cpp_info.libs = ["optix"]
        self.cpp_info.includedirs = ["include"]
        self.cpp_info.bindirs = []
        self.cpp_info.set_property("cmake_file_name", "optix")
        if self.options.shared:
            self.cpp_info.set_property("cmake_target_name", "optix::optix")
        else:
            self.cpp_info.set_property("cmake_target_name", "optix::static")
            self.cpp_info.set_property("cmake_target_aliases", ["optix::optix"])
