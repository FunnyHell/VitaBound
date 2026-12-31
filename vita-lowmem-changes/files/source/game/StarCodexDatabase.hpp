#pragma once

#include "StarJson.hpp"
#include "StarCodex.hpp"
#include "StarThread.hpp"
#include "StarTtlCache.hpp"

namespace Star {

STAR_EXCEPTION(CodexDatabaseException, StarException);

STAR_CLASS(CodexDatabase);

class CodexDatabase {
public:
  CodexDatabase();

  // Drops parsed codexes that nothing uses any more.
  void cleanup();

  // Parses every codex, meant for one-off scans (the item database at
  // startup); the result is not cached.
  StringMap<CodexConstPtr> codexes() const;
  CodexConstPtr codex(String const& codexId) const;

private:
  static CodexConstPtr readCodex(Json codexJson, String const& path);

  // Codex id -> .codex asset path. Codex texts are parsed on request and
  // cached while in use instead of all being kept in memory.
  StringMap<String> m_paths;
  mutable Mutex m_cacheMutex;
  mutable HashTtlCache<String, CodexConstPtr> m_codexCache;
};

}
