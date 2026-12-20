set(RX_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/Vendor/RandomizerX")
# Excitations de MODULAR (sons de synthese ANKS, sans source externe)
file(GLOB RR_EXCITATIONS "${RX_ROOT}/External/modular/Excitations/*.wav")
juce_add_binary_data(ANKSFactory NAMESPACE ANKSFactory HEADER_NAME FactoryBinary.h SOURCES ${RR_EXCITATIONS})

# Moteurs des autres instruments ANKS Labs (voir ${RX_ROOT}/External/SOURCES.md)
set(RR_MS1_SOURCES
    ${RX_ROOT}/External/ms1/PluginProcessor.cpp ${RX_ROOT}/External/ms1/PluginEditor.cpp ${RX_ROOT}/External/ms1/MS0Editor.cpp
    ${RX_ROOT}/External/ms1/FactoryBank.cpp ${RX_ROOT}/External/ms1/FxRack.cpp ${RX_ROOT}/External/ms1/WavetableData.cpp ${RX_ROOT}/External/ms1/TableLab.cpp)
set(RR_RMC7_SOURCES
    ${RX_ROOT}/External/rmc7/Core/Params.cpp ${RX_ROOT}/External/rmc7/Core/Project.cpp ${RX_ROOT}/External/rmc7/Core/Presets.cpp
    ${RX_ROOT}/External/rmc7/Engine/ToneEngine.cpp ${RX_ROOT}/External/rmc7/Engine/DrumEngine.cpp ${RX_ROOT}/External/rmc7/Engine/Mfx.cpp ${RX_ROOT}/External/rmc7/Engine/Scatter.cpp)
set(RR_MODULAR_SOURCES ${RX_ROOT}/External/modular/src/FactorySources.cpp)
# Plaits (Mutable Instruments, MIT) : compilé en mode « TEST » (sans le matériel STM32)
set(RR_PLAITS_SOURCES
    ${RX_ROOT}/External/plaits/plaits/dsp/chords/chord_bank.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/additive_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/bass_drum_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/chord_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/fm_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/grain_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/hi_hat_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/modal_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/noise_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/particle_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/snare_drum_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/speech_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/string_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/swarm_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/virtual_analog_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/waveshaping_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine/wavetable_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine2/chiptune_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine2/phase_distortion_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine2/six_op_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine2/string_machine_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine2/virtual_analog_vcf_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/engine2/wave_terrain_engine.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/fm/algorithms.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/fm/dx_units.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/physical_modelling/modal_voice.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/physical_modelling/resonator.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/physical_modelling/string.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/physical_modelling/string_voice.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/speech/lpc_speech_synth.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/speech/lpc_speech_synth_controller.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/speech/lpc_speech_synth_phonemes.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/speech/lpc_speech_synth_words.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/speech/naive_speech_synth.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/speech/sam_speech_synth.cc
    ${RX_ROOT}/External/plaits/plaits/dsp/voice.cc
    ${RX_ROOT}/External/plaits/plaits/resources.cc
    ${RX_ROOT}/External/plaits/stmlib/dsp/units.cc
    ${RX_ROOT}/External/plaits/stmlib/dsp/atan.cc
    ${RX_ROOT}/External/plaits/stmlib/utils/random.cc)
set_source_files_properties(${RR_PLAITS_SOURCES} ${RX_ROOT}/Source/Engines/PlaitsModule.cpp PROPERTIES
    COMPILE_DEFINITIONS "TEST=1"
    INCLUDE_DIRECTORIES "${RX_ROOT}/External/plaits")
set_source_files_properties(${RR_MS1_SOURCES} PROPERTIES COMPILE_DEFINITIONS "MS1_VERSION_TEXT=\"MS1 (RANDOMIZER)\";createPluginFilter=ms1_createPluginFilter")


target_sources(MOOGER PRIVATE
    ${RX_ROOT}/Source/Engines/Engines.cpp ${RX_ROOT}/Source/Engines/SurgeModules.cpp
    ${RX_ROOT}/Source/Engines/ModularModules.cpp ${RX_ROOT}/Source/Engines/PlaitsModule.cpp
    ${RR_PLAITS_SOURCES} ${RR_MS1_SOURCES} ${RR_RMC7_SOURCES} ${RR_MODULAR_SOURCES})
if(NOT MSVC)
    set_source_files_properties(${RX_ROOT}/Source/Engines/SurgeModules.cpp PROPERTIES COMPILE_OPTIONS "-msse4.1")
endif()
target_include_directories(MOOGER PRIVATE ${RX_ROOT}/External/rmc7 ${RX_ROOT}/External/surge/include)
target_compile_definitions(MOOGER PUBLIC FMT_HEADER_ONLY=1 SIMDE_UNAVAILABLE=1 _USE_MATH_DEFINES=1 ANKS_MAX_VOICES=4)
target_link_libraries(MOOGER PRIVATE ANKSFactory juce::juce_dsp juce::juce_audio_formats)

# The historical MOOGER engine and MODULAR both used namespace anks.
# Isolate imported MODULAR symbols to avoid incompatible Engine definitions (ODR).
set_property(SOURCE ${RX_ROOT}/Source/Engines/Engines.cpp ${RX_ROOT}/Source/Engines/ModularModules.cpp
    ${RR_MODULAR_SOURCES} APPEND PROPERTY COMPILE_DEFINITIONS anks=rxmod)
