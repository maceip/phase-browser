#ifndef TOR_FEATURES_H_
#define TOR_FEATURES_H_

#include "base/component_export.h"
#include "base/feature_list.h"

namespace tor {

COMPONENT_EXPORT(TOR) BASE_DECLARE_FEATURE(kEnableTor);

}  // namespace tor

#endif  // TOR_FEATURES_H_
