cmake_minimum_required(VERSION 3.20)

project(DSCPSAV LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

add_library(terminalui STATIC
    TerminalUI/Render/RenderBlock.cpp
    TerminalUI/Render/SystemInterface.cpp
    TerminalUI/Render/AreaBuffer.cpp
    TerminalUI/Render/Renderer.cpp
)
target_include_directories(terminalui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/TerminalUI)

add_library(sortalgorithm STATIC
    SortAlgorithm/AlgorithmBase.cpp
    SortAlgorithm/SortRouter.cpp
    SortAlgorithm/AlgImpls/ANaturalMergeSort.cpp
    SortAlgorithm/AlgImpls/ATWQuickSort.cpp
    SortAlgorithm/AlgImpls/AIntroSort.cpp
    SortAlgorithm/SortContext.cpp
    SortAlgorithm/AlgImpls/ABubbleSort.cpp
    SortAlgorithm/AlgImpls/AReadyRunSort.cpp
    SortAlgorithm/AlgImpls/AInsertionSort.cpp
    SortAlgorithm/AlgImpls/ASelectionSort.cpp
    SortAlgorithm/AlgImpls/AQuickSort.cpp
    SortAlgorithm/AlgImpls/AMergeSort.cpp
    SortAlgorithm/AlgImpls/AShellSort.cpp
    SortAlgorithm/AlgImpls/AHeapSort.cpp
    SortAlgorithm/AlgImpls/ARadixSort.cpp
)
target_include_directories(sortalgorithm PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/SortAlgorithm)

find_package(Threads REQUIRED)
include(CTest)
if(BUILD_TESTING)
    add_executable(sort_tests SortAlgorithm/test.cpp)
    target_link_libraries(sort_tests PRIVATE sortalgorithm Threads::Threads)
    add_test(NAME sort_tests COMMAND sort_tests)
    add_executable(render_tests TerminalUI/test.cpp)
    target_link_libraries(render_tests PRIVATE terminalui)
    add_test(NAME render_tests COMMAND render_tests)
    add_executable(rank_tests UserInterface/RankTest.cpp UserInterface/RankMode.cpp)
    target_link_libraries(rank_tests PRIVATE terminalui sortalgorithm Threads::Threads)
    add_test(NAME rank_tests COMMAND rank_tests)
    add_executable(routing_tests UserInterface/PlayRoutingTest.cpp UserInterface/PlayRouting.cpp)
    target_link_libraries(routing_tests PRIVATE terminalui sortalgorithm Threads::Threads)
    add_test(NAME routing_tests COMMAND routing_tests)
    set_tests_properties(routing_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endif()

add_executable(dscpsav UserInterface/main.cpp UserInterface/MainPage.cpp
    UserInterface/VisualMode.cpp UserInterface/RankMode.cpp
    UserInterface/PlayRouting.cpp)
target_link_libraries(dscpsav PRIVATE terminalui sortalgorithm Threads::Threads)

if(MSVC)
    target_compile_options(terminalui PRIVATE /W4)
    target_compile_options(dscpsav PRIVATE /W4)
else()
    target_compile_options(terminalui PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(dscpsav PRIVATE -Wall -Wextra -Wpedantic)
endif()

