#include "runtime_internal.hpp"

#include <string>
#include <utility>


namespace runtime_internal
{

std::string expandPlaceholders(
    const std::string& value,
    const Context& ctx
)
{
    std::string result =
        value;

    const std::pair<std::string, std::string> replacements[] =
    {
        { "{gamedir}",  ctx.mergedDirectory.string() },
        { "{datapath}", ctx.persistentDirectory.string() },
        { "{home}",     ctx.homeDirectory.string() }
    };

    for(const auto& [placeholder, replacement] : replacements)
    {
        std::size_t position = 0;

        while(
            (position = result.find(placeholder, position))
                != std::string::npos
        )
        {
            result.replace(
                position,
                placeholder.size(),
                replacement
            );

            position += replacement.size();
        }
    }

    return result;
}

} // namespace runtime_internal
