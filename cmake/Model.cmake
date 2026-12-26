set(TRM_MODEL FULL CACHE STRING "Generated TR-181 data set")
set(models FULL GPON ROUTER WIFI MINIMAL)
set(counts 3832 447 503 344 78)
set_property(CACHE TRM_MODEL PROPERTY STRINGS ${models})
list(FIND models "${TRM_MODEL}" idx)
if(idx LESS 0)
  message(FATAL_ERROR "Unknown TRM_MODEL")
endif()
list(GET counts ${idx} expected_count)
set(model_source src/model_generated.c)
if(NOT TRM_MODEL STREQUAL FULL)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(gen "${CMAKE_CURRENT_BINARY_DIR}/generated/${TRM_MODEL}")
  file(MAKE_DIRECTORY "${gen}/libtrModern")
  set(model_source "${gen}/model_generated.c")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    tools/gen_model.py tools/model-profiles.txt model/tr-181-2-14-1-common.xml
    tools/templates/model.c.in tools/templates/model.h.in tools/templates/model.hpp.in)
  execute_process(COMMAND "${Python3_EXECUTABLE}" tools/gen_model.py model/tr-181-2-14-1-common.xml
    "${gen}/libtrModern/model_generated.h" "${model_source}" "${gen}/libtrModern/model_generated.hpp"
    "${TRM_MODEL}" WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" COMMAND_ERROR_IS_FATAL ANY)
  include_directories(BEFORE "${gen}")
endif()
