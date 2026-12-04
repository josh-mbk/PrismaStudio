# --- Bibliothèque cœur : modèle, sources, filtres, audio, sortie ffmpeg, plugins ---
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
  core/*.cpp core/*.h sources/*.cpp sources/*.h filters/*.cpp filters/*.h
  audio/*.cpp audio/*.h output/*.cpp output/*.h plugin/*.cpp plugin/*.h)

add_library(prisma_core SHARED ${CORE_SOURCES})
target_include_directories(prisma_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(prisma_core PUBLIC Qt6::Core Qt6::Gui Qt6::Multimedia Qt6::Network)
target_compile_definitions(prisma_core PRIVATE PRISMA_CORE_LIBRARY)
if(MSVC)
  target_compile_options(prisma_core PUBLIC /utf-8)   # accents corrects dans l'interface
endif()
set_target_properties(prisma_core PROPERTIES INSTALL_RPATH "$ORIGIN")

# --- Application (interface Qt Widgets) ---
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS ui/*.cpp ui/*.h)
add_executable(prisma_studio main.cpp ${APP_SOURCES})
target_link_libraries(prisma_studio PRIVATE prisma_core Qt6::Widgets)
target_compile_definitions(prisma_studio PRIVATE PRISMA_VERSION="${PROJECT_VERSION}")
set_target_properties(prisma_studio PROPERTIES
  OUTPUT_NAME "PrismaStudio" WIN32_EXECUTABLE ON MACOSX_BUNDLE ON
  INSTALL_RPATH "$ORIGIN/../lib")

install(TARGETS prisma_studio prisma_core
  RUNTIME DESTINATION bin LIBRARY DESTINATION lib BUNDLE DESTINATION .)
