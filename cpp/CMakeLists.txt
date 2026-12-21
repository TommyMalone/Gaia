# Builds the C++ port of Gaia.Core and its specs. See PORTING.md for the rules the port follows.
cmake_minimum_required(VERSION 3.28)

project(GaiaCpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(GAIA_SANITIZE "Build everything with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(GAIA_ASSERTS "Check GAIA_ASSERT conditions in the library, which the specs need" ON)
option(GAIA_NO_EXCEPTIONS_CHECK "Also build the library alone with exceptions and RTTI turned off" ON)

file(GLOB_RECURSE GAIA_CORE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Gaia.Core/*.cpp")
file(GLOB_RECURSE GAIA_CORE_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Gaia.Core.Tests/*.cpp")
file(GLOB_RECURSE GAIA_CORE_HOST_SPEC_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Gaia.Core.HostSpecs/*.cpp")

# Warnings are errors, floating-point contraction is off and fast-math is never on, so the C++ rounds every float
# operation where the C# does.
function(gaia_set_flags target)
    if (MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /fp:precise /permissive- /utf-8)
    else ()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wshadow -Wconversion -Werror -ffp-contract=off
                -fno-fast-math)
    endif ()
    if (GAIA_SANITIZE AND NOT MSVC)
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-sanitize-recover=all
                -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif ()
endfunction()

# pugixml, the XML parser XmlSpecificationReader and XmlSpecificationWriter stand on, vendored under third_party with its
# license. It is its own target with its own warning settings, built without exceptions, and only those two source
# files include it, so it can be swapped by changing them.
add_library(pugixml STATIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/pugixml/pugixml.cpp")
target_include_directories(pugixml SYSTEM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/pugixml")
target_compile_definitions(pugixml PUBLIC PUGIXML_NO_EXCEPTIONS)
if (MSVC)
    target_compile_options(pugixml PRIVATE /W3 /fp:precise /utf-8)
else ()
    target_compile_options(pugixml PRIVATE -w -ffp-contract=off -fno-fast-math)
endif ()
if (GAIA_SANITIZE AND NOT MSVC)
    target_compile_options(pugixml PRIVATE -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
endif ()

add_library(GaiaCore STATIC ${GAIA_CORE_SOURCES})
target_include_directories(GaiaCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Gaia.Core")
target_link_libraries(GaiaCore PRIVATE pugixml)
if (GAIA_ASSERTS)
    target_compile_definitions(GaiaCore PUBLIC GAIA_ASSERTS_ENABLED=1)
else ()
    target_compile_definitions(GaiaCore PUBLIC GAIA_ASSERTS_ENABLED=0)
endif ()
gaia_set_flags(GaiaCore)

if (GAIA_NO_EXCEPTIONS_CHECK AND NOT MSVC)
    # The library alone, with exceptions and RTTI off, as Unreal builds its modules. It is built to prove it compiles
    # that way and is linked into nothing.
    add_library(GaiaCoreNoExceptions STATIC ${GAIA_CORE_SOURCES})
    target_include_directories(GaiaCoreNoExceptions PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Gaia.Core")
    target_link_libraries(GaiaCoreNoExceptions PRIVATE pugixml)
    gaia_set_flags(GaiaCoreNoExceptions)
    target_compile_options(GaiaCoreNoExceptions PRIVATE -fno-exceptions -fno-rtti)
endif ()

add_executable(GaiaCoreTests ${GAIA_CORE_TEST_SOURCES})
target_include_directories(GaiaCoreTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Gaia.Core.Tests")
target_include_directories(GaiaCoreTests SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/doctest")
target_compile_definitions(GaiaCoreTests PRIVATE GAIA_GOLDEN_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/Gaia.Core.Tests/Golden")
# The C# project's own guard.xml and sniper.xml, which the specs read in place rather than copy.
target_compile_definitions(GaiaCoreTests PRIVATE
        GAIA_INTEGRATION_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/../Gaia.Core.Tests/Integration")
target_link_libraries(GaiaCoreTests PRIVATE GaiaCore)
gaia_set_flags(GaiaCoreTests)

# The host specs use the library as a game would, through its public members alone, with their own entry point.
add_executable(GaiaCoreHostSpecs ${GAIA_CORE_HOST_SPEC_SOURCES})
target_include_directories(GaiaCoreHostSpecs PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Gaia.Core.HostSpecs")
target_include_directories(GaiaCoreHostSpecs SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/doctest")
target_compile_definitions(GaiaCoreHostSpecs PRIVATE
        GAIA_INTEGRATION_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/../Gaia.Core.Tests/Integration")
target_link_libraries(GaiaCoreHostSpecs PRIVATE GaiaCore)
gaia_set_flags(GaiaCoreHostSpecs)

enable_testing()
add_test(NAME GaiaCoreTests COMMAND GaiaCoreTests)
add_test(NAME GaiaCoreHostSpecs COMMAND GaiaCoreHostSpecs)
