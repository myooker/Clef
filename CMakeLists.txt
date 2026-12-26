cmake_minimum_required(VERSION 3.25)
project(Clef)

set(CMAKE_CXX_STANDARD 23)

find_package(PkgConfig REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(ZLIB REQUIRED)
pkg_check_modules(TAGLIB REQUIRED taglib>=2.0)
pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium>=1.0.15)

include(FetchContent)
FetchContent_Declare(
    SQLiteCpp
    GIT_REPOSITORY https://github.com/SRombauts/SQLiteCpp.git
    GIT_TAG 3.3.3
)
FetchContent_MakeAvailable(SQLiteCpp)

add_executable(Clef)

target_sources(Clef PRIVATE
    # Core
    src/main.cpp
    src/clef.cpp
    src/tagMapping.cpp
    src/utils.cpp

    # Authentication
    src/authentication/sessionStore.cpp

    # Database
    src/database/library.cpp
    src/database/tagHistory.cpp
    src/database/users.cpp

    # Format handlers
    src/format_handlers/factory.cpp
    src/format_handlers/flac.cpp
    src/format_handlers/mpeg.cpp
    src/format_handlers/mpeg4.cpp
    src/format_handlers/oggFlac.cpp
    src/format_handlers/oggOpus.cpp
    src/format_handlers/oggSpeex.cpp
    src/format_handlers/oggTag.cpp
    src/format_handlers/oggVorbis.cpp
    src/format_handlers/wav.cpp
    src/format_handlers/wma.cpp

    # Tags
    src/tags/ape.cpp
    src/tags/id3v1.cpp
    src/tags/id3v2.cpp
    src/tags/mp4.cpp
    src/tags/riff.cpp
    src/tags/xiph.cpp

    # Routes
    src/routes/health.cpp
    src/routes/settings.cpp
    src/routes/auth.cpp
    src/routes/filesystem.cpp
    src/routes/files.cpp
    src/routes/cover.cpp
    src/routes/tags.cpp
    src/routes/library.cpp
    src/routes/history.cpp
)

target_include_directories(Clef PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${TAGLIB_INCLUDE_DIRS}
)

target_link_libraries(Clef PRIVATE
    ${TAGLIB_LIBRARIES}
    PkgConfig::SODIUM
    nlohmann_json::nlohmann_json
    SQLiteCpp
    sqlite3
    pthread
    dl
    ZLIB::ZLIB
)

target_compile_options(Clef PRIVATE ${TAGLIB_CFLAGS_OTHER})
target_compile_definitions(Clef PRIVATE
    $<$<CONFIG:Debug>:APP_DEBUG>
    CROW_ENABLE_COMPRESSION
)
