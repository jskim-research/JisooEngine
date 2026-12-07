find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

set(JISOO_HEADER_GENERATOR
    "${PROJECT_SOURCE_DIR}/Scripts/GenerateHeaders.py"
)
set(JISOO_ENGINE_GENERATED_ROOT
    "${CMAKE_CURRENT_SOURCE_DIR}/Intermediate/Generated"
)
set(JISOO_ENGINE_REFLECTION_HUB
    "${JISOO_ENGINE_GENERATED_ROOT}/Reflection.gen.cpp"
)

file(GLOB_RECURSE JISOO_ENGINE_REFLECTION_HEADERS
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Runtime/*.h"
)

execute_process(
    COMMAND
        "${Python3_EXECUTABLE}"
        "${JISOO_HEADER_GENERATOR}"
        --source-root "${CMAKE_CURRENT_SOURCE_DIR}/Source"
        --generated-root "${JISOO_ENGINE_GENERATED_ROOT}"
        --module JisooEngine
    RESULT_VARIABLE JISOO_ENGINE_REFLECTION_RESULT
    OUTPUT_VARIABLE JISOO_ENGINE_REFLECTION_OUTPUT
    ERROR_VARIABLE JISOO_ENGINE_REFLECTION_ERROR
)

if(NOT JISOO_ENGINE_REFLECTION_RESULT EQUAL 0)
    message(FATAL_ERROR
        "Failed to generate JisooEngine reflection code.\n"
        "${JISOO_ENGINE_REFLECTION_OUTPUT}${JISOO_ENGINE_REFLECTION_ERROR}"
    )
endif()

add_custom_target(JisooEngineReflectionCode
    COMMAND
        "${Python3_EXECUTABLE}"
        "${JISOO_HEADER_GENERATOR}"
        --source-root "${CMAKE_CURRENT_SOURCE_DIR}/Source"
        --generated-root "${JISOO_ENGINE_GENERATED_ROOT}"
        --module JisooEngine
    BYPRODUCTS "${JISOO_ENGINE_REFLECTION_HUB}"
    DEPENDS
        "${JISOO_HEADER_GENERATOR}"
        ${JISOO_ENGINE_REFLECTION_HEADERS}
    COMMENT "Generating JisooEngine UObject metadata"
    VERBATIM
)

set_source_files_properties(
    "${JISOO_ENGINE_REFLECTION_HUB}"
    PROPERTIES GENERATED TRUE
)

file(GLOB_RECURSE JISOO_ENGINE_RUNTIME_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Runtime/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Runtime/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Runtime/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Runtime/*.inl"
)

add_library(JisooEngineRuntime STATIC
    ${JISOO_ENGINE_RUNTIME_SOURCES}
    "${JISOO_ENGINE_REFLECTION_HUB}"
)
add_library(JisooEngine::Runtime ALIAS JisooEngineRuntime)

add_dependencies(JisooEngineRuntime JisooEngineReflectionCode)

target_link_libraries(JisooEngineRuntime
    PRIVATE
        d3d12
        d3dcompiler
        dxgi
)

target_compile_definitions(JisooEngineRuntime
    PRIVATE
        JISOO_ENGINE_SHADER_DIRECTORY=L"${CMAKE_CURRENT_SOURCE_DIR}/Shaders"
)

target_include_directories(JisooEngineRuntime
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
        "${JISOO_ENGINE_GENERATED_ROOT}"
)

jisoo_configure_target(JisooEngineRuntime "${CMAKE_CURRENT_SOURCE_DIR}")

source_group(
    TREE "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    PREFIX "Source"
    FILES ${JISOO_ENGINE_RUNTIME_SOURCES}
)

source_group("Generated" FILES "${JISOO_ENGINE_REFLECTION_HUB}")

file(GLOB_RECURSE JISOO_ENGINE_EDITOR_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Editor/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Editor/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Editor/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Editor/*.inl"
)

set(JISOO_IMGUI_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/imgui.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/imgui_draw.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/imgui_tables.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/imgui_widgets.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/backends/imgui_impl_dx12.cpp"
)
set(JISOO_IMGUI_HEADERS
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/LICENSE.txt"
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/imconfig.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/imgui.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/imgui_internal.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/imstb_rectpack.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/imstb_textedit.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/imstb_truetype.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/backends/imgui_impl_dx12.h"
)

add_library(JisooEngineEditor STATIC
    ${JISOO_ENGINE_EDITOR_SOURCES}
    ${JISOO_IMGUI_SOURCES}
    ${JISOO_IMGUI_HEADERS}
)
add_library(JisooEngine::Editor ALIAS JisooEngineEditor)

target_include_directories(JisooEngineEditor
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui"
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGui/backends"
)

target_link_libraries(JisooEngineEditor
    PUBLIC
        JisooEngine::Runtime
    PRIVATE
        d3d12
        d3dcompiler
)

set_source_files_properties(${JISOO_IMGUI_SOURCES} PROPERTIES COMPILE_OPTIONS "/W0")

jisoo_configure_target(JisooEngineEditor "${CMAKE_CURRENT_SOURCE_DIR}")

source_group(
    TREE "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    PREFIX "Source"
    FILES ${JISOO_ENGINE_EDITOR_SOURCES}
)

source_group("ThirdParty/ImGui" FILES ${JISOO_IMGUI_SOURCES} ${JISOO_IMGUI_HEADERS})

set_property(
    TARGET JisooEngineRuntime JisooEngineEditor JisooEngineReflectionCode
    PROPERTY FOLDER "JisooEngine"
)

if(BUILD_TESTING)
    set(JISOO_TEST_GENERATED_ROOT
        "${CMAKE_CURRENT_SOURCE_DIR}/Intermediate/GeneratedTests"
    )
    set(JISOO_TEST_REFLECTION_HUB
        "${JISOO_TEST_GENERATED_ROOT}/Reflection.gen.cpp"
    )

    file(GLOB_RECURSE JISOO_ENGINE_TEST_SOURCES
        CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Tests/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Tests/*.h"
    )
    file(GLOB_RECURSE JISOO_TEST_REFLECTION_HEADERS
        CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Tests/*.h"
    )

    execute_process(
        COMMAND
            "${Python3_EXECUTABLE}"
            "${JISOO_HEADER_GENERATOR}"
            --source-root "${CMAKE_CURRENT_SOURCE_DIR}/Tests"
            --generated-root "${JISOO_TEST_GENERATED_ROOT}"
            --module JisooEngineTests
        RESULT_VARIABLE JISOO_TEST_REFLECTION_RESULT
        OUTPUT_VARIABLE JISOO_TEST_REFLECTION_OUTPUT
        ERROR_VARIABLE JISOO_TEST_REFLECTION_ERROR
    )

    if(NOT JISOO_TEST_REFLECTION_RESULT EQUAL 0)
        message(FATAL_ERROR
            "Failed to generate UObject test reflection code.\n"
            "${JISOO_TEST_REFLECTION_OUTPUT}${JISOO_TEST_REFLECTION_ERROR}"
        )
    endif()

    add_custom_target(JisooEngineTestReflectionCode
        COMMAND
            "${Python3_EXECUTABLE}"
            "${JISOO_HEADER_GENERATOR}"
            --source-root "${CMAKE_CURRENT_SOURCE_DIR}/Tests"
            --generated-root "${JISOO_TEST_GENERATED_ROOT}"
            --module JisooEngineTests
        BYPRODUCTS "${JISOO_TEST_REFLECTION_HUB}"
        DEPENDS
            "${JISOO_HEADER_GENERATOR}"
            ${JISOO_TEST_REFLECTION_HEADERS}
        COMMENT "Generating UObject test metadata"
        VERBATIM
    )

    set_source_files_properties(
        "${JISOO_TEST_REFLECTION_HUB}"
        PROPERTIES GENERATED TRUE
    )

    add_executable(JisooEngineTests
        ${JISOO_ENGINE_TEST_SOURCES}
        "${JISOO_TEST_REFLECTION_HUB}"
    )
    add_dependencies(
        JisooEngineTests
        JisooEngineReflectionCode
        JisooEngineTestReflectionCode
    )
    target_include_directories(JisooEngineTests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/Tests"
            "${JISOO_TEST_GENERATED_ROOT}"
    )
    target_link_libraries(
        JisooEngineTests
        PRIVATE
            JisooEngine::Runtime
            JisooEngine::Editor
    )
    jisoo_configure_target(JisooEngineTests "${CMAKE_CURRENT_SOURCE_DIR}")

    add_test(NAME Jisoo.Math COMMAND JisooEngineTests --suite Math)
    add_test(NAME Jisoo.Color COMMAND JisooEngineTests --suite Color)
    add_test(NAME Jisoo.CoreUObject COMMAND JisooEngineTests --suite CoreUObject)
    add_test(NAME Jisoo.EngineLifecycle COMMAND JisooEngineTests --suite EngineLifecycle)
    add_test(NAME Jisoo.SceneComponent COMMAND JisooEngineTests --suite SceneComponent)
    add_test(NAME Jisoo.RenderScene COMMAND JisooEngineTests --suite RenderScene)
    add_test(NAME Jisoo.Viewport COMMAND JisooEngineTests --suite Viewport)
    add_test(NAME Jisoo.Input COMMAND JisooEngineTests --suite Input)
    add_test(NAME Jisoo.Renderer COMMAND JisooEngineTests --suite Renderer)
    add_test(NAME Jisoo.FrameTimer COMMAND JisooEngineTests --suite FrameTimer)
    add_test(NAME Jisoo.FrameStats COMMAND JisooEngineTests --suite FrameStats)
    add_test(NAME Jisoo.WorldOutlinerActions COMMAND JisooEngineTests --suite WorldOutlinerActions)
    add_test(NAME Jisoo.UploadPageAllocator COMMAND JisooEngineTests --suite UploadPageAllocator)
    add_test(NAME Jisoo.EditorSelection COMMAND JisooEngineTests --suite EditorSelection)
    add_test(NAME Jisoo.EditorViewportGrid COMMAND JisooEngineTests --suite EditorViewportGrid)
    add_test(NAME Jisoo.EditorViewportFocus COMMAND JisooEngineTests --suite EditorViewportFocus)
    add_test(NAME Jisoo.DetailsTransformEditor COMMAND JisooEngineTests --suite DetailsTransformEditor)
    add_test(
        NAME JisooHeaderGenerator
        COMMAND "${Python3_EXECUTABLE}" "${JISOO_HEADER_GENERATOR}" --self-test
    )

    source_group(
        TREE "${CMAKE_CURRENT_SOURCE_DIR}/Tests"
        PREFIX "Tests"
        FILES ${JISOO_ENGINE_TEST_SOURCES}
    )
    source_group("Generated" FILES "${JISOO_TEST_REFLECTION_HUB}")
    set_property(
        TARGET JisooEngineTests JisooEngineTestReflectionCode
        PROPERTY FOLDER "JisooEngine/Tests"
    )
endif()
