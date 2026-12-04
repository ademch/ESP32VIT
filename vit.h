
#ifndef VIT_H
#define VIT_H

#include <string>
#include <math.h>


	enum VIT_GAIN
	{
		VIT_GAIN_X0 = 0,
		VIT_GAIN_X1,
		VIT_GAIN_X0_1,
		VIT_GAIN_X0_01,
		VIT_GAIN_X0_001,
		VIT_GAIN_X0_0001
	};

	//constexpr const char* gainLabels[6] =
	//{
	//	" mV",
	//	" mV",
	//	"\xC3\x97 10\xE2\x81\xBB\xC2\xB9 mV",	// x 10^-1 mV
	//	"\xC3\x97 10\xE2\x81\xBB\xC2\xB2 mV",	// x 10^-2 mV
	//	"\xC3\x97 10\xE2\x81\xBB\xC2\xB3 mV",	// x 10^-3 mV
	//	"\xC3\x97 10\xE2\x81\xBB\xC2\xB4 mV"	// x 10^-4 mV
	//};

	constexpr int vit_gainC[] = { 1, 1, 10, 100, 1000, 10000 };
	

	constexpr float MAX_RANGE_MV  = 10.0f;
	constexpr float HYSTERESIS_MV = 1.0f;
	constexpr float GAIN_STEP	  = 10.0f;

	// Switch to lower gain when approaching the upper limit
	constexpr float UPPER_THRESHOLD_MV = MAX_RANGE_MV - HYSTERESIS_MV;		// 9 mV

	// Switch to higher gain when the signal is sufficiently low.
	// 0.8 mV corresponds to 8 mV in the preceding gain range.
	constexpr float LOWER_THRESHOLD_MV = UPPER_THRESHOLD_MV / GAIN_STEP - HYSTERESIS_MV / GAIN_STEP; // 0.8 mV


	struct PANGEKSAVITStatus
	{
		bool        bMonitoringInProgress = false;
		std::string strRTCdateTime		  = "01 Jan 2000 Sat 10:00:00";			// dd Mmm yyyy Dow hh:mm:ss
		float       fRTCtemperature		  = NAN;
		float       fADCVoltage			  = NAN;	// actual reading
		float       fVITcurrent			  = NAN;	// calculated value observing vit_gainC
		float       fVITpressureTorr	  = NAN;	// calculated value observing vit_gainC
		VIT_GAIN    vit_gain			  = VIT_GAIN_X0;
		bool		bSDcardPresent		  = false;
		int         gasIdx                = -1;
	};

	float CalculatePressureTorr(float fVITcurrent, int gasIdx);


#endif