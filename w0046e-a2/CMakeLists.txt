#--------------------------------------------------------------------------
# trayracer
#--------------------------------------------------------------------------
PROJECT(trayracer)
CMAKE_MINIMUM_REQUIRED(VERSION 3.2)

if(MSVC)
	SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /std:c++17")
endif(MSVC)
IF(CMAKE_COMPILER_IS_GNUCXX)
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17")
ENDIF()
IF(APPLE)
	SET(CMAKE_CXX_FLAGS "-g -std=c++17 -stdlib=libc++")
ENDIF()

SET(ENV_ROOT ${CMAKE_CURRENT_DIR})

IF(MSVC)
    SET(OPENGL_LIBS opengl32.lib)
ELSE()
    SET(OPENGL_LIBS GL X11 Xxf86vm pthread Xrandr Xi Xinerama Xcursor)
ENDIF()

if (MSVC)
	SET(CMAKE_RUNTIME_OUTPUT_DIRECTORY $<$<CONFIG:Debug>:${CMAKE_SOURCE_DIR}/bin>)
else()
	SET(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
endif()

SET_PROPERTY(DIRECTORY APPEND PROPERTY COMPILE_DEFINITIONS GLEW_STATIC)

ADD_SUBDIRECTORY(exts)

# sources shared by both programs (no window / OpenGL code allowed in here)
SET(common_files
		vec3.h
		color.h
		mat4.h
		object.h
		pbr.h
		ray.h
		raytracer.h
		raytracer.cc
		sphere.h
		random.h
		random.cc
		material.h
		material.cc
		scene.h
		scene.cc
	)

# interactive program
SET(files
		main.cc
		window.h
		window.cc
		${common_files}
	)
SOURCE_GROUP("trayracer" FILES ${files})

ADD_EXECUTABLE(trayracer ${files})
ADD_DEPENDENCIES(trayracer glew glfw)
TARGET_LINK_LIBRARIES(trayracer PUBLIC exts glew glfw ${OPENGL_LIBS})

# command line test: no window, no OpenGL
ADD_EXECUTABLE(test test.cc ${common_files})

# Static analysis build: cmake ... -DENABLE_ANALYSIS=ON (off by default, normal builds are unaffected)
OPTION(ENABLE_ANALYSIS "Build the test target with /W4 and /analyze" OFF)
IF(MSVC AND ENABLE_ANALYSIS)
    TARGET_COMPILE_OPTIONS(test PRIVATE /W4 /analyze /external:anglebrackets /external:W0)
ENDIF()

# Profiling build: cmake ... -DENABLE_PROFILING=ON (off by default)
OPTION(ENABLE_PROFILING "Release build of test with debug symbols for profilers" OFF)
IF(MSVC AND ENABLE_PROFILING)
    TARGET_COMPILE_OPTIONS(test PRIVATE /Zi)
    TARGET_LINK_OPTIONS(test PRIVATE /DEBUG /OPT:REF /OPT:ICF)
ENDIF()
