#ifndef DATING_DATA
#define DATING_DATA
#include "Configuration.h"
#include "Date.h"

struct DatingData
{
	date lastEU5Date;										 // last date we see in the save, used to stop conversions and export starting vic3 bookmark.
	const date hardEndingDate = date("1836.1.1"); // Vic3 start date the Vanilla bookmark keeps.

	// Vanilla keeps 1836.1.1. Dynamic starts the game the day the EU5 save ended.
	[[nodiscard]] const date& getVic3StartDate(const Configuration::STARTDATE startDate) const
	{
		return startDate == Configuration::STARTDATE::Dynamic ? lastEU5Date : hardEndingDate;
	}
};

#endif // DATING_DATA
