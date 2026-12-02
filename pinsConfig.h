					      
#ifndef PINSCONFIG_H
#define PINSCONFIG_H

#define I2C_SDA_GPIO_NUM	22
#define I2C_SCL_GPIO_NUM	21

#define LED_BLUE_GPIO_NUM	 2
#define LED_GREEN_GPIO_NUM	32
#define LED_AMBER_GPIO_NUM	17

// those match the default board config
#define SPI_SS_GPIO_NUM		 5
#define SPI_SCK_GPIO_NUM	18
#define SPI_MISO_GPIO_NUM	19
#define SPI_MOSI_GPIO_NUM	23

#define REL1_GPIO_NUM		33
#define REL2_GPIO_NUM		25
#define REL3_GPIO_NUM		26
#define REL4_GPIO_NUM		27

constexpr uint8_t RELAY_PINS[] = { REL1_GPIO_NUM, REL2_GPIO_NUM, REL3_GPIO_NUM, REL4_GPIO_NUM };

#define HIGH_Z 2

constexpr uint8_t RELAY_STATES[][4] =
{
	// K1      K2      K3      K4
	{ HIGH_Z, HIGH_Z, HIGH_Z, HIGH_Z }, // X0
	{ LOW,    HIGH_Z, HIGH_Z, LOW },	// X1
	{ LOW,    LOW,    LOW,    HIGH_Z }, // X0.1
	{ LOW,    HIGH_Z, LOW,    HIGH_Z }, // X0.01
	{ LOW,    LOW,    HIGH_Z, HIGH_Z }, // X0.001
	{ LOW,    HIGH_Z, HIGH_Z, HIGH_Z }  // X0.0001
};


#endif