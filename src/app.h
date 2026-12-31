#pragma once
#include "render.h"
#include "enginesim.h"
#include <map>
struct Shot { Camera c; Look l; float aspect; const char* what; };
std::map<std::string, Shot> shots(); std::string rootDir();
void setView(View& v, const std::string& mode); // full, glass, cut, apart, inner, bare
