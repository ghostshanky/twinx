cmake_minimum_required(VERSION 3.15)
project(TwinxPC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Prefer a system OpenSSL installation when available
if(EXISTS "C:/Program Files/OpenSSL-Win64")
    set(OPENSSL_ROOT_DIR "C:/Program Files/OpenSSL-Win64")
endif()
set(OPENSSL_USE_STATIC_LIBS ON)
find_package(OpenSSL REQUIRED)

include_directories(${CMAKE_SOURCE_DIR})

# Collect core sources
set(CORE_SRC
    core/SessionManager.cpp
    core/crypto/Crypto.cpp
    core/network/SecureChannel.cpp
    core/network/TcpServer.cpp
    core/network/UdpDiscovery.cpp
)

set(PC_SRC
    service/ServiceMain.cpp
    service/ServiceInstaller.cpp
    ipc/NamedPipeServer.cpp
    screen/DxgiCapture.cpp
    stream/Encoder.cpp
    stream/StreamSender.cpp
    stream/FrameCapturer.cpp
    input/InputInjector.cpp
    system/CommandExec.cpp
)

# Add only files that actually exist to avoid configure errors
foreach(f ${CORE_SRC})
    if(EXISTS "${CMAKE_SOURCE_DIR}/${f}")
        list(APPEND _core_sources "${f}")
    endif()
endforeach()

foreach(f ${PC_SRC})
    if(EXISTS "${CMAKE_SOURCE_DIR}/${f}")
        list(APPEND _pc_sources "${f}")
    endif()
endforeach()

add_library(twinx_core STATIC ${_core_sources})

add_executable(TwinxService ${_pc_sources})
target_link_libraries(TwinxService PRIVATE twinx_core)

if (WIN32)
    # Core system libs required for capture/encoding and networking
    target_link_libraries(twinx_core PRIVATE ws2_32 d3d11 dxgi mfplat mfreadwrite Mfuuid Ole32 Crypt32)
    target_link_libraries(TwinxService PRIVATE ws2_32 Ole32 wmcodecdspuuid)
    target_compile_definitions(TwinxService PRIVATE WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
endif()

if (OpenSSL_FOUND)
    target_include_directories(twinx_core PRIVATE ${OPENSSL_INCLUDE_DIR})
    target_link_libraries(twinx_core PRIVATE OpenSSL::SSL OpenSSL::Crypto)
else()
    message(WARNING "OpenSSL not found: Crypto features may be unavailable. Please install OpenSSL and re-run CMake.")
endif()

