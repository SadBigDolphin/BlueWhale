juce_add_plugin(BlueWhale
    VERSION 0.1.0
    COMPANY_NAME "Melancholy Dolphin"
    BUNDLE_ID com.melancholydolphin.bluewhale
    PLUGIN_MANUFACTURER_CODE Mdph
    PLUGIN_CODE BwOd
    PRODUCT_NAME "Blue Whale"
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Distortion
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(BlueWhaleArt NAMESPACE WhaleArt HEADER_NAME WhaleArt.h SOURCES Assets/Whales.png)
target_sources(BlueWhale PRIVATE Source/Processor.cpp Source/Processor.h
    Source/Drive.h Source/Alignment.h Source/Circuit.h Source/Artwork.h Source/Editor.cpp)
target_compile_features(BlueWhale PRIVATE cxx_std_20)
target_compile_definitions(BlueWhale PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(BlueWhale PRIVATE BlueWhaleArt juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

option(BLUE_WHALE_TESTS "Build Blue Whale VST3 and editor checks" OFF)
if(BLUE_WHALE_TESTS)
    add_executable(BlueWhaleChecks Tests/Checks.cpp)
    target_compile_features(BlueWhaleChecks PRIVATE cxx_std_20)
    target_link_libraries(BlueWhaleChecks PRIVATE BlueWhale)
    target_include_directories(BlueWhaleChecks PRIVATE $<TARGET_PROPERTY:BlueWhale,INCLUDE_DIRECTORIES>)
    target_compile_definitions(BlueWhaleChecks PRIVATE $<TARGET_PROPERTY:BlueWhale,COMPILE_DEFINITIONS>)

    juce_add_console_app(BlueWhaleHost VERSION 0.1.0 PRODUCT_NAME "BlueWhaleHost")
    target_sources(BlueWhaleHost PRIVATE Tests/Host.cpp)
    target_compile_features(BlueWhaleHost PRIVATE cxx_std_20)
    target_compile_definitions(BlueWhaleHost PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(BlueWhaleHost PRIVATE juce::juce_audio_processors juce::juce_audio_formats
        juce::juce_recommended_config_flags)
endif()

if(MSVC)
    foreach(t BlueWhale BlueWhaleChecks BlueWhaleHost)
        if(TARGET ${t})
            target_compile_options(${t} PRIVATE /MP5 /utf-8)
        endif()
    endforeach()
endif()
