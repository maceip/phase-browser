#include "components/sovereignty/context_prefs.h"

#include <memory>

#include "base/check.h"
#include "base/memory/raw_ptr.h"
#include "base/supports_user_data.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/browser_context.h"

namespace sovereignty {

namespace {

constexpr char kSovereigntyContextPrefsKey[] = "sovereignty_context_prefs";

class ContextPrefsData : public base::SupportsUserData::Data {
 public:
  explicit ContextPrefsData(PrefService* prefs) : prefs_(prefs) {}
  ~ContextPrefsData() override = default;

  raw_ptr<PrefService> prefs() const { return prefs_; }

 private:
  raw_ptr<PrefService> prefs_;
};

}  // namespace

void AttachPrefsToBrowserContext(content::BrowserContext* context,
                                 PrefService* prefs) {
  CHECK(context);
  CHECK(prefs);
  context->SetUserData(kSovereigntyContextPrefsKey,
                       std::make_unique<ContextPrefsData>(prefs));
}

PrefService* GetPrefsFromBrowserContext(content::BrowserContext* context) {
  if (!context) {
    return nullptr;
  }
  auto* data = static_cast<ContextPrefsData*>(
      context->GetUserData(kSovereigntyContextPrefsKey));
  return data ? data->prefs() : nullptr;
}

}  // namespace sovereignty
