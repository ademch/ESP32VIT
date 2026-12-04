
#include "vit.h"

constexpr float Cgas[] =
{
	87.0f,    // N2
	185.11f,  // H2
	483.33f,  // He
	348.0f,   // Ne
	66.41f,   // Ar
	43.94f,   // Kr
	32.10f    // Xe
};

float CalculatePressureTorr(float fCurrent, int gasIdx, int vit_gain)
{
	if ((gasIdx < 0) || (gasIdx > 6)) return NAN;

	if ((vit_gain < 0) || (vit_gain > 5)) return NAN;

	return Cgas[gasIdx] * fCurrent * gainScale[vit_gain];
}