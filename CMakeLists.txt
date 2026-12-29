cmake_minimum_required(VERSION 3.28)

project(modwin_engine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)

# Keep generated files in the build tree instead of mixing them with source files.
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")


find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_image CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(tinyxml2 CONFIG REQUIRED)

add_library(modwin_imgui STATIC
        external/imgui/imgui.cpp
        external/imgui/imgui_demo.cpp
        external/imgui/imgui_draw.cpp
        external/imgui/imgui_tables.cpp
        external/imgui/imgui_widgets.cpp
        external/imgui/imgui_impl_sdl3.cpp
        external/imgui/imgui_impl_sdlrenderer3.cpp
)

target_include_directories(modwin_imgui PUBLIC external/imgui)
target_link_libraries(modwin_imgui PUBLIC SDL3::SDL3)

add_library(modwin_engine STATIC
        src/component/Animation.cpp
        src/core/Engine.cpp
        src/core/Log.cpp
        src/core/ResourcePaths.cpp
        src/graphics/MapDocument.cpp
        src/graphics/MapParser.cpp
        src/graphics/MapSerializer.cpp
        src/graphics/TextureManager.cpp
        src/graphics/TileCoordinate.cpp
        src/graphics/TileLayer.cpp
        src/input/InputHandler.cpp
        src/physics/KinematicMovement.cpp
        src/physics/RigidBody.cpp
        src/physics/Vector2D.cpp
        src/runtime/RuntimeWorld.cpp
        src/time/Time.cpp
        src/editor/EditorState.cpp
        src/editor/EditorUI.cpp
        src/editor/EditorCamera.cpp
        src/editor/EditorController.cpp
        src/game/GameCamera.cpp
        src/physics/CollisionWorld.cpp
        src/camera/Camera2D.cpp
        src/audio/AudioManager.cpp
)

add_library(modwin::engine ALIAS modwin_engine)

target_include_directories(modwin_engine PUBLIC include)

target_link_libraries(modwin_engine
        PUBLIC
        SDL3::SDL3
        $<IF:$<TARGET_EXISTS:SDL3_image::SDL3_image-shared>,SDL3_image::SDL3_image-shared,SDL3_image::SDL3_image-static>
        spdlog::spdlog
        tinyxml2::tinyxml2
        modwin_imgui
)

add_library(modwin_gameplay STATIC
        src/game/GameSession.cpp
        src/game/Weapon.cpp
        src/game/PlayerSprite.cpp
        src/game/EnemySprite.cpp
        src/game/ProjectileSprite.cpp
        src/game/TriggerSprite.cpp
        src/game/CollectibleSprite.cpp
        src/game/Sprite.cpp
        src/game/SpriteFactory.cpp
        src/game/NpcBrain.cpp
)

add_library(modwin::gameplay ALIAS modwin_gameplay)

target_include_directories(modwin_gameplay PUBLIC include)

add_executable(modwin_game src/main.cpp)
target_link_libraries(modwin_game PRIVATE modwin::engine modwin::gameplay)

if (BUILD_TESTING)
    add_executable(modwin_tests tests/TileEditingTests.cpp)
    target_link_libraries(modwin_tests PRIVATE modwin::engine)

    add_executable(modwin_foundation_tests tests/FoundationTests.cpp)
    target_link_libraries(modwin_foundation_tests PRIVATE modwin::engine modwin::gameplay)

    add_executable(modwin_abi_c_test tests/AbiCCompatibilityTest.c)
    target_include_directories(modwin_abi_c_test PRIVATE include)

    add_executable(modwin_game_module_tests tests/GameModuleContractTests.cpp)
    target_link_libraries(modwin_game_module_tests PRIVATE modwin::gameplay)

    add_executable(modwin_game_session_tests tests/GameSessionTests.cpp)
    target_link_libraries(modwin_game_session_tests PRIVATE modwin::gameplay)

    add_executable(modwin_weapon_tests tests/WeaponTests.cpp)
    target_link_libraries(modwin_weapon_tests PRIVATE modwin::gameplay)

    add_test(
            NAME modwin_tile_editing_tests
            COMMAND modwin_tests
            "${CMAKE_SOURCE_DIR}/resources/maps/map.tmx"
            "${CMAKE_BINARY_DIR}/test-output"
    )

    add_test(NAME modwin_foundation_tests COMMAND modwin_foundation_tests)
    add_test(NAME modwin_abi_c_test COMMAND modwin_abi_c_test)
    add_test(NAME modwin_game_module_tests COMMAND modwin_game_module_tests)
    add_test(NAME modwin_weapon_tests COMMAND modwin_weapon_tests)

    get_filename_component(MODWIN_COMPILER_DIRECTORY "${CMAKE_CXX_COMPILER}" DIRECTORY)
    set_tests_properties(
            modwin_tile_editing_tests
            modwin_foundation_tests
            modwin_abi_c_test
            modwin_game_module_tests
            modwin_weapon_tests
            PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${MODWIN_COMPILER_DIRECTORY}"
    )
endif ()

function(modwin_enable_warnings target_name)
    if (MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive-)
    elseif (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif ()
endfunction()

modwin_enable_warnings(modwin_engine)
modwin_enable_warnings(modwin_gameplay)
modwin_enable_warnings(modwin_game)
if (BUILD_TESTING)
    modwin_enable_warnings(modwin_tests)
    modwin_enable_warnings(modwin_foundation_tests)
    modwin_enable_warnings(modwin_abi_c_test)
    modwin_enable_warnings(modwin_game_module_tests)
    modwin_enable_warnings(modwin_weapon_tests)
endif ()

# Place runtime libraries beside the executable for local development.
if (WIN32)
    add_custom_command(TARGET modwin_game POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:SDL3::SDL3>"
            "$<TARGET_FILE_DIR:modwin_game>"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:SDL3_image::SDL3_image>"
            "$<TARGET_FILE_DIR:modwin_game>"
            COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_SOURCE_DIR}/resources"
            "$<TARGET_FILE_DIR:modwin_game>/resources"
            VERBATIM
    )
endif ()
add_custom_command(TARGET modwin_game POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_SOURCE_DIR}/resources"
        "$<TARGET_FILE_DIR:modwin_game>/resources"
        VERBATIM
)
if (WIN32)
    add_custom_command(TARGET modwin_game POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E $<IF:$<BOOL:$<TARGET_RUNTIME_DLLS:modwin_game>>,copy_if_different,true>
            $<TARGET_RUNTIME_DLLS:modwin_game>
            "$<TARGET_FILE_DIR:modwin_game>"
            COMMAND_EXPAND_LISTS
            VERBATIM
    )
endif ()
if (MINGW)
    get_filename_component(MODWIN_MINGW_RUNTIME_DIRECTORY "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach (MODWIN_RUNTIME_DLL libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll)
        if (EXISTS "${MODWIN_MINGW_RUNTIME_DIRECTORY}/${MODWIN_RUNTIME_DLL}")
            add_custom_command(TARGET modwin_game POST_BUILD
                    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${MODWIN_MINGW_RUNTIME_DIRECTORY}/${MODWIN_RUNTIME_DLL}"
                    "$<TARGET_FILE_DIR:modwin_game>"
                    VERBATIM
            )
        endif ()
    endforeach ()
endif ()
