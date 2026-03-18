#ifndef COMPONENTS_SOVEREIGNTY_SOVEREIGNTY_LOG_H_
#define COMPONENTS_SOVEREIGNTY_SOVEREIGNTY_LOG_H_

#include <string>

#include "base/component_export.h"

class PrefRegistrySimple;
class PrefService;

namespace sovereignty {

enum class LogLevel {
  kInfo,
  kWarning,
  kError,
};

COMPONENT_EXPORT(SOVEREIGNTY)
void RegisterSovereigntyLogPrefs(PrefRegistrySimple* registry);

COMPONENT_EXPORT(SOVEREIGNTY)
void SovLog(PrefService* prefs,
            const std::string& source,
            LogLevel level,
            const std::string& message);

COMPONENT_EXPORT(SOVEREIGNTY)
void SovLogInfo(PrefService* prefs,
                const std::string& source,
                const std::string& message);

COMPONENT_EXPORT(SOVEREIGNTY)
void SovLogWarn(PrefService* prefs,
                const std::string& source,
                const std::string& message);

COMPONENT_EXPORT(SOVEREIGNTY)
void SovLogError(PrefService* prefs,
                 const std::string& source,
                 const std::string& message);

COMPONENT_EXPORT(SOVEREIGNTY)
void SovLogErrorWithStack(PrefService* prefs,
                          const std::string& source,
                          const std::string& message);

COMPONENT_EXPORT(SOVEREIGNTY)
void SovLogClear(PrefService* prefs);

COMPONENT_EXPORT(SOVEREIGNTY)
extern const char kSovereigntyLog[];

COMPONENT_EXPORT(SOVEREIGNTY)
extern const char kSovereigntyLogJson[];

}  // namespace sovereignty

#endif  // COMPONENTS_SOVEREIGNTY_SOVEREIGNTY_LOG_H_
