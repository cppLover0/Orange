#pragma once

#include <misc/debug/logging.hpp>
#define assert(cond, msg, ...) if(!(cond)) { log("Failed assert at %s:%s:%d \"" msg "\"\n" , __FILE__ ,__FUNCTION__, __LINE__ , ##__VA_ARGS__); }