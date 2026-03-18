#ifndef TOR_CONTROL_UTIL_H_
#define TOR_CONTROL_UTIL_H_

#include <string>
#include "base/files/file_path.h"

namespace tor {

// Send a command to the Tor control port using cookie authentication.
// Returns the response string, or empty on failure.
std::string SendControlCommand(uint16_t port,
                               const base::FilePath& cookie_path,
                               const std::string& command);

}  // namespace tor

#endif  // TOR_CONTROL_UTIL_H_
