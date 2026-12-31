#include "StarStagehandDatabase.hpp"
#include "StarStagehand.hpp"
#include "StarJsonExtra.hpp"
#include "StarRoot.hpp"
#include "StarAssets.hpp"

namespace Star {

StagehandDatabase::StagehandDatabase() {
  auto assets = Root::singleton().assets();
  auto& files = assets->scanExtension("stagehand");
  assets->queueScanJsons(files);
  for (auto& file : files) {
    try {
      auto config = assets->scanJson(file);

      String typeName = config.getString("type");

      if (m_stagehandPaths.contains(typeName))
        throw StagehandDatabaseException(strf("Repeat stagehand type name '{}'", typeName));

      m_stagehandPaths[typeName] = file;

    } catch (StarException const& e) {
      throw StagehandDatabaseException(strf("Error loading stagehand type '{}'", file), e);
    }
  }
}

StagehandPtr StagehandDatabase::createStagehand(String const& stagehandType, Json const& extraConfig) const {
  auto path = m_stagehandPaths.ptr(stagehandType);
  if (!path)
    throw StagehandDatabaseException(strf("No such stagehand type '{}'", stagehandType));
  auto finalConfig = jsonMerge(Root::singleton().assets()->json(*path), extraConfig);
  return make_shared<Stagehand>(finalConfig);
}

}
