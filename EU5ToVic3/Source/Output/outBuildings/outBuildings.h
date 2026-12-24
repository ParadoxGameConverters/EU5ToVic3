#ifndef OUT_BUILDINGS_H
#define OUT_BUILDINGS_H
#include "ClayManager/State/State.h"

namespace OUT
{
void outBuildings(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::State>>& states);

void exportBuildings(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::State>>& states);
} // namespace OUT

#endif // OUT_BUILDINGS_H