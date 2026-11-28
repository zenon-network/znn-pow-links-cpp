#pragma once

#if defined(_WIN32)
#define POW_LINKS_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
#define POW_LINKS_EXPORT __attribute__((visibility("default")))
#else
#define POW_LINKS_EXPORT
#endif

extern "C" {
POW_LINKS_EXPORT char* generatePoW(char* data, char* difficulty);
POW_LINKS_EXPORT char* benchmark(char* difficulty);
}
