#include "sovereignty_log.h"

#include "base/debug/stack_trace.h"
#include "base/json/json_writer.h"
#include "base/logging.h"
#include "base/time/time.h"
#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"

namespace sovereignty {

const char kSovereigntyLog[] = "sovereignty.log";
const char kSovereigntyLogJson[] = "sovereignty.log_json";

namespace {

constexpr size_t kMaxLogEntries = 200;

const char* LogLevelToString(LogLevel level) {
  switch (level) {
    case LogLevel::kInfo:
      return "info";
    case LogLevel::kWarning:
      return "warn";
    case LogLevel::kError:
      return "error";
  }
  return "info";
}

void SyncLogJsonPref(PrefService* prefs, const base::Value::List& log) {
  base::Value list_val(log.Clone());
  std::string json;
  base::JSONWriter::Write(list_val, &json);
  prefs->SetString(kSovereigntyLogJson, json);
}

}  // namespace

void RegisterSovereigntyLogPrefs(PrefRegistrySimple* registry) {
  registry->RegisterListPref(kSovereigntyLog);
  registry->RegisterStringPref(kSovereigntyLogJson, "[]");
}

void SovLog(PrefService* prefs,
            const std::string& source,
            LogLevel level,
            const std::string& message) {
  if (!prefs) return;

  base::Value::Dict entry;
  entry.Set("ts", base::Time::Now().InSecondsFSinceUnixEpoch());
  entry.Set("src", source);
  entry.Set("lvl", LogLevelToString(level));
  entry.Set("msg", message);

  base::Value::List log = prefs->GetList(kSovereigntyLog).Clone();

  while (log.size() >= kMaxLogEntries) {
    log.erase(log.begin());
  }

  log.Append(std::move(entry));
  prefs->SetList(kSovereigntyLog, std::move(log));

  // Keep the JSON string pref in sync for Android Java reads.
  SyncLogJsonPref(prefs, prefs->GetList(kSovereigntyLog));

  switch (level) {
    case LogLevel::kError:
      LOG(ERROR) << "[Sovereignty:" << source << "] " << message;
      break;
    case LogLevel::kWarning:
      LOG(WARNING) << "[Sovereignty:" << source << "] " << message;
      break;
    default:
      VLOG(1) << "[Sovereignty:" << source << "] " << message;
      break;
  }
}

void SovLogInfo(PrefService* prefs,
                const std::string& source,
                const std::string& message) {
  SovLog(prefs, source, LogLevel::kInfo, message);
}

void SovLogWarn(PrefService* prefs,
                const std::string& source,
                const std::string& message) {
  SovLog(prefs, source, LogLevel::kWarning, message);
}

void SovLogError(PrefService* prefs,
                 const std::string& source,
                 const std::string& message) {
  SovLog(prefs, source, LogLevel::kError, message);
}

void SovLogErrorWithStack(PrefService* prefs,
                          const std::string& source,
                          const std::string& message) {
  std::string full_message = message + "\nStack:\n" + base::debug::StackTrace().ToString();
  SovLog(prefs, source, LogLevel::kError, full_message);
}

void SovLogClear(PrefService* prefs) {
  if (!prefs) return;
  prefs->SetList(kSovereigntyLog, base::Value::List());
  prefs->SetString(kSovereigntyLogJson, "[]");
}

}  // namespace sovereignty
