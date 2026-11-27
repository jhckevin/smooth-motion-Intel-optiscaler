#pragma once
#include <windows.h>
#include <string>
inline bool preparationStopFile1033a(const char*directory){if(!directory||!*directory)return false;std::string stop=std::string(directory)+"\\STOP";return GetFileAttributesA(stop.c_str())!=INVALID_FILE_ATTRIBUTES;}
