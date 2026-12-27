# Un plug-in per cartella, in VST3 e CLAP
function(cex_plugin TARGET NAME CODE SYNTH)
    cmake_parse_arguments(A "MIDI;MIDI_OUT" "" "SOURCES;CLAP_FEATURES;VST3_CATEGORIES" ${ARGN})
    set(MIDI_IN ${SYNTH})
    if(A_MIDI)            # effetto che riceve anche note
        set(MIDI_IN TRUE)
    endif()
    set(MIDI_OUTPUT FALSE)
    if(A_MIDI_OUT)        # manda note alla DAW
        set(MIDI_OUTPUT TRUE)
    endif()
    juce_add_plugin(${TARGET}
        COMPANY_NAME "Cex" PLUGIN_MANUFACTURER_CODE Cexx PLUGIN_CODE ${CODE}
        BUNDLE_ID "it.cex.${TARGET}" PRODUCT_NAME "${NAME}" FORMATS VST3 VERSION 1.0.0
        VST3_CATEGORIES ${A_VST3_CATEGORIES} IS_SYNTH ${SYNTH} NEEDS_MIDI_INPUT ${MIDI_IN} NEEDS_MIDI_OUTPUT ${MIDI_OUTPUT} IS_MIDI_EFFECT FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE)
    if(SYNTH)             # il pannello delle modulazioni
        list(APPEND A_SOURCES common/ModPanel.cpp)
    endif()
    target_sources(${TARGET} PRIVATE ${A_SOURCES})
    target_compile_definitions(${TARGET} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=$<BOOL:${SYNTH}>)
    target_link_libraries(${TARGET} PRIVATE juce::juce_audio_utils
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
    clap_juce_extensions_plugin(TARGET ${TARGET} CLAP_ID "it.cex.${TARGET}" CLAP_FEATURES ${A_CLAP_FEATURES})
endfunction()

cex_plugin(CexGrainDelay "Cex GrainDelay" CxGd FALSE
    SOURCES graindelay/Processor.cpp graindelay/Editor.cpp
    CLAP_FEATURES audio-effect delay granular stereo VST3_CATEGORIES Fx Delay)
cex_plugin(CexDynamics "Cex Dynamics" CxDy FALSE
    SOURCES dynamics/Processor.cpp dynamics/Editor.cpp
    CLAP_FEATURES audio-effect compressor filter stereo VST3_CATEGORIES Fx Dynamics)
cex_plugin(CexFilter "Cex Filter" CxFl FALSE
    SOURCES filter/Processor.cpp filter/Editor.cpp
    CLAP_FEATURES audio-effect filter stereo VST3_CATEGORIES Fx Filter)
target_link_libraries(CexFilter PRIVATE juce::juce_dsp)
cex_plugin(CexReverb "Cex Reverb" CxRv FALSE
    SOURCES reverb/Processor.cpp reverb/Editor.cpp
    CLAP_FEATURES audio-effect reverb stereo VST3_CATEGORIES Fx Reverb)
target_link_libraries(CexReverb PRIVATE juce::juce_dsp)
cex_plugin(CexModalFx "Cex ModalFx" CxMf FALSE MIDI
    SOURCES modalfx/Processor.cpp modalfx/Editor.cpp
    CLAP_FEATURES audio-effect filter stereo VST3_CATEGORIES Fx Filter)
target_link_libraries(CexModalFx PRIVATE juce::juce_dsp)
cex_plugin(CexCrossMod "Cex CrossMod" CxCm FALSE
    SOURCES crossmod/Processor.cpp crossmod/Editor.cpp
    CLAP_FEATURES audio-effect frequency-shifter stereo VST3_CATEGORIES Fx Modulation)
target_link_libraries(CexCrossMod PRIVATE juce::juce_dsp)
cex_plugin(CexResonator "Cex Resonator" CxRs FALSE MIDI
    SOURCES resonator/Processor.cpp resonator/Editor.cpp
    CLAP_FEATURES audio-effect filter stereo VST3_CATEGORIES Fx Filter)
cex_plugin(CexGranular "Cex Granular" CxGr FALSE
    SOURCES granular/Processor.cpp granular/Editor.cpp
    CLAP_FEATURES audio-effect granular stereo VST3_CATEGORIES Fx Delay)
cex_plugin(CexSpectral "Cex Spectral" CxSp FALSE
    SOURCES spectral/Processor.cpp spectral/Editor.cpp
    CLAP_FEATURES audio-effect pitch-shifter stereo VST3_CATEGORIES Fx "Pitch Shift")
cex_plugin(CexTableOsc "Cex TableOsc" CxTo TRUE
    SOURCES tableosc/Processor.cpp tableosc/Editor.cpp
    CLAP_FEATURES instrument synthesizer stereo VST3_CATEGORIES Instrument Synth)
cex_plugin(CexAdditive "Cex Additive" CxAd TRUE
    SOURCES additive/Processor.cpp additive/Editor.cpp
    CLAP_FEATURES instrument synthesizer additive stereo VST3_CATEGORIES Instrument Synth)
cex_plugin(CexGendy "Cex Gendy" CxGe TRUE
    SOURCES gendy/Processor.cpp gendy/Editor.cpp
    CLAP_FEATURES instrument synthesizer stereo VST3_CATEGORIES Instrument Synth)
cex_plugin(CexPulsar "Cex Pulsar" CxPu TRUE
    SOURCES pulsar/Processor.cpp pulsar/Editor.cpp
    CLAP_FEATURES instrument synthesizer granular stereo VST3_CATEGORIES Instrument Synth)
cex_plugin(CexTerrain "Cex Terrain" CxTe TRUE
    SOURCES terrain/Processor.cpp terrain/Editor.cpp
    CLAP_FEATURES instrument synthesizer stereo VST3_CATEGORIES Instrument Synth)
cex_plugin(CexAmbient "Cex Ambient" CxAm TRUE
    SOURCES ambient/Processor.cpp ambient/Editor.cpp
    CLAP_FEATURES instrument synthesizer granular stereo VST3_CATEGORIES Instrument Synth)
# i 24 modelli di Cex MacroVoice: libreria a parte, le sue definizioni non toccano il resto
file(GLOB_RECURSE CEX_PLAITS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../libs/plaits/*.cc)
add_library(cex_macrovoice STATIC ../dsp/macrovoice/Model.cpp ${CEX_PLAITS})
target_include_directories(cex_macrovoice PRIVATE ../libs/plaits)
target_compile_definitions(cex_macrovoice PRIVATE TEST _USE_MATH_DEFINES)
set_target_properties(cex_macrovoice PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(cex_macrovoice PRIVATE /W0)
else()
    target_compile_options(cex_macrovoice PRIVATE -w)
endif()
cex_plugin(CexMacroVoice "Cex MacroVoice" CxMv TRUE
    SOURCES macrovoice/Processor.cpp macrovoice/Editor.cpp
    CLAP_FEATURES instrument synthesizer stereo VST3_CATEGORIES Instrument Synth)
target_link_libraries(CexMacroVoice PRIVATE cex_macrovoice)
cex_plugin(CexStrings "Cex Strings" CxSt TRUE
    SOURCES strings/Processor.cpp strings/Editor.cpp
    CLAP_FEATURES instrument synthesizer stereo VST3_CATEGORIES Instrument Synth)
# i 48 modelli di Cex ShapeOsc: anche questi in una libreria a parte
file(GLOB_RECURSE CEX_BRAIDS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../libs/braids/*.cc)
add_library(cex_shapeosc STATIC ../dsp/shapeosc/Model.cpp ${CEX_BRAIDS})
target_include_directories(cex_shapeosc PRIVATE ../libs/braids)
target_compile_definitions(cex_shapeosc PRIVATE TEST _USE_MATH_DEFINES)
set_target_properties(cex_shapeosc PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(cex_shapeosc PRIVATE /W0)
else()
    target_compile_options(cex_shapeosc PRIVATE -w)
endif()
cex_plugin(CexShapeOsc "Cex ShapeOsc" CxSo TRUE
    SOURCES shapeosc/Processor.cpp shapeosc/Editor.cpp
    CLAP_FEATURES instrument synthesizer stereo VST3_CATEGORIES Instrument Synth)
target_link_libraries(CexShapeOsc PRIVATE cex_shapeosc)
# gli eccitatori e i corpi di Cex ModalVoice, in una libreria a parte
file(GLOB_RECURSE CEX_ELEMENTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../libs/elements/*.cc)
add_library(cex_modalvoice STATIC ../dsp/modalvoice/Model.cpp ${CEX_ELEMENTS})
target_include_directories(cex_modalvoice PRIVATE ../libs/elements)
target_compile_definitions(cex_modalvoice PRIVATE TEST _USE_MATH_DEFINES)
set_target_properties(cex_modalvoice PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(cex_modalvoice PRIVATE /W0)
else()
    target_compile_options(cex_modalvoice PRIVATE -w)
endif()
cex_plugin(CexModalVoice "Cex ModalVoice" CxMo TRUE
    SOURCES modalvoice/Processor.cpp modalvoice/Editor.cpp
    CLAP_FEATURES instrument synthesizer stereo VST3_CATEGORIES Instrument Synth)
target_link_libraries(CexModalVoice PRIVATE cex_modalvoice)
# l'onda di Cex TideOsc, in una libreria a parte
add_library(cex_tideosc STATIC ../dsp/tideosc/Model.cpp ../libs/tides2/tides2/poly_slope_generator.cc ../libs/tides2/tides2/resources.cc)
target_include_directories(cex_tideosc PRIVATE ../libs/tides2)
target_compile_definitions(cex_tideosc PRIVATE TEST _USE_MATH_DEFINES)
set_target_properties(cex_tideosc PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(cex_tideosc PRIVATE /W0)
else()
    target_compile_options(cex_tideosc PRIVATE -w)
endif()
cex_plugin(CexTideOsc "Cex TideOsc" CxTi TRUE
    SOURCES tideosc/Processor.cpp tideosc/Editor.cpp
    CLAP_FEATURES instrument synthesizer stereo VST3_CATEGORIES Instrument Synth)
target_link_libraries(CexTideOsc PRIVATE cex_tideosc)
cex_plugin(CexWavetable "Cex Wavetable" CxWv TRUE
    SOURCES wavetable/Processor.cpp wavetable/Editor.cpp ../dsp/wavetable/Waves.cpp
    CLAP_FEATURES instrument synthesizer stereo VST3_CATEGORIES Instrument Synth)
cex_plugin(CexHarmOsc "Cex HarmOsc" CxHo TRUE
    SOURCES harmosc/Processor.cpp harmosc/Editor.cpp
    CLAP_FEATURES instrument synthesizer stereo VST3_CATEGORIES Instrument Synth)
cex_plugin(CexOrbitDrum "Cex OrbitDrum" CxOd TRUE
    SOURCES orbitdrum/Processor.cpp orbitdrum/Editor.cpp
    CLAP_FEATURES instrument drum-machine stereo VST3_CATEGORIES Instrument Drum)
cex_plugin(CexAmenBreak "Cex AmenBreak" CxAb TRUE
    SOURCES amenbreak/Processor.cpp amenbreak/Editor.cpp
    CLAP_FEATURES instrument drum-machine stereo VST3_CATEGORIES Instrument Drum)
cex_plugin(CexPermute "Cex Permute" CxPt TRUE MIDI_OUT
    SOURCES permute/Processor.cpp permute/Editor.cpp
    CLAP_FEATURES note-effect instrument VST3_CATEGORIES Instrument Generator)
cex_plugin(CexRandomSeq "Cex RandomSeq" CxRq TRUE MIDI_OUT
    SOURCES randomseq/Processor.cpp randomseq/Editor.cpp
    CLAP_FEATURES note-effect instrument VST3_CATEGORIES Instrument Generator)
cex_plugin(CexDrumMap "Cex DrumMap" CxDm TRUE MIDI_OUT
    SOURCES drummap/Processor.cpp drummap/Editor.cpp
    CLAP_FEATURES note-effect instrument drum-machine VST3_CATEGORIES Instrument Drum)
cex_plugin(CexConductor "Cex Conductor" CxCd TRUE MIDI_OUT
    SOURCES conductor/Processor.cpp conductor/Editor.cpp
    CLAP_FEATURES note-effect instrument VST3_CATEGORIES Instrument Generator)
cex_plugin(CexShatter "Cex Shatter" CxSh FALSE MIDI
    SOURCES shatter/Processor.cpp shatter/Editor.cpp
    CLAP_FEATURES audio-effect glitch stereo VST3_CATEGORIES Fx Delay)
