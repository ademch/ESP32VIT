
	enum VIT_GAIN
	{
		VIT_GAIN_X0 = 0,
		VIT_GAIN_X1,
		VIT_GAIN_X0_1,
		VIT_GAIN_X0_01,
		VIT_GAIN_X0_001,
		VIT_GAIN_X0_0001
	};

	constexpr float MAX_RANGE_MV  = 10.0f;
	constexpr float HYSTERESIS_MV = 1.0f;
	constexpr float GAIN_STEP	  = 10.0f;

	// Switch to lower gain when approaching the upper limit
	constexpr float UPPER_THRESHOLD_MV = MAX_RANGE_MV - HYSTERESIS_MV;		// 9 mV

	// Switch to higher gain when the signal is sufficiently low.
	// 0.8 mV corresponds to 8 mV in the preceding gain range.
	constexpr float LOWER_THRESHOLD_MV = UPPER_THRESHOLD_MV / GAIN_STEP - HYSTERESIS_MV / GAIN_STEP; // 0.8 mV
