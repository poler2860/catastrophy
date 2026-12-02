CPMAddPackage(
    NAME Catch2
    GITHUB_REPOSITORY catchorg/Catch2
    VERSION 3.16.1)

juce_add_console_app(cp_tests PRODUCT_NAME "cp_tests")

target_sources(cp_tests PRIVATE
    main.cpp
    TestSupport.cpp
    AllocationGuard.cpp
    unit/ParamSpecTests.cpp
    unit/RegistryTests.cpp
    unit/BoardModelTests.cpp
    unit/ParameterPoolTests.cpp
    engine/EngineTests.cpp
    state/StateTests.cpp
    rt/RealtimeTests.cpp
    ui/BoardLayoutTests.cpp
    ui/EditorTests.cpp)

target_include_directories(cp_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Tests compare samples exactly on purpose (bit-exact pass-through, bypass). Linked
# after JUCE's warning flags so it comes later on the command line and wins.
add_library(cp_test_flags INTERFACE)
target_compile_options(cp_test_flags INTERFACE -Wno-float-equal)

target_link_libraries(cp_tests
    PRIVATE
        cp_ui
        Catch2::Catch2
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
        cp_test_flags)

add_test(NAME cp_tests COMMAND cp_tests)
