#include "runtime_internal.hpp"

#include <string>


namespace runtime_internal
{

bool isOwnedEnvironmentName(
    const std::string& name
)
{
    return
        name == "HOME" ||
        name == "XDG_CONFIG_HOME" ||
        name == "XDG_DATA_HOME" ||
        name == "XDG_STATE_HOME" ||
        name == "XDG_CACHE_HOME";
}

} // namespace runtime_internal
