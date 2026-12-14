#ifndef DATING_DATA
#define DATING_DATA
#include "Date.h"

struct DatingData
{
	date lastEU5Date;										 // last date we see in the save, used to stop conversions and export starting vic3 bookmark.
	const date hardEndingDate = date("1836.1.1"); // Vic3 start date the Vanilla bookmark keeps.
};

#endif // DATING_DATA
