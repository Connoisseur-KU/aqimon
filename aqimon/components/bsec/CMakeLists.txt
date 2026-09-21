# Pick the exact tuning variant that matches your hardware / use case.
# Folder naming: bme688_iaq_<heater_voltage>_<sample_period>_<calib_retention>
#   <heater_voltage>   : 18v  (1.8V heater supply)  or 33v (3.3V heater supply)
#   <sample_period>    : 3s   (continuous, higher power) or 300s (low power)
#   <calib_retention>  : 4d   or 28d - how long BSEC's saved calibration state
#                         (bsec_state) stays valid if you persist/restore it
#                         across power cycles.
#
# Override from the top-level CMakeLists.txt or on the command line with:
#   idf.py -DBSEC_CONFIG_VARIANT=bme688_iaq_18v_300s_28d build
if(NOT DEFINED BSEC_CONFIG_VARIANT)
    set(BSEC_CONFIG_VARIANT "bme688_iaq_33v_3s_4d")
endif()

set(BSEC_CONFIG_DIR "config/bme688/${BSEC_CONFIG_VARIANT}")

# NOTE: deliberately no EXISTS/FATAL_ERROR check here. ESP-IDF-style builds
# evaluate this file twice - an early pass (just to collect REQUIRES, before
# -D cache overrides are reliably loaded) and the real build pass. A manual
# EXISTS check here would fail against the fallback default during that early
# pass even when the real (cache-resolved) variant is correct. If the variant
# name really is wrong, idf_component_register's SRCS below will fail with a
# clear "no such file" error during the real pass instead.

idf_component_register(
    SRCS "${BSEC_CONFIG_DIR}/bsec_iaq.c"
    INCLUDE_DIRS "include" "${BSEC_CONFIG_DIR}"
    LDFRAGMENTS "linker.lf"
)

# libalgobsec.a is a prebuilt (closed-source) static library - import it as
# an IMPORTED target rather than listing it in SRCS.
add_library(algobsec STATIC IMPORTED GLOBAL)
set_target_properties(algobsec PROPERTIES
    IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/lib/libalgobsec.a"
)

target_link_libraries(${COMPONENT_LIB} PUBLIC algobsec)

# Workaround for a known ESP8266_RTOS_SDK bug (espressif/ESP8266_RTOS_SDK#1083):
# the pthread component force-links the symbol "pthread_include_pthread_cond_impl"
# to pull pthread_cond_var.c (pthread_cond_init/broadcast/wait) into the link,
# but that file actually exports "pthread_include_pthread_cond_var_impl" - a typo
# in the SDK. The mismatch stays invisible until something in the final link
# needs C++ static-initialization guards (__cxa_guard_acquire from libstdc++'s
# guard.o), which is exactly what libalgobsec.a triggers (it's a closed-source
# library that appears to be internally built as C++). Forcing the correctly
# named symbol here pulls the real implementation in without needing to patch
# the SDK itself.
target_link_libraries(${COMPONENT_LIB} INTERFACE "-u pthread_include_pthread_cond_var_impl")