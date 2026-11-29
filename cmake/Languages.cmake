find_package(Python3 REQUIRED COMPONENTS Interpreter)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/lang/locales.json")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/lang/locales.json" locales)
string(JSON locale_count LENGTH "${locales}")
math(EXPR last_locale "${locale_count} - 1")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/resources")
foreach(i RANGE 0 ${last_locale})
    string(JSON language MEMBER "${locales}" ${i})
    set(resource "${CMAKE_CURRENT_BINARY_DIR}/resources/${language}.rc")
    add_custom_command(OUTPUT "${resource}"
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/cmake/LanguageResources.py"
                "${language}" "${PROJECT_VERSION}" "${resource}"
        DEPENDS cmake/LanguageResources.py src/settings.rc lang/english.json lang/locales.json "${CMAKE_CURRENT_SOURCE_DIR}/lang/${language}.json"
        VERBATIM)
    add_library("slg_${language}" MODULE "${resource}")
    target_include_directories("slg_${language}" PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_options("slg_${language}" PRIVATE /NOENTRY /NODEFAULTLIB)
    set_target_properties("slg_${language}" PROPERTIES LINKER_LANGUAGE CXX PREFIX "" SUFFIX ".slg"
        OUTPUT_NAME "${language}" LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/lang")
    add_dependencies(EverythingSearch "slg_${language}")
    install(TARGETS "slg_${language}" LIBRARY DESTINATION plugins/EverythingSearch/lang)
endforeach()
target_sources(EverythingSearch PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/resources/english.rc")
target_include_directories(EverythingSearch PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
