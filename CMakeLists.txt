cmake_minimum_required(VERSION 3.16)
project(JetAnalysis
        VERSION 1.0
        LANGUAGES C CXX)

set(libname JetAnalysis)

# Default build type; cmake -DCMAKE_BUILD_TYPE=Debug (or Release) still chooses another
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
        set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

option(JETANA_ASM_DUMP "Write objdump -M intel listings of the executables (<exe>.asm) after each link" OFF)

message(STATUS "Looking for CERN ROOT")
list(APPEND CMAKE_PREFIX_PATH $ENV{ROOTSYS})
find_package(ROOT CONFIG REQUIRED)
message(STATUS "ROOT ${ROOT_VERSION} found at ${ROOT_BINDIR}")

# ROOT's CMake macros (ROOT_GENERATE_DICTIONARY), include path, compiler flags and definitions, and the C++ standard
# ROOT was built with (CMAKE_CXX_STANDARD; ROOT's headers need it)
include(${ROOT_USE_FILE})
if(NOT CMAKE_CXX_STANDARD)
        set(CMAKE_CXX_STANDARD 17)
endif()
if(CMAKE_CXX_STANDARD LESS 17)
        message(FATAL_ERROR "JetAnalysis needs C++17 or newer; ROOT was built with C++${CMAKE_CXX_STANDARD}")
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")

# Warnings for our own code (library, dictionary and executables)
set(JETANA_WARNINGS -Wall -Wextra)

# Directories where to search for include files (also used by the dictionary generation)
include_directories(
        ${CMAKE_CURRENT_SOURCE_DIR}/interface
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# List all headers to be used to generate dictionary and added to the library
set(HEADERS
        interface/DiJetAnalysis.h
        interface/Event.h
        interface/Track.h
        interface/GenTrack.h
        interface/RecoJet.h
        interface/GenJet.h
        interface/BaseAnalysis.h
        interface/BaseReader.h
        interface/BaseHistoManager.h
        interface/BaseJet.h
        interface/BaseTrack.h
        interface/HistoManagerDiJet.h
        interface/Collections.h
        interface/ForestReader.h
        interface/JetCorrector.h
        interface/JetUncertainty.h
        interface/EventCut.h
        interface/JetCut.h
        interface/TrackCut.h
        interface/Manager.h
        interface/TrackingEfficiency.h
        PbPb_TrackingEfficiencies/trackingEfficiency2018PbPb.h
)

# List source files
set(SRC
        src/DiJetAnalysis.cc
        src/Event.cc
        src/GenTrack.cc
        src/RecoJet.cc
        src/GenJet.cc
        src/BaseReader.cc
        src/HistoManagerDiJet.cc
        src/ForestReader.cc
        src/Centrality.cc
        src/JetCalibration.cc
        src/JetId.cc
        src/ForestChain.cc
        src/ForestConfig.cc
        src/ForestTrees.cc
        src/JetCorrector.cc
        src/JetUncertainty.cc
        src/EventCut.cc
        src/JetCut.cc
        src/TrackCut.cc
        src/Manager.cc
        src/TrackingEfficiency.cc
)

# Generate ROOT dictionaries
root_generate_dictionary(G__${libname}
                         ${HEADERS}
                         LINKDEF interface/LinkDef.h
)

# Generate rootmap
root_generate_rootmap(${libname} LINKDEF interface/LinkDef.h)

# Shared library with the generated dictionary
add_library(${libname} SHARED ${SRC} G__${libname}.cxx)
target_link_libraries(${libname} PUBLIC ${ROOT_LIBRARIES})
target_compile_options(${libname} PRIVATE ${JETANA_WARNINGS})

# Executables (to call from the command line)
set(EXECUTABLES pPbDijetAna PbPbDijetAna ppDijetAna OODijetAna)
foreach(exe IN LISTS EXECUTABLES)
        add_executable(${exe} src/${exe}.cxx)
        target_link_libraries(${exe} PRIVATE ${libname})
        target_compile_options(${exe} PRIVATE ${JETANA_WARNINGS})
        if(JETANA_ASM_DUMP)
                add_custom_command(
                        TARGET ${exe}
                        POST_BUILD
                        COMMAND objdump -d -M intel $<TARGET_FILE:${exe}> > ${exe}.asm
                        COMMENT "Dumping machine code for ${exe} into ${exe}.asm"
                )
        endif()
endforeach()
