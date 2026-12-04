#ifndef OUT_COMMON_HISTORY_STATES_H
#define OUT_COMMON_HISTORY_STATES_H
#include "ClayManager/State/State.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>
#include <string>

namespace OUT
{
void outCommonHistoryStates(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::State>>& states);
void exportCommonHistoryStates(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::State>>& states);

} // namespace OUT

#endif // OUT_COMMON_HISTORY_STATES_H
