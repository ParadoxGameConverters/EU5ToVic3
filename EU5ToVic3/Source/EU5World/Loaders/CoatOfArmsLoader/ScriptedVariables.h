#ifndef EU5_SCRIPTED_VARIABLES_H
#define EU5_SCRIPTED_VARIABLES_H
#include <string>

/* Coat of arms and flag definition files (EU5's and Vic3's alike) are full of script variables:
 *
 *		@third = @[1/3]
 *		@canton_scale_cross_x = @[ ( 333 / 768 ) + 0.001 ]
 *		instance = { position = { @third 0.5 } scale = { @[third * 2] 1.0 } }
 *
 * commonItems knows nothing of these, and @[ ( 333 / 768 ) ] even lexes into a pile of loose tokens. So before parsing we run the whole
 * file through here: definitions are dropped, and every @name and @[math] is replaced by the number it stands for. Variables are file-local
 * and may be redefined further down the file, so we go top to bottom, same as the game. Quotes and comments are left alone.
 */

namespace EU5
{
[[nodiscard]] std::string resolveScriptedVariables(const std::string& script, const std::string& source); // source: the file, for warnings
} // namespace EU5

#endif // EU5_SCRIPTED_VARIABLES_H
