#include "StarCodexDatabase.hpp"
#include "StarJsonExtra.hpp"
#include "StarRoot.hpp"
#include "StarAssets.hpp"

namespace Star {

CodexDatabase::CodexDatabase() {
  auto assets = Root::singleton().assets();
  auto& files = assets->scanExtension("codex");
  assets->queueScanJsons(files);
  for (auto& file : files) {
    try {
      String id = assets->scanJson(file).getString("id");

      if (m_paths.contains(id))
        throw CodexDatabaseException::format("Duplicate codex named '{}', config file '{}'", id, file);

      m_paths[id] = file;
    } catch (std::exception const& e) {
      throw CodexDatabaseException(strf("Error reading codex config {}", file), e);
    }
  }
}

void CodexDatabase::cleanup() {
  MutexLocker locker(m_cacheMutex);
  m_codexCache.cleanup([](String const&, CodexConstPtr const& codex) {
      return !codex.unique();
    });
}

StringMap<CodexConstPtr> CodexDatabase::codexes() const {
  auto assets = Root::singleton().assets();
  StringMap<CodexConstPtr> codexes;
  for (auto const& pair : m_paths) {
    try {
      codexes[pair.first] = readCodex(assets->scanJson(pair.second), pair.second);
    } catch (std::exception const& e) {
      Logger::error("Error reading codex config {}: {}", pair.second, outputException(e, false));
    }
  }
  return codexes;
}

CodexConstPtr CodexDatabase::codex(String const& codexId) const {
  auto path = m_paths.ptr(codexId);
  if (!path)
    return {};

  MutexLocker locker(m_cacheMutex);
  if (auto codex = m_codexCache.ptr(codexId))
    return *codex;

  CodexConstPtr codex;
  try {
    codex = readCodex(Root::singleton().assets()->json(*path), *path);
  } catch (std::exception const& e) {
    Logger::error("Error reading codex config {}: {}", *path, outputException(e, false));
    return {};
  }
  m_codexCache.set(codexId, codex);
  return codex;
}

CodexConstPtr CodexDatabase::readCodex(Json codexJson, String const& path) {
  auto codexConfig = Root::singleton().assets()->json("/codex.config");
  codexJson = codexJson.set("icon",
      AssetPath::relativeTo(AssetPath::directory(path), codexJson.getString("icon", codexConfig.getString("defaultIcon"))));
  return make_shared<Codex>(codexJson, path);
}

}
