#pragma once

#include "StarThread.hpp"
#include "StarStatusTypes.hpp"

namespace Star {

STAR_EXCEPTION(StatusEffectDatabaseException, StarException);

STAR_CLASS(StatusEffectDatabase);

// Named, unique, unstackable scripted effects.
struct UniqueStatusEffectConfig {
  String name;
  Maybe<String> blockingStat;
  Json effectConfig;
  float defaultDuration;
  StringList scripts;
  unsigned scriptDelta;
  Maybe<String> animationConfig;

  String label;
  String description;
  Maybe<String> icon;
  
  bool includeBack;

  JsonObject toJson();
};

class StatusEffectDatabase {
public:
  StatusEffectDatabase();

  bool isUniqueEffect(UniqueStatusEffect const& effect) const;

  UniqueStatusEffectConfig uniqueEffectConfig(UniqueStatusEffect const& effect) const;

private:
  UniqueStatusEffectConfig parseUniqueEffect(Json const& config, String const& path) const;

  // Effect name -> .statuseffect asset path. Configs are parsed from the
  // (TTL cached) asset JSON on request instead of all being kept in memory.
  HashMap<UniqueStatusEffect, String> m_uniqueEffectPaths;
};

}
