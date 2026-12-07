#pragma once

#include "gba_types.h"
#include "recomp_abi.h"

#include <string>

namespace gba {

// Loads the appended AOT native x86_64 code + embedded ROM bundle from the current executable.
// Returns true if loaded successfully.
bool LoadEmbeddedAotBundle();

// Loads a standalone AOT bundle file (.aot) produced by the built-in static recompiler.
bool LoadAotBundleFromFile(const std::string& bundlePath);

void UnloadEmbeddedAotBundle();

const RuntimeHelpers* GetRuntimeHelpers();

} // namespace gba
