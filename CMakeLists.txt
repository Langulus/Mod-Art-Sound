cmake_minimum_required(VERSION 3.30)
project(LangulusModArtSound VERSION 1.0.0)

fetch_external_module(dr_libs
   GIT_REPOSITORY https://github.com/mackron/dr_libs.git
   GIT_TAG dfbebc36e7a17a0f9511798c1bd77d96f0e74413
   SOURCE_SUBDIR headers-only)

set(BUILD_SHARED_LIBS OFF)
set(BUILD_TESTING OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.13)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
fetch_external_module(ogg
   GIT_REPOSITORY https://github.com/xiph/ogg.git
   GIT_TAG be05b13e98b048f0b5a0f5fa8ce514d56db5f822 # v1.3.6
   OVERRIDE_FIND_PACKAGE)
fetch_external_module(vorbis
   GIT_REPOSITORY https://github.com/xiph/vorbis.git
   GIT_TAG 0657aee69dec8508a0011f47f3b69d7538e9d262) # v1.3.7

add_langulus_mod(LangulusModArtSound source/SoundLibrary.cpp source/Sound.cpp source/Decoder.cpp)
target_include_directories(LangulusModArtSound SYSTEM PRIVATE "${dr_libs_SOURCE_DIR}")
target_link_libraries(LangulusModArtSound PRIVATE vorbisfile)

if(LANGULUS_OPTION_TESTING)
   add_subdirectory(test)
endif()
