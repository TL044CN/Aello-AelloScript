cmake_minimum_required(VERSION 3.20)

include(CMakeFiles/version.cmake)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# AelloMetagen reads this to learn the real compile flags for the headers it scans.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(Aello_Script
    VERSION ${PROJECT_VERSION}
    DESCRIPTION "Aello_Script - backend-agnostic ECS scripting seam, native C++ + C#/CoreCLR backends"
    LANGUAGES CXX
)

# The CoreCLR (C#) script backend. Off, or `dotnet` not found, drops the whole
# Managed/ subtree + IScriptAsset and clears AELLO_SCRIPT_HAS_MANAGED.
option(AELLO_BUILD_SCRIPTING_MANAGED "Build the CoreCLR (C#) script backend" ON)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

include(CMakeFiles/doxygen.cmake)

# The C# SDK under managed/Aello.Scripting/ and the C# scripting guide are NOT
# listed here: they are documented as their own Doxygen set (see
# CMakeFiles/doxygen.cmake / Doxyfile.csharp.in) so the SDK's Aello.* classes
# don't merge onto the identically named C++ Aello:: ones.
add_doxygen_input(
    "${CMAKE_CURRENT_SOURCE_DIR}/include/Aello_Script/"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/"
    "${CMAKE_CURRENT_SOURCE_DIR}/docs/mainpage.dox"
)

# When add_subdirectory()'d after AelloEngine/AelloPhysics (as the combined
# workspace does) the targets already exist and this is a no-op. Configured on
# its own, fall back to find_package().
if(NOT TARGET Aello::Engine)
    find_package(Aello CONFIG QUIET)
endif()
if(NOT TARGET Aello::Physics)
    find_package(Aello_Physics CONFIG QUIET)
endif()

if(NOT TARGET Aello::Engine OR NOT TARGET Aello::Physics)
    message(FATAL_ERROR "Aello_Script requires the Aello::Engine and Aello::Physics targets - either "
                         "add_subdirectory(AelloEngine) and add_subdirectory(AelloPhysics) before "
                         "add_subdirectory(AelloScript), or install them and point CMAKE_PREFIX_PATH at them")
endif()

# --- CoreCLR backend toolchain discovery -------------------------------------
set(AELLO_SCRIPT_HAS_MANAGED OFF)
if(AELLO_BUILD_SCRIPTING_MANAGED)
    find_program(AELLO_SCRIPT_DOTNET NAMES dotnet HINTS /usr/share/dotnet /usr/lib/dotnet ENV DOTNET_ROOT)
    file(GLOB _aello_nethost_dirs "/usr/share/dotnet/packs/Microsoft.NETCore.App.Host.*/*/runtimes/*/native"
                                  "/usr/lib/dotnet/packs/Microsoft.NETCore.App.Host.*/*/runtimes/*/native")
    find_path(AELLO_SCRIPT_NETHOST_INCLUDE NAMES nethost.h HINTS ${_aello_nethost_dirs})
    find_library(AELLO_SCRIPT_NETHOST_LIB NAMES nethost libnethost HINTS ${_aello_nethost_dirs})

    if(AELLO_SCRIPT_DOTNET AND AELLO_SCRIPT_NETHOST_INCLUDE AND AELLO_SCRIPT_NETHOST_LIB)
        set(AELLO_SCRIPT_HAS_MANAGED ON)
    else()
        message(FATAL_ERROR
            "Aello_Script: the CoreCLR backend needs the .NET SDK (dotnet + nethost.h/libnethost). "
            "Install it (e.g. `pacman -S dotnet-sdk`), or configure with -DAELLO_BUILD_SCRIPTING_MANAGED=OFF.")
    endif()
endif()

