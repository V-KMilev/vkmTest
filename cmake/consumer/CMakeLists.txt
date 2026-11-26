# A project that adds the library as its README says: the targets it requires first, then the library. Each is an empty stand-in, which holds for a library that asks of them only that they exist. The project compiles nothing itself, so each language is the library's to enable, with the compiler the check passes.
cmake_minimum_required(VERSION 3.28)
project(vkm_consumer LANGUAGES NONE)

string(REPLACE "|" ";" VKM_CONSUMER_ADDS "${VKM_CONSUMER_ADDS}")
# Imported, as a namespaced name, such as glm::glm, is one only an imported or alias target may have.
foreach(_target IN LISTS VKM_CONSUMER_ADDS)
    add_library(${_target} INTERFACE IMPORTED)
endforeach()

add_subdirectory(${VKM_LIBRARY_DIR} library)
