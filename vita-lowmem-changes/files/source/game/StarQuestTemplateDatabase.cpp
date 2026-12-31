#include "StarQuestTemplateDatabase.hpp"
#include "StarRoot.hpp"
#include "StarAssets.hpp"
#include "StarRoot.hpp"
#include "StarJson.hpp"
#include "StarJsonExtra.hpp"

namespace Star {

QuestTemplate::QuestTemplate(Json const& config) {
  this->config = config;
  templateId = config.getString("id");
  title = config.getString("title", "");
  text = config.getString("text", "");
  completionText = config.getString("completionText", "");
  failureText = config.getString("failureText", "");

  parameterTypes = {};
  parameterExamples = {};
  for (auto entry : config.getObject("parameters", JsonObject{})) {
    parameterTypes[entry.first] = entry.second.getString("type");
    if (entry.second.contains("example"))
      parameterExamples[entry.first] = entry.second.get("example");
  }

  moneyRange = jsonToVec2U(config.get("moneyRange", JsonArray{0, 0}));
  for (auto options : config.getArray("rewards", {})) {
    List<ItemDescriptor> rewardOption;
    for (auto entry : options.iterateArray()) {
      rewardOption.append(ItemDescriptor(entry));
    }
    rewards.append(rewardOption);
  }
  rewardParameters = config.getArray("rewardParameters", {}).transformed(mem_fn(&Json::toString));
  completionCinema = config.optString("completionCinema");
  canBeAbandoned = config.getBool("canBeAbandoned", true);
  ephemeral = config.getBool("ephemeral", false);
  showInLog = config.getBool("showInLog", true);
  showAcceptDialog = config.getBool("showAcceptDialog", true);
  showCompleteDialog = config.getBool("showCompleteDialog", true);
  showFailDialog = config.getBool("showFailDialog", true);
  mainQuest = config.getBool("mainQuest", false);
  hideCrossServer = config.getBool("hideCrossServer", false);
  questGiverIndicator = config.getString("questGiverIndicator", "questgiver");
  questReceiverIndicator = config.getString("questReceiverIndicator", "questreceiver");
  prerequisiteQuests = jsonToStringList(config.get("prerequisites", JsonArray{}));
  requiredShipLevel = config.optUInt("requiredShipLevel");
  requiredItems = config.getArray("requiredItems", {}).transformed([](Json item) { return ItemDescriptor(item); });

  updateDelta = config.getUInt("updateDelta", 10);
  script = config.optString("script");
  scriptConfig = config.getObject("scriptConfig", JsonObject{});

  if (auto guiConfigs = config.opt("guiConfigs")) {
    newQuestGuiConfig = guiConfigs->optString("newQuest");
    questCompleteGuiConfig = guiConfigs->optString("questComplete");
    questFailedGuiConfig = guiConfigs->optString("questFailed");
  }
}

QuestTemplateDatabase::QuestTemplateDatabase() {
  auto assets = Root::singleton().assets();
  auto& files = assets->scanExtension("questtemplate");
  assets->queueScanJsons(files);
  for (auto& qt : files) {
    String templateId = assets->scanJson(qt).getString("id");
    if (!m_paths.insert(templateId, qt).second)
      throw StarException(strf("Duplicate quest template '{}'", templateId));
  }
}

void QuestTemplateDatabase::cleanup() {
  MutexLocker locker(m_cacheMutex);
  m_templateCache.cleanup([](String const&, QuestTemplatePtr const& questTemplate) {
      return !questTemplate.unique();
    });
}

List<String> QuestTemplateDatabase::allQuestTemplateIds() const {
  return m_paths.keys();
}

QuestTemplatePtr QuestTemplateDatabase::questTemplate(String const& templateId) const {
  auto path = m_paths.ptr(templateId);
  if (!path) {
    Logger::error("No quest template found for id '{}'", templateId);
    return {};
  }

  MutexLocker locker(m_cacheMutex);
  if (auto questTemplate = m_templateCache.ptr(templateId))
    return *questTemplate;

  QuestTemplatePtr questTemplate;
  try {
    questTemplate = make_shared<QuestTemplate>(Root::singleton().assets()->json(*path));
  } catch (std::exception const& e) {
    Logger::error("Could not load quest template '{}' from '{}': {}", templateId, *path, outputException(e, false));
    return {};
  }
  m_templateCache.set(templateId, questTemplate);
  return questTemplate;
}

}
