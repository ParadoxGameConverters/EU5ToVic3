#include "LandSettler.h"
#include "ClayManager/State/SubState.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <tuple>

namespace
{
// Smaller groups stay at home. A few people more or less change nothing, and every pop costs the game time.
constexpr double SMALLEST_MOVE = 100;

using PopKey = std::tuple<std::string, std::string, std::string>; // culture, religion, type

double getSurplus(const V3::SubState& subState, const double capacity)
{
	const auto& pops = subState.getSubStatePops();
	return std::clamp(pops.getPopCount() - capacity, 0.0, static_cast<double>(pops.getPopCount() - pops.getSlavePopCount()));
}

// Takes this share of everyone but slaves, up to what the destinations will take.
std::map<PopKey, double> takePeople(V3::SubState& subState, const double share)
{
	std::map<PopKey, double> movers;
	std::vector<V3::Pop> staying;
	for (auto pop: subState.getSubStatePops().getPops())
	{
		if (pop.getType() != "slaves")
		{
			const auto leaving = std::floor(pop.getSize() * share);
			if (leaving >= SMALLEST_MOVE)
			{
				movers[{pop.getCulture(), pop.getReligion(), pop.getType()}] += leaving;
				pop.setSize(pop.getSize() - static_cast<int>(leaving));
			}
		}
		if (pop.getSize() > 0)
			staying.emplace_back(pop);
	}
	auto pops = subState.getSubStatePops();
	pops.setPops(staying);
	subState.setSubStatePops(pops);
	return movers;
}

void addPeople(V3::SubState& subState, const PopKey& key, const int size)
{
	const auto& [culture, religion, type] = key;
	const V3::Pop newcomers(culture, religion, type, size);
	auto pops = subState.getSubStatePops();
	auto thePops = pops.getPops();
	if (const auto kin = std::ranges::find(thePops, newcomers); kin != thePops.end())
		kin->setSize(kin->getSize() + size);
	else
		thePops.emplace_back(newcomers);
	pops.setPops(thePops);
	subState.setSubStatePops(pops);
}

// Everyone lands somewhere: groups too small to split go whole to the substate with most room.
void spreadPeople(const PopKey& key, const double people, const std::vector<std::pair<std::shared_ptr<V3::SubState>, double>>& rooms, const double totalRoom)
{
	auto left = static_cast<int>(people);
	for (const auto& [subState, room]: rooms)
	{
		const auto size = std::min(left, static_cast<int>(people * room / totalRoom));
		if (size < SMALLEST_MOVE)
			continue;
		addPeople(*subState, key, size);
		left -= size;
	}
	if (left > 0)
		addPeople(*rooms.front().first, key, left);
}
} // namespace

V3::LandSettler::Settlement V3::LandSettler::settle(const std::vector<std::pair<std::shared_ptr<SubState>, double>>& landCapacities)
{
	Settlement settlement;
	settlement.moved = settleInto(landCapacities, true);
	settlement.moved += settleInto(landCapacities, false);
	settlement.landless = countLandless(landCapacities);
	return settlement;
}

double V3::LandSettler::countLandless(const std::vector<std::pair<std::shared_ptr<SubState>, double>>& landCapacities)
{
	double landless = 0;
	for (const auto& [subState, capacity]: landCapacities)
		landless += std::max(0.0, subState->getSubStatePops().getPopCount() - capacity);
	return landless;
}

double V3::LandSettler::settleInto(const std::vector<std::pair<std::shared_ptr<SubState>, double>>& landCapacities, const bool incorporated)
{
	std::vector<std::pair<std::shared_ptr<SubState>, double>> rooms;
	double totalRoom = 0;
	double totalSurplus = 0;
	for (const auto& [subState, capacity]: landCapacities)
	{
		totalSurplus += getSurplus(*subState, capacity);
		const auto room = capacity - subState->getSubStatePops().getPopCount();
		if (room < SMALLEST_MOVE || subState->isIncorporated() != incorporated)
			continue;
		rooms.emplace_back(subState, room);
		totalRoom += room;
	}
	if (rooms.empty() || totalSurplus < SMALLEST_MOVE)
		return 0;
	std::ranges::stable_sort(rooms, [](const auto& lhs, const auto& rhs) {
		return lhs.second > rhs.second;
	});

	// Not enough land for all? Every crowded substate sends the same part of its surplus.
	const auto leavingShare = std::min(1.0, totalRoom / totalSurplus);
	std::map<PopKey, double> movers;
	for (const auto& [subState, capacity]: landCapacities)
	{
		const auto surplus = getSurplus(*subState, capacity);
		if (surplus < SMALLEST_MOVE)
			continue;
		const auto& pops = subState->getSubStatePops();
		for (const auto& [key, people]: takePeople(*subState, surplus * leavingShare / (pops.getPopCount() - pops.getSlavePopCount())))
			movers[key] += people;
	}

	double moved = 0;
	for (const auto& [key, people]: movers)
	{
		spreadPeople(key, people, rooms, totalRoom);
		moved += people;
	}
	return moved;
}
