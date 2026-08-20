/***************************************************************************
 *
 * Copyright 2015-2022 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

#ifndef _WIFI_POWER_OFFSET_TABLE_H_
#define _WIFI_POWER_OFFSET_TABLE_H_

#include "stdint.h"

#ifndef POWER_TABLE_CH_NUM
#define POWER_TABLE_CH_NUM      (66)
#endif

#ifndef POWER_TABLE_RATE_NUM
#define POWER_TABLE_RATE_NUM    (30)
#endif

#define TABLE_SIZE (CH_NUM * RATE_NUM * sizeof(int16_t))

/**
 * For memory reasons, use int16_t instead of float.
 * Therefore, the value is magnified by a factor of 10, that is,
 * the last digit of the value represents the fractional part, and the step value is 0.1.
 * such as 5 means 0.5, 15 means 1.5
 */
static int16_t g_pwr_tab_a[POWER_TABLE_RATE_NUM][POWER_TABLE_CH_NUM] = {
    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
    }, /* OFDM6 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
    }, /* OFDM9 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
    }, /* OFDM12 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   15,
    }, /* OFDM18 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
    }, /* OFDM24 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
    }, /* OFDM36 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
    }, /* OFDM48 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
    }, /* OFDM54 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   0,    0,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    }, /* DSSS1 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   0,    0,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    }, /* DSSS2 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   0,    0,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    }, /* CCK5.5 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   0,    0,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    }, /* CCK11 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,
    }, /* MCS0 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,
    }, /* MCS1 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
    }, /* MCS2 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,    5,
    }, /* MCS3 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    }, /* MCS4 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    }, /* MCS5 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,
    }, /* MCS6 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,   -5,
    }, /* MCS7 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,  -35,
    }, /* MCS8 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
    }, /* MCS9 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
    }, /* MCS10 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,  -40,
    }, /* MCS11 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    }, /* BW20 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    }, /* BW40 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    -20,  -20,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20, -20,  -20,  -20,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20, -20,  -20,  -20,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20,  -20, -20,  -20,  -20,   -20,  -20,
    }, /* BW80 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    }, /* BW20-20 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    }, /* BW40-20 */

    {/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9   ch10  ch11  ch12  ch13  ch14  ch36  ch38 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch40  ch42  ch44  ch46  ch48  ch50  ch52  ch54  ch56  ch58  ch60  ch62  ch64 ch100 ch102 ch104 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch106 ch108 ch110 ch112 ch114 ch116 ch118 ch120 ch122 ch124 ch126 ch128 ch130 ch132 ch134 ch136*/
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
     /*   ch138 ch140 ch142 ch144 ch149 ch151 ch153 ch155 ch157 ch159 ch161 ch165 ch167 ch169 ch171 ch173 ch175 ch177 */
          0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    }, /* BW80-20 */
};

#endif
