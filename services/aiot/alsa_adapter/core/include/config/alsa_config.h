#if (ALSA_CONFIG_INDEX == 0)
#include "alsa_config_0.h"
#elif (ALSA_CONFIG_INDEX == 1)
#include "alsa_config_1.h"
#elif (ALSA_CONFIG_INDEX == 2)
#include "alsa_config_2.h"
#elif (ALSA_CONFIG_INDEX == 3)
#include "alsa_config_3.h"
#elif (ALSA_CONFIG_INDEX == 4)
#include "alsa_config_4.h"
#elif (ALSA_CONFIG_INDEX == 5)
#include "alsa_config_5.h"
#elif (ALSA_CONFIG_INDEX == 6)
#include "alsa_config_6.h"
#else
#error "ALSA_CONFIG_INDEX need defined to determinate the config of ALSA_Adatpter"
#endif