# Sets up the pyenergyplus Python package, which is the EnergyPlus Python API wrapper, in the build tree, next to E+
# The caller supplies PYAPI_MODULES, REPO_ROOT, EPLUS_EXE_DIR and the engine and API versions.

message("PYTHON: Setting up API, creating pyenergyplus package at ${EPLUS_EXE_DIR}/pyenergyplus")

set(API_TARGET_DIR "${EPLUS_EXE_DIR}/pyenergyplus")
if(NOT EXISTS "${API_TARGET_DIR}")
  file(MAKE_DIRECTORY "${API_TARGET_DIR}")
endif()
set(API_SOURCE_DIR "${REPO_ROOT}/src/EnergyPlus/api")
foreach(module IN LISTS PYAPI_MODULES)
  if(module STREQUAL "api.py" OR module STREQUAL "func.py")
    configure_file("${API_SOURCE_DIR}/${module}" "${API_TARGET_DIR}/${module}")
  else()
    configure_file("${API_SOURCE_DIR}/${module}" "${API_TARGET_DIR}/${module}" COPYONLY)
  endif()
endforeach()
