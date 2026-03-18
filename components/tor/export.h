#ifndef TOR_EXPORT_H_
#define TOR_EXPORT_H_

#if defined(COMPONENT_BUILD)
#if defined(IS_TOR_IMPL)
#define TOR_EXPORT __attribute__((visibility("default")))
#else
#define TOR_EXPORT
#endif
#else
#define TOR_EXPORT
#endif

#endif  // TOR_EXPORT_H_
