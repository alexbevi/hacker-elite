include(FetchContent)

# Official Release 3e archive. Build integer-only extended arithmetic, without
# compiler intrinsics or assumptions about the host's long double format.
FetchContent_Declare(softfloat_source
    URL https://www.jhauser.us/arithmetic/SoftFloat-3e.zip
    URL_HASH SHA256=21130ce885d35c1fe73fc1e1bf2244178167e05c6747cad5f450cc991714c746
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(softfloat_source)
if(NOT EXISTS "${softfloat_source_SOURCE_DIR}/source/extF80_add.c")
    message(FATAL_ERROR "Pinned SoftFloat source is unavailable; configure with FETCHCONTENT_FULLY_DISCONNECTED=OFF to fetch it")
endif()

set(softfloat_platform_directory "${CMAKE_CURRENT_BINARY_DIR}/generated/softfloat")
set(HE_SOFTFLOAT_LITTLE_ENDIAN OFF)
if(CMAKE_C_BYTE_ORDER STREQUAL "LITTLE_ENDIAN")
    set(HE_SOFTFLOAT_LITTLE_ENDIAN ON)
elseif(NOT CMAKE_C_BYTE_ORDER STREQUAL "BIG_ENDIAN")
    message(FATAL_ERROR "SoftFloat requires a known target byte order")
endif()
configure_file("${CMAKE_CURRENT_LIST_DIR}/softfloat/platform.h.in"
    "${softfloat_platform_directory}/platform.h" @ONLY)
set(softfloat_files
    f64_to_extF80 i32_to_extF80 extF80_to_f32 extF80_to_f64 extF80_to_i32_r_minMag
    extF80_add extF80_sub extF80_mul extF80_div extF80_eq extF80_lt
    s_addMagsExtF80 s_subMagsExtF80 s_normSubnormalExtF80Sig s_normSubnormalF64Sig
    s_roundPackToExtF80 s_normRoundPackToExtF80 s_roundPackToF32 s_roundPackToF64
    s_shortShiftRightJam64 s_shortShiftRightJam64Extra s_shiftRightJam32 s_shiftRightJam64 s_shiftRightJam64Extra
    s_shiftRightJam128 s_shortShiftRightJam128 s_shortShiftLeft128
    s_countLeadingZeros8 s_countLeadingZeros16 s_countLeadingZeros32 s_countLeadingZeros64
    s_add128 s_sub128 s_le128 s_lt128 s_mul64To128 s_mul64ByShifted32To128
    s_approxRecip32_1 s_approxRecip_1Ks softfloat_state)
set(softfloat_sources)
foreach(file IN LISTS softfloat_files)
    list(APPEND softfloat_sources "${softfloat_source_SOURCE_DIR}/source/${file}.c")
endforeach()
foreach(file IN ITEMS softfloat_raiseFlags s_f64UIToCommonNaN s_commonNaNToF32UI s_commonNaNToF64UI
        s_extF80UIToCommonNaN s_commonNaNToExtF80UI s_propagateNaNExtF80UI)
    list(APPEND softfloat_sources "${softfloat_source_SOURCE_DIR}/source/8086/${file}.c")
endforeach()
add_library(he-softfloat STATIC ${softfloat_sources})
target_include_directories(he-softfloat SYSTEM PUBLIC
    "${softfloat_platform_directory}" "${softfloat_source_SOURCE_DIR}/source/include")
target_include_directories(he-softfloat SYSTEM PRIVATE "${softfloat_source_SOURCE_DIR}/source/8086")
set_target_properties(he-softfloat PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
