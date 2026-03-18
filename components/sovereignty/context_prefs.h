#ifndef COMPONENTS_SOVEREIGNTY_CONTEXT_PREFS_H_
#define COMPONENTS_SOVEREIGNTY_CONTEXT_PREFS_H_

#include "base/component_export.h"

class PrefService;

namespace content {
class BrowserContext;
}

namespace sovereignty {

COMPONENT_EXPORT(SOVEREIGNTY)
void AttachPrefsToBrowserContext(content::BrowserContext* context,
                                 PrefService* prefs);

COMPONENT_EXPORT(SOVEREIGNTY)
PrefService* GetPrefsFromBrowserContext(content::BrowserContext* context);

}  // namespace sovereignty

#endif  // COMPONENTS_SOVEREIGNTY_CONTEXT_PREFS_H_