file(GLOB_RECURSE ${PROJECT_NAME}_SOURCE source/*.cpp)
if(NOT AELLO_SCRIPT_HAS_MANAGED)
    file(GLOB_RECURSE _aello_managed_src source/Managed/*.cpp)
    list(REMOVE_ITEM ${PROJECT_NAME}_SOURCE ${_aello_managed_src})
endif()

add_library(${PROJECT_NAME} SHARED ${${PROJECT_NAME}_SOURCE})
target_include_directories(${PROJECT_NAME} PRIVATE include/Aello_Script)
target_include_directories(${PROJECT_NAME} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    Aello::Engine
    Aello::Physics
)

if(AELLO_SCRIPT_HAS_MANAGED)
    target_include_directories(${PROJECT_NAME} PRIVATE ${AELLO_SCRIPT_NETHOST_INCLUDE})
    target_link_libraries(${PROJECT_NAME} PRIVATE ${AELLO_SCRIPT_NETHOST_LIB} ${CMAKE_DL_LIBS})
    target_compile_definitions(${PROJECT_NAME}
        PUBLIC AELLO_SCRIPT_HAS_MANAGED
        PRIVATE
            AELLO_SCRIPT_DOTNET_PATH="${AELLO_SCRIPT_DOTNET}"
            AELLO_SCRIPT_MANAGED_DLL_DIR="${CMAKE_CURRENT_BINARY_DIR}/lib")

    # Build the Aello.Scripting C# SDK next to libAello_Script.so.
    file(GLOB_RECURSE _aello_sdk_src CONFIGURE_DEPENDS
        managed/Aello.Scripting/*.cs managed/Aello.Scripting/*.csproj)
    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/lib/Aello.Scripting.dll
               ${CMAKE_CURRENT_BINARY_DIR}/lib/Aello.Scripting.xml
        COMMAND ${AELLO_SCRIPT_DOTNET} build
                ${CMAKE_CURRENT_SOURCE_DIR}/managed/Aello.Scripting/Aello.Scripting.csproj
                -c Release -o ${CMAKE_CURRENT_BINARY_DIR}/lib --nologo -v quiet
        DEPENDS ${_aello_sdk_src}
        COMMENT "dotnet build Aello.Scripting"
        VERBATIM)
    add_custom_target(Aello_Script_ManagedSdk ALL DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/lib/Aello.Scripting.dll)
    add_dependencies(${PROJECT_NAME} Aello_Script_ManagedSdk)

    # Aello.Scripting.xml (the API doc comments, see <GenerateDocumentationFile> in
    # Aello.Scripting.csproj) ships alongside the .dll it documents so a scripts/
    # folder opened directly in an external editor (VSCode + OmniSharp/C# Dev Kit)
    # gets hover tooltips; see ScriptScaffold::ensureProject(), which copies both
    # into a new project's own lib/ the same way.
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/lib/Aello.Scripting.dll
                  ${CMAKE_CURRENT_BINARY_DIR}/lib/Aello.Scripting.xml
                  ${CMAKE_CURRENT_BINARY_DIR}/lib/Aello.Scripting.runtimeconfig.json
            DESTINATION ${CMAKE_INSTALL_LIBDIR})
endif()

# Generated ECS reflection for ScriptComponent. aello_add_reflection is defined by
# AelloEngine's reflection.cmake - already loaded in a workspace build; pulled from
# the installed Aello package otherwise.
if(NOT COMMAND aello_add_reflection)
    include("${Aello_DIR}/reflection.cmake" OPTIONAL)
endif()
if(COMMAND aello_add_reflection)
    aello_add_reflection(${PROJECT_NAME}
        SCAN_DIRS        ${CMAKE_CURRENT_SOURCE_DIR}/include/Aello_Script
        INCLUDE_ROOT     ${CMAKE_CURRENT_SOURCE_DIR}/include/Aello_Script
        GENERATED_PREFIX Aello_Script/Generated
        OUT_DIR          ${CMAKE_CURRENT_BINARY_DIR}/include
        BUILD_DIR        ${CMAKE_BINARY_DIR}
        REFERENCE_TU     ${CMAKE_CURRENT_SOURCE_DIR}/source/ScriptSystem.cpp
    )
    if(${PROJECT_NAME}_REFLECTION_REGISTRATIONS_CPP)
        target_sources(${PROJECT_NAME} PRIVATE ${${PROJECT_NAME}_REFLECTION_REGISTRATIONS_CPP})
    endif()
endif()

# The C# scripting SDK's "<Component>Ref" wrapper classes (managed/Aello.Scripting/
# Generated/GeneratedComponentRefs.cs) are generated the same way, but by
# re-scanning AelloEngine's and AelloPhysics's own AELLO_COMPONENT-marked
# headers instead of AelloScript's own (their components are what a script
# actually wants a Ref for); AelloEngine/AelloPhysics don't know or care
# about this, so it's driven from here instead of their own aello_add_reflection()
# calls. C++ output (OUT_DIR) is deliberately omitted: those headers already
# got their own .reflect.hpp/registration from Engine's/Physics's own calls;
# this pass exists purely for the C# side.
if(AELLO_SCRIPT_HAS_MANAGED AND COMMAND aello_add_reflection AND TARGET Aello::Engine AND TARGET Aello::Physics)
    aello_add_reflection(Aello_Script_ManagedSdk
        SCAN_DIRS      ${Aello_SOURCE_DIR}/include/Aello
                       ${Aello_Physics_SOURCE_DIR}/include/Aello_Physics
        INCLUDE_ROOT   ${Aello_SOURCE_DIR}/include/Aello
        CSHARP_OUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/managed/Aello.Scripting/Generated
        BUILD_DIR      ${CMAKE_BINARY_DIR}
        REFERENCE_TU   ${CMAKE_CURRENT_SOURCE_DIR}/source/ScriptSystem.cpp
    )
endif()

# Ship-friendly RPATH: search next to this library itself first - see the matching
# comment in AelloPhysics/CMakeLists.txt.
set(AELLO_SCRIPT_LOCAL_RPATH_ORIGIN "$ORIGIN")
if(APPLE)
    set(AELLO_SCRIPT_LOCAL_RPATH_ORIGIN "@loader_path")
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/lib
    LIBRARY_OUTPUT_NAME ${PROJECT_NAME}
    EXPORT_NAME Script
    BUILD_RPATH "${AELLO_SCRIPT_LOCAL_RPATH_ORIGIN}"
    INSTALL_RPATH "${AELLO_SCRIPT_LOCAL_RPATH_ORIGIN}"
)

add_library(Aello::Script ALIAS ${PROJECT_NAME})

# Contribute to the Aello::Aello umbrella target if it's around - see the matching
# comment in Aello_GUI's own CMakeLists.txt.
if(TARGET AelloUmbrella)
    target_link_libraries(AelloUmbrella INTERFACE Aello::Script)
endif()

# Off by default so a normal workspace build never builds/links these - opt in
# with -DAELLO_SCRIPT_BUILD_TESTS=ON.
option(AELLO_SCRIPT_BUILD_TESTS "Build AelloScript's standalone test executables" OFF)
if(AELLO_SCRIPT_BUILD_TESTS)
    add_executable(Aello_Script_SystemTests tests/ScriptSystemTests.cpp)
    target_link_libraries(Aello_Script_SystemTests PRIVATE ${PROJECT_NAME})

    # The XML round-trip test compiles to an empty pass when the engine was built
    # without libxml2 (it checks AELLO_HAS_XML from Aello/Core/Config.hpp itself).
    add_executable(Aello_Script_XmlTests tests/ScriptComponentXmlTests.cpp)
    target_link_libraries(Aello_Script_XmlTests PRIVATE ${PROJECT_NAME})
    target_compile_definitions(Aello_Script_XmlTests PRIVATE
        AELLO_SCRIPT_TEST_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")

    if(AELLO_SCRIPT_HAS_MANAGED)
        # The test builds tests/managed/TestScripts via IScriptAsset at run time
        # (which references Aello.Scripting by project reference), so it only needs
        # the SDK dll present next to the module.
        add_executable(Aello_Script_ManagedTests tests/ManagedBackendTests.cpp)
        target_link_libraries(Aello_Script_ManagedTests PRIVATE ${PROJECT_NAME})
        add_dependencies(Aello_Script_ManagedTests Aello_Script_ManagedSdk)
        target_compile_definitions(Aello_Script_ManagedTests PRIVATE
            AELLO_SCRIPT_TEST_CSPROJ="${CMAKE_CURRENT_SOURCE_DIR}/tests/managed/TestScripts/TestScripts.csproj")
    endif()
endif()

install(TARGETS ${PROJECT_NAME}
    EXPORT Aello_ScriptTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/include/Aello_Script/Generated
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/Aello_Script
    OPTIONAL
)

# Same reasoning as Aello_GUI/Aello_Physics: only export a find_package()-able
# Config when Aello::Engine itself came from an installed Aello.
if(NOT TARGET Aello)
    install(EXPORT Aello_ScriptTargets
        FILE Aello_ScriptTargets.cmake
        NAMESPACE Aello::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Aello_Script
    )

    configure_package_config_file(
        CMakeFiles/Aello_ScriptConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/Aello_ScriptConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Aello_Script
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/Aello_ScriptConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/Aello_ScriptConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/Aello_ScriptConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Aello_Script
    )
endif()

finalize_doxygen_input()
