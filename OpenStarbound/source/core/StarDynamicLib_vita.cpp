#include "StarDynamicLib.hpp"

// PS Vita does not support dynamic library loading; stub out the platform
// API so that code referencing it links but does nothing.

namespace Star {

String DynamicLib::libraryExtension() {
  return ".skprx";
}

DynamicLibUPtr DynamicLib::loadLibrary(String const& libraryName) {
  _unused(libraryName);
  return {};
}

DynamicLibUPtr DynamicLib::currentExecutable() {
  return {};
}

}
