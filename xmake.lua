-- xmake.lua
add_rules("mode.debug", "mode.release", "mode.releasedbg")

-- 1. Enforce the latest production C++ standard (C++23)
set_languages("c++23")

-- 2. Use Clang as the toolchain
set_toolchains("clang")

-- 3. Declare third-party dependencies (Xmake will fetch/install them)
add_requires("cpp-httplib 0.63.0")
add_requires("nlohmann_json 3.12.0")
-- add_requires("sqlite3 3.54.0+100")
-- Use the system-installed SQLite via pkg-config
add_requires("pkgconfig::sqlite3", {system = true})

target("static-site-backend")
    -- 4. Target type and source files
    set_kind("binary")
    add_files("src/*.cpp")
    add_headerfiles("src/*.h", "src/*.hpp")

    -- 5. Link the declared packages to this target
    add_packages("cpp-httplib", "nlohmann_json", "sqlite3")

    -- cpp-httplib may need the threads library on POSIX systems
    add_syslinks("pthread")
