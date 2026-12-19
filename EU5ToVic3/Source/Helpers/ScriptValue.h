#ifndef SCRIPT_VALUE_H
#define SCRIPT_VALUE_H
#include <iomanip>
#include <sstream>
#include <string>

namespace helpers
{
// A number as Vic3 script reads it. Vic3 logs "Badly read script value" for anything finer than 5 decimals (0.703201 does, 0.70320
// doesn't), and a plain stream writes small numbers as 1e-05. So: fixed, two decimals at most, which is plenty for the multipliers we
// write, and trailing zeros dropped.
[[nodiscard]] inline std::string formatScriptValue(const double value)
{
	std::ostringstream stream;
	stream << std::fixed << std::setprecision(2) << value;
	auto text = stream.str();
	text.erase(text.find_last_not_of('0') + 1);
	if (text.ends_with('.'))
		text.pop_back();
	if (text == "-0")
		text = "0";
	return text;
}
} // namespace helpers

#endif // SCRIPT_VALUE_H
