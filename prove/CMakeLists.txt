# Fase 0: due plug-in minimi per capire cosa passa davvero in Live e in Bitwig
function(cex_probe TARGET NAME CODE MIDI)
    juce_add_plugin(${TARGET}
        COMPANY_NAME "Cex" PLUGIN_MANUFACTURER_CODE Cexx PLUGIN_CODE ${CODE}
        BUNDLE_ID "it.cex.${TARGET}" PRODUCT_NAME "${NAME}" FORMATS VST3
        IS_SYNTH ${MIDI} NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT ${MIDI} IS_MIDI_EFFECT FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE)
    target_sources(${TARGET} PRIVATE Probe.cpp)
    target_compile_definitions(${TARGET} PUBLIC PROBE_MIDI=$<BOOL:${MIDI}>
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=$<BOOL:${MIDI}>)   # senza, l'effetto non mostra 2000 parametri MIDI
    target_link_libraries(${TARGET} PRIVATE juce::juce_audio_utils
        PUBLIC juce::juce_recommended_config_flags)
    clap_juce_extensions_plugin(TARGET ${TARGET} CLAP_ID "it.cex.${TARGET}" CLAP_FEATURES ${ARGN})
endfunction()
cex_probe(CexProbeFx   "cex_ProbeFx"   CxPf FALSE audio-effect)
cex_probe(CexProbeMidi "cex_ProbeMidi" CxPm TRUE  note-effect instrument)
