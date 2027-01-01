#pragma once

#ifndef NOMINMAX
    #define NOMINMAX  // prevent windows redefining min/max
#endif

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif

#ifdef _WIN32
// clang-format off
    #include <winsock2.h>
    #include <Windows.h>
// clang-format on
#endif
