from conan import ConanFile
from conan.tools.build import check_min_cppstd
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain, cmake_layout
from conan.tools.files import copy


class KaTilepackRecipe(ConanFile):
    name = "ka_tilepack"
    version = "0.1.0"
    package_type = "application"

    license = "MIT"
    author = "kononovarseniy@gmail.com"
    url = "https://github.com/kononovarseniy/ka_tilepack"
    description = "Utility to test and validate ka_tilecut"

    settings = "os", "compiler", "build_type", "arch"

    default_options = {"tracy/*:enable": True}

    def build_testing(self):
        return not self.conf.get("tools.build:skip_test", default=False)

    def requirements(self):
        self.requires("ka_common/0.1.0")
        self.requires("ka_tilecut/0.3.2")
        self.requires("boost/1.86.0")
        self.requires("fmt/9.1.0")
        self.requires("magic_enum/0.9.7")
        self.requires("ms-gsl/4.2.0")
        self.requires("sqlite3/3.51.0")

        self.requires("tracy/0.13.1")

        if self.build_testing():
            self.test_requires("gtest/1.17.0")

    def export_sources(self):
        copy(self, "CMakeLists.txt", self.recipe_folder, self.export_sources_folder)
        copy(self, "src/*", self.recipe_folder, self.export_sources_folder)

    def validate(self):
        check_min_cppstd(self, "20")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()
        tc = CMakeToolchain(self)
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
        if self.build_testing():
            cmake.ctest(cli_args=["--output-on-failure"])

    def package(self):
        cmake = CMake(self)
        cmake.install()
