# Portable core: no JUCE, no OS dependencies (reusable for AU / AUv3 / other hosts).
add_library(rmod_core STATIC
  mod/modulators.cpp
  out/midi_out.h)
target_include_directories(rmod_core PUBLIC ${CMAKE_CURRENT_LIST_DIR})
target_compile_features(rmod_core PUBLIC cxx_std_17)
set_target_properties(rmod_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
