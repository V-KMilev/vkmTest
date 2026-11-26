# A project that adds the library as its README says, with empty stand-ins for the targets that it requires. It enables no language, so the library enables its own.
cmake_minimum_required(VERSION 3.28)
project(vkm_consumer LANGUAGES NONE)

string(REPLACE "|" ";" VKM_CONSUMER_ADDS "${VKM_CONSUMER_ADDS}")
# Imported, because only an imported or alias target may have a namespaced name, such as glm::glm.
foreach(_target IN LISTS VKM_CONSUMER_ADDS)
    add_library(${_target} INTERFACE IMPORTED)
endforeach()

add_subdirectory(${VKM_LIBRARY_DIR} library)
