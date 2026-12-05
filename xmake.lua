set_project("depsy")
set_version("0.1.0")
set_languages("c++23")
add_rules("mode.debug", "mode.release")

add_requires("cpp-httplib", "nlohmann_json", "zlib")
-- persistence later:
-- add_requires("sqlite3")

target("depsy")
    set_kind("binary")
    add_files("src/*.cpp")
    add_packages("cpp-httplib", "nlohmann_json", "zlib")
    add_syslinks("pthread")
    set_rundir("$(projectdir)")
