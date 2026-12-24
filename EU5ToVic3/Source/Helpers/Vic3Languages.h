#ifndef VIC3_LANGUAGES_H
#define VIC3_LANGUAGES_H
#include <set>
#include <string>

namespace helpers
{
// Everything Vic3 1.15 speaks. Not really worth the trouble to put in a config file.
inline const std::set<std::string> vic3Languages =
	 {"braz_por", "english", "french", "german", "japanese", "korean", "polish", "russian", "simp_chinese", "spanish", "turkish"};
} // namespace helpers

#endif // VIC3_LANGUAGES_H
