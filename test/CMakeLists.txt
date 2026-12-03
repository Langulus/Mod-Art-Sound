add_langulus_test(LangulusModArtSoundTest
   SOURCES TestSound.cpp
   LIBRARIES Langulus
   DEPENDENCIES LangulusModArtSound LangulusModFileSystem)

add_custom_target(LangulusSoundTestData
   COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/data/assets/sounds"
   COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CMAKE_CURRENT_SOURCE_DIR}/pulse.wav" "${CMAKE_CURRENT_SOURCE_DIR}/tone.ogg"
      "${CMAKE_CURRENT_SOURCE_DIR}/invalid.ogg"
      "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/data/assets/sounds"
   VERBATIM)
add_dependencies(LangulusModArtSoundTest LangulusSoundTestData)
