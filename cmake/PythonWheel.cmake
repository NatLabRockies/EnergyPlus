# Base simulation runtime for the energyplus distribution on PyPI.
set(wheel_runtime_dir "pyenergyplus/_runtime")
install(TARGETS energyplus energyplusapi DESTINATION "${wheel_runtime_dir}" COMPONENT PythonWheel)
install(FILES
  "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Energy+.idd"
  "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Energy+.schema.epJSON"
  DESTINATION "${wheel_runtime_dir}" COMPONENT PythonWheel
)

list(TRANSFORM PYAPI_MODULES PREPEND "$<TARGET_FILE_DIR:energyplusapi>/pyenergyplus/" OUTPUT_VARIABLE wheel_wrappers)
install(FILES ${wheel_wrappers} DESTINATION pyenergyplus COMPONENT PythonWheel)

set(wheel_license_dir "${wheel_runtime_dir}/licenses")
install(FILES
  "${PROJECT_SOURCE_DIR}/LICENSE.txt"
  "${PROJECT_SOURCE_DIR}/doc/readthedocs/sphinx/acknowledgments/acknowledgments.rst"
  "${PROJECT_SOURCE_DIR}/release/WheelThirdPartyNotices.txt"
  DESTINATION "${wheel_license_dir}" COMPONENT PythonWheel
)

# Keep each vendor's path so files named LICENSE retain their attribution.
foreach(notice IN ITEMS
    CLI/LICENSE
    Expat/COPYING
    FMI/Copyright/expat_copying.txt
    FMI/Copyright/fmusdk_QTronic.txt
    FMI/Copyright/legal.html
    FMI/Copyright/minizip.txt
    FMI/Copyright/MODELISAR.txt
    FMI/Copyright/zlip.txt
    ObjexxFCL/ObjexxFCL.License.txt
    ObjexxFCL/ObjexxFCL.License.EnergyPlus.txt
    Windows-CalcEngine/Legal.txt
    btwxt/LICENSE
    btwxt/vendor/courierr/LICENSE.txt
    eigen/COPYING.README
    eigen/COPYING.BSD
    eigen/COPYING.GPL
    eigen/COPYING.LGPL
    eigen/COPYING.MINPACK
    eigen/COPYING.MPL2
    kiva/LICENSE
    kiva/vendor/boost-1.88.0/LICENSE_1_0.txt
    libtk205/LICENSE.txt
    re2/LICENSE
    ssc/LICENSE
    valijson/LICENSE)
  get_filename_component(vendor_dir "${notice}" DIRECTORY)
  install(FILES "${PROJECT_SOURCE_DIR}/third_party/${notice}" DESTINATION "${wheel_license_dir}/${vendor_dir}" COMPONENT PythonWheel)
endforeach()
