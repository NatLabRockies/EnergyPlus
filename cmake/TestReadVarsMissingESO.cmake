configure_file("${IDF_FILE}" "${TEST_DIR}/in.idf" COPYONLY)
file(WRITE "${TEST_DIR}/in.rvi" "missing.eso\nreport.csv\n")

execute_process(
  COMMAND "${ENERGYPLUS_EXE}" -D -r in.idf
  WORKING_DIRECTORY "${TEST_DIR}"
  RESULT_VARIABLE status
  OUTPUT_VARIABLE output
  ERROR_VARIABLE output)

if(NOT output MATCHES "Requested ESO file=missing[.]eso")
  message(FATAL_ERROR "ReadVarsESO did not report the missing input file.\n${output}")
endif()
if(NOT status MATCHES "^[1-9][0-9]*$")
  message(FATAL_ERROR "Expected energyplus -r to exit with a nonzero status for missing.eso, got '${status}'.\n${output}")
endif()
