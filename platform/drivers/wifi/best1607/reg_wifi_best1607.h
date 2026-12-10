/***************************************************************************
 *
 * Copyright 2025 BES.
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

#ifndef __REG_WIFI_BEST1607_H__
#define __REG_WIFI_BEST1607_H__

enum WFRF_REG_T {
    WFRF_REG_0000                 = 0x0000,
    WFRF_REG_000C                 = 0x000C,
    WFRF_REG_001D                 = 0x001D,
    WFRF_REG_001F                 = 0x001F,
    WFRF_REG_0023                 = 0x0023,
    WFRF_REG_0024                 = 0x0024,
    WFRF_REG_0029                 = 0x0029,
    WFRF_REG_002A                 = 0x002A,
    WFRF_REG_0079                 = 0x0079,
    WFRF_REG_0092                 = 0x0092,
    WFRF_REG_0096                 = 0x0096,
    WFRF_REG_00A0                 = 0x00A0,
    WFRF_REG_00A6                 = 0x00A6,
    WFRF_REG_00A7                 = 0x00A7,
    WFRF_REG_00A8                 = 0x00A8,
    WFRF_REG_00A9                 = 0x00A9,
    WFRF_REG_00AA                 = 0x00AA,
    WFRF_REG_00AB                 = 0x00AB,
    WFRF_REG_00AC                 = 0x00AC,
    WFRF_REG_00AD                 = 0x00AD,
    WFRF_REG_00AE                 = 0x00AE,
    WFRF_REG_00B0                 = 0x00B0,
    WFRF_REG_00B1                 = 0x00B1,
    WFRF_REG_00B3                 = 0x00B3,
    WFRF_REG_00B5                 = 0x00B5,
    WFRF_REG_00B6                 = 0x00B6,
    WFRF_REG_00B7                 = 0x00B7,
    WFRF_REG_00B8                 = 0x00B8,
    WFRF_REG_00B9                 = 0x00B9,
    WFRF_REG_00BA                 = 0x00BA,
    WFRF_REG_00BB                 = 0x00BB,
    WFRF_REG_00BC                 = 0x00BC,
    WFRF_REG_00BD                 = 0x00BD,
    WFRF_REG_00BE                 = 0x00BE,
    WFRF_REG_00BF                 = 0x00BF,
    WFRF_REG_00C0                 = 0x00C0,
    WFRF_REG_00C1                 = 0x00C1,
    WFRF_REG_00C2                 = 0x00C2,
    WFRF_REG_00C3                 = 0x00C3,
    WFRF_REG_00C4                 = 0x00C4,
    WFRF_REG_00C9                 = 0x00C9,
    WFRF_REG_00CB                 = 0x00CB,
    WFRF_REG_00CD                 = 0x00CD,
    WFRF_REG_00CE                 = 0x00CE,
    WFRF_REG_00CF                 = 0x00CF,
    WFRF_REG_00D0                 = 0x00D0,
    WFRF_REG_00D1                 = 0x00D1,
    WFRF_REG_00D2                 = 0x00D2,
    WFRF_REG_00D3                 = 0x00D3,
    WFRF_REG_00D4                 = 0x00D4,
    WFRF_REG_00D7                 = 0x00D7,
    WFRF_REG_00D8                 = 0x00D8,
    WFRF_REG_00D9                 = 0x00D9,
    WFRF_REG_00DA                 = 0x00DA,
    WFRF_REG_00DB                 = 0x00DB,
    WFRF_REG_00DC                 = 0x00DC,
    WFRF_REG_00DD                 = 0x00DD,
    WFRF_REG_00DE                 = 0x00DE,
    WFRF_REG_00DF                 = 0x00DF,
    WFRF_REG_00E0                 = 0x00E0,
    WFRF_REG_00E1                 = 0x00E1,
    WFRF_REG_00E4                 = 0x00E4,
    WFRF_REG_00E5                 = 0x00E5,
    WFRF_REG_00E7                 = 0x00E7,
    WFRF_REG_00E8                 = 0x00E8,
    WFRF_REG_00F4                 = 0x00F4,
    WFRF_REG_00F5                 = 0x00F5,
    WFRF_REG_0113                 = 0x0113,
    WFRF_REG_0115                 = 0x0115,
    WFRF_REG_0116                 = 0x0116,
    WFRF_REG_0119                 = 0x0119,
    WFRF_REG_0151                 = 0x0151,
    WFRF_REG_0158                 = 0x0158,
    WFRF_REG_015B                 = 0x015B,
    WFRF_REG_0166                 = 0x0166,
    WFRF_REG_0167                 = 0x0167,
    WFRF_REG_0170                 = 0x0170,
    WFRF_REG_0175                 = 0x0175,
    WFRF_REG_0176                 = 0x0176,
    WFRF_REG_0177                 = 0x0177,
    WFRF_REG_0178                 = 0x0178,
    WFRF_REG_0179                 = 0x0179,
    WFRF_REG_017A                 = 0x017A,
    WFRF_REG_017B                 = 0x017B,
    WFRF_REG_017C                 = 0x017C,
    WFRF_REG_017D                 = 0x017D,
    WFRF_REG_017E                 = 0x017E,
    WFRF_REG_017F                 = 0x017F,
    WFRF_REG_0180                 = 0x0180,
    WFRF_REG_0181                 = 0x0181,
    WFRF_REG_0182                 = 0x0182,
    WFRF_REG_0183                 = 0x0183,
    WFRF_REG_0184                 = 0x0184,
    WFRF_REG_0185                 = 0x0185,
    WFRF_REG_018C                 = 0x018C,
    WFRF_REG_018F                 = 0x018F,
    WFRF_REG_0190                 = 0x0190,
    WFRF_REG_0191                 = 0x0191,
    WFRF_REG_0192                 = 0x0192,
    WFRF_REG_0193                 = 0x0193,
    WFRF_REG_01A0                 = 0x01A0,
    WFRF_REG_01A1                 = 0x01A1,
    WFRF_REG_01A2                 = 0x01A2,
    WFRF_REG_01A4                 = 0x01A4,
    WFRF_REG_01A5                 = 0x01A5,
    WFRF_REG_01B4                 = 0x01B4,
    WFRF_REG_01C0                 = 0x01C0,
    WFRF_REG_01C1                 = 0x01C1,
    WFRF_REG_01C2                 = 0x01C2,
    WFRF_REG_01C3                 = 0x01C3,
    WFRF_REG_01C4                 = 0x01C4,
    WFRF_REG_01C5                 = 0x01C5,
    WFRF_REG_01C6                 = 0x01C6,
    WFRF_REG_01C7                 = 0x01C7,
    WFRF_REG_01C8                 = 0x01C8,
    WFRF_REG_01C9                 = 0x01C9,
    WFRF_REG_01CA                 = 0x01CA,
    WFRF_REG_01CB                 = 0x01CB,
    WFRF_REG_01CD                 = 0x01CD,
    WFRF_REG_01CE                 = 0x01CE,
    WFRF_REG_01CF                 = 0x01CF,
    WFRF_REG_01D0                 = 0x01D0,
    WFRF_REG_01D1                 = 0x01D1,
    WFRF_REG_01D2                 = 0x01D2,
    WFRF_REG_01D6                 = 0x01D6,
    WFRF_REG_01D8                 = 0x01D8,
    WFRF_REG_01DA                 = 0x01DA,
    WFRF_REG_01DC                 = 0x01DC,
    WFRF_REG_01E0                 = 0x01E0,
    WFRF_REG_01E1                 = 0x01E1,
    WFRF_REG_01E6                 = 0x01E6,
    WFRF_REG_01E8                 = 0x01E8,
    WFRF_REG_01E9                 = 0x01E9,
    WFRF_REG_01EA                 = 0x01EA,
    WFRF_REG_01EB                 = 0x01EB,
    WFRF_REG_01EC                 = 0x01EC,
    WFRF_REG_01ED                 = 0x01ED,
    WFRF_REG_01EE                 = 0x01EE,
    WFRF_REG_01EF                 = 0x01EF,
    WFRF_REG_01F0                 = 0x01F0,
    WFRF_REG_01F1                 = 0x01F1,
    WFRF_REG_01F2                 = 0x01F2,
    WFRF_REG_01F3                 = 0x01F3,
    WFRF_REG_01F4                 = 0x01F4,
    WFRF_REG_01F6                 = 0x01F6,
    WFRF_REG_01F7                 = 0x01F7,
    WFRF_REG_01F8                 = 0x01F8,
    WFRF_REG_01FB                 = 0x01FB,
    WFRF_REG_0200                 = 0x0200,
    WFRF_REG_0201                 = 0x0201,
    WFRF_REG_0202                 = 0x0202,
    WFRF_REG_0205                 = 0x0205,
    WFRF_REG_0208                 = 0x0208,
    WFRF_REG_0209                 = 0x0209,
    WFRF_REG_020A                 = 0x020A,
    WFRF_REG_020B                 = 0x020B,
    WFRF_REG_020C                 = 0x020C,
    WFRF_REG_020D                 = 0x020D,
    WFRF_REG_020E                 = 0x020E,
    WFRF_REG_020F                 = 0x020F,
    WFRF_REG_0210                 = 0x0210,
    WFRF_REG_0211                 = 0x0211,
    WFRF_REG_0212                 = 0x0212,
    WFRF_REG_0213                 = 0x0213,
    WFRF_REG_0214                 = 0x0214,
    WFRF_REG_0215                 = 0x0215,
    WFRF_REG_0216                 = 0x0216,
    WFRF_REG_0217                 = 0x0217,
    WFRF_REG_0218                 = 0x0218,
    WFRF_REG_0219                 = 0x0219,
    WFRF_REG_021A                 = 0x021A,
    WFRF_REG_021B                 = 0x021B,
    WFRF_REG_021C                 = 0x021C,
    WFRF_REG_021D                 = 0x021D,
    WFRF_REG_021E                 = 0x021E,
    WFRF_REG_021F                 = 0x021F,
    WFRF_REG_0220                 = 0x0220,
    WFRF_REG_0221                 = 0x0221,
    WFRF_REG_0222                 = 0x0222,
    WFRF_REG_0223                 = 0x0223,
    WFRF_REG_0224                 = 0x0224,
    WFRF_REG_0225                 = 0x0225,
    WFRF_REG_0226                 = 0x0226,
    WFRF_REG_0227                 = 0x0227,
    WFRF_REG_0228                 = 0x0228,
    WFRF_REG_0229                 = 0x0229,
    WFRF_REG_022A                 = 0x022A,
    WFRF_REG_022B                 = 0x022B,
    WFRF_REG_022C                 = 0x022C,
    WFRF_REG_022D                 = 0x022D,
    WFRF_REG_022E                 = 0x022E,
    WFRF_REG_022F                 = 0x022F,
    WFRF_REG_0230                 = 0x0230,
    WFRF_REG_0231                 = 0x0231,
    WFRF_REG_0232                 = 0x0232,
    WFRF_REG_0233                 = 0x0233,
    WFRF_REG_0234                 = 0x0234,
    WFRF_REG_0235                 = 0x0235,
    WFRF_REG_0236                 = 0x0236,
    WFRF_REG_0237                 = 0x0237,
    WFRF_REG_0238                 = 0x0238,
    WFRF_REG_0239                 = 0x0239,
    WFRF_REG_023A                 = 0x023A,
    WFRF_REG_023B                 = 0x023B,
    WFRF_REG_023C                 = 0x023C,
    WFRF_REG_023D                 = 0x023D,
    WFRF_REG_023E                 = 0x023E,
    WFRF_REG_023F                 = 0x023F,
    WFRF_REG_0240                 = 0x0240,
    WFRF_REG_0241                 = 0x0241,
    WFRF_REG_0242                 = 0x0242,
    WFRF_REG_0243                 = 0x0243,
    WFRF_REG_0244                 = 0x0244,
    WFRF_REG_0245                 = 0x0245,
    WFRF_REG_0246                 = 0x0246,
    WFRF_REG_0247                 = 0x0247,
    WFRF_REG_0248                 = 0x0248,
    WFRF_REG_0249                 = 0x0249,
    WFRF_REG_024A                 = 0x024A,
    WFRF_REG_024B                 = 0x024B,
    WFRF_REG_024C                 = 0x024C,
    WFRF_REG_024D                 = 0x024D,
    WFRF_REG_024E                 = 0x024E,
    WFRF_REG_024F                 = 0x024F,
    WFRF_REG_0253                 = 0x0253,
    WFRF_REG_0254                 = 0x0254,
    WFRF_REG_0255                 = 0x0255,
    WFRF_REG_0256                 = 0x0256,
    WFRF_REG_0257                 = 0x0257,
    WFRF_REG_0258                 = 0x0258,
    WFRF_REG_025B                 = 0x025B,
    WFRF_REG_025C                 = 0x025C,
    WFRF_REG_025D                 = 0x025D,
    WFRF_REG_025E                 = 0x025E,
    WFRF_REG_025F                 = 0x025F,
    WFRF_REG_0260                 = 0x0260,
    WFRF_REG_0263                 = 0x0263,
    WFRF_REG_0264                 = 0x0264,
    WFRF_REG_0265                 = 0x0265,
    WFRF_REG_0266                 = 0x0266,
    WFRF_REG_0267                 = 0x0267,
    WFRF_REG_0268                 = 0x0268,
    WFRF_REG_026B                 = 0x026B,
    WFRF_REG_026C                 = 0x026C,
    WFRF_REG_026D                 = 0x026D,
    WFRF_REG_026E                 = 0x026E,
    WFRF_REG_026F                 = 0x026F,
    WFRF_REG_0270                 = 0x0270,
    WFRF_REG_0278                 = 0x0278,
    WFRF_REG_027A                 = 0x027A,
    WFRF_REG_027B                 = 0x027B,
    WFRF_REG_027C                 = 0x027C,
    WFRF_REG_027D                 = 0x027D,
    WFRF_REG_027E                 = 0x027E,
    WFRF_REG_027F                 = 0x027F,
    WFRF_REG_0282                 = 0x0282,
    WFRF_REG_0283                 = 0x0283,
    WFRF_REG_0284                 = 0x0284,
    WFRF_REG_0285                 = 0x0285,
    WFRF_REG_0286                 = 0x0286,
    WFRF_REG_0287                 = 0x0287,
    WFRF_REG_028A                 = 0x028A,
    WFRF_REG_028B                 = 0x028B,
    WFRF_REG_028C                 = 0x028C,
    WFRF_REG_028D                 = 0x028D,
    WFRF_REG_028E                 = 0x028E,
    WFRF_REG_028F                 = 0x028F,
    WFRF_REG_02C0                 = 0x02C0,
    WFRF_REG_02C3                 = 0x02C3,
    WFRF_REG_02C4                 = 0x02C4,
    WFRF_REG_02C5                 = 0x02C5,
    WFRF_REG_02C6                 = 0x02C6,
    WFRF_REG_02C7                 = 0x02C7,
    WFRF_REG_02C8                 = 0x02C8,
    WFRF_REG_02CA                 = 0x02CA,
    WFRF_REG_02CD                 = 0x02CD,
    WFRF_REG_02CE                 = 0x02CE,
    WFRF_REG_02CF                 = 0x02CF,
    WFRF_REG_02D0                 = 0x02D0,
    WFRF_REG_02F5                 = 0x02F5,
    WFRF_REG_02F6                 = 0x02F6,
    WFRF_REG_02FC                 = 0x02FC,
    WFRF_REG_0300                 = 0x0300,
    WFRF_REG_0305                 = 0x0305,
    WFRF_REG_0311                 = 0x0311,
    WFRF_REG_0312                 = 0x0312,
    WFRF_REG_0315                 = 0x0315,
    WFRF_REG_0316                 = 0x0316,
    WFRF_REG_0317                 = 0x0317,
    WFRF_REG_0318                 = 0x0318,
    WFRF_REG_0319                 = 0x0319,
    WFRF_REG_0320                 = 0x0320,
    WFRF_REG_0327                 = 0x0327,
    WFRF_REG_0328                 = 0x0328,
    WFRF_REG_0329                 = 0x0329,
    WFRF_REG_032A                 = 0x032a,
    WFRF_REG_032B                 = 0x032B,
    WFRF_REG_032C                 = 0x032C,
    WFRF_REG_032D                 = 0x032D,
    WFRF_REG_032E                 = 0x032E,
    WFRF_REG_032F                 = 0x032F,
    WFRF_REG_0330                 = 0x0330,
    WFRF_REG_0331                 = 0x0331,
    WFRF_REG_0332                 = 0x0332,
    WFRF_REG_0333                 = 0x0333,
    WFRF_REG_0335                 = 0x0335,
    WFRF_REG_0336                 = 0x0336,
    WFRF_REG_0338                 = 0x0338,
    WFRF_REG_033A                 = 0x033A,
    WFRF_REG_033B                 = 0x033B,
    WFRF_REG_033C                 = 0x033C,
    WFRF_REG_033D                 = 0x033D,
    WFRF_REG_033E                 = 0x033E,
    WFRF_REG_033F                 = 0x033F,
    WFRF_REG_0340                 = 0x0340,
    WFRF_REG_0341                 = 0x0341,
    WFRF_REG_0342                 = 0x0342,
    WFRF_REG_0343                 = 0x0343,
    WFRF_REG_0344                 = 0x0344,
    WFRF_REG_0345                 = 0x0345,
    WFRF_REG_0346                 = 0x0346,
    WFRF_REG_0347                 = 0x0347,
    WFRF_REG_0348                 = 0x0348,
    WFRF_REG_0349                 = 0x0349,
    WFRF_REG_034A                 = 0x034A,
    WFRF_REG_034B                 = 0x034B,
    WFRF_REG_034C                 = 0x034C,
    WFRF_REG_034D                 = 0x034D,
    WFRF_REG_034F                 = 0x034F,
    WFRF_REG_0354                 = 0x0354,
    WFRF_REG_0355                 = 0x0355,
    WFRF_REG_0356                 = 0x0356,
    WFRF_REG_0357                 = 0x0357,
    WFRF_REG_0358                 = 0x0358,
    WFRF_REG_0359                 = 0x0359,
    WFRF_REG_035A                 = 0x035A,
    WFRF_REG_035C                 = 0x035C,
    WFRF_REG_035D                 = 0x035d,
    WFRF_REG_035E                 = 0x035E,
    WFRF_REG_035F                 = 0x035F,
    WFRF_REG_0360                 = 0x0360,
    WFRF_REG_0361                 = 0x0361,
    WFRF_REG_0362                 = 0x0362,
    WFRF_REG_0363                 = 0x0363,
    WFRF_REG_0364                 = 0x0364,
    WFRF_REG_0366                 = 0x0366,
    WFRF_REG_0367                 = 0x0367,
    WFRF_REG_0370                 = 0x0370,
    WFRF_REG_0371                 = 0x0371,
    WFRF_REG_0372                 = 0x0372,
    WFRF_REG_0373                 = 0x0373,
    WFRF_REG_0374                 = 0x0374,
    WFRF_REG_0375                 = 0x0375,
    WFRF_REG_0376                 = 0x0376,
    WFRF_REG_0377                 = 0x0377,
    WFRF_REG_0378                 = 0x0378,
    WFRF_REG_0379                 = 0x0379,
    WFRF_REG_037A                 = 0x037A,
    WFRF_REG_037B                 = 0x037B,
    WFRF_REG_037C                 = 0x037C,
    WFRF_REG_037D                 = 0x037D,
    WFRF_REG_037E                 = 0x037E,
    WFRF_REG_037F                 = 0x037F,
    WFRF_REG_0380                 = 0x0380,
    WFRF_REG_0381                 = 0x0381,
    WFRF_REG_0382                 = 0x0382,
    WFRF_REG_0383                 = 0x0383,
    WFRF_REG_0384                 = 0x0384,
    WFRF_REG_0385                 = 0x0385,
    WFRF_REG_0386                 = 0x0386,
    WFRF_REG_039F                 = 0x039F,
    WFRF_REG_03A0                 = 0x03A0,
    WFRF_REG_03A1                 = 0x03A1,
    WFRF_REG_03C3                 = 0x03C3,
    WFRF_REG_03F0                 = 0x03F0,
    WFRF_REG_03F1                 = 0x03F1,
    WFRF_REG_03F2                 = 0x03F2,
    WFRF_REG_03F4                 = 0x03F4,
    WFRF_REG_03F6                 = 0x03F6,
    WFRF_REG_03F9                 = 0x03F9,
    WFRF_REG_03FD                 = 0x03FD,
};

enum EFUSE_REG_T {
    EFUSE_REG_0015              = 0x0015,
    EFUSE_REG_0019              = 0x0019,
};

//EFUSE_REG_0015
#define PMU_SUBSTRATE_CFG_SHIFT                   14
#define PMU_SUBSTRATE_CFG_MASK                    (0x3 << PMU_SUBSTRATE_CFG_SHIFT)
#define PMU_SUBSTRATE_CFG(n)                      BITFIELD_VAL(PMU_SUBSTRATE_CFG, n)

//EFUSE_REG_0019
#define WIFI_5G_DPDPWR_SIGN                       (1 << 12)
#define WIFI_5G_BANDPWR_SIGN                      (1 << 13)
#define WIFI_2G_RX_PWR_SIGN                       (1 << 14)

//WFRF_REG_0023
#define REG_BBPLL_CLK_ADC_DIV2_EN                 (1 << 13)

//WFRF_REG_0024
#define REG_BBPLL_CLK_DAC_DIV2_EN                 (1 << 6)

//WFRF_REG_001D
#define REG_XTAL_MAIN_CMOM_SHIFT                  4
#define REG_XTAL_MAIN_CMOM_MASK                   (0x1FF << REG_XTAL_MAIN_CMOM_SHIFT)
#define REG_XTAL_MAIN_CMOM(n)                     BITFIELD_VAL(REG_XTAL_MAIN_CMOM, n)

//WFRF_REG_0079
#define REG_WIFI_WIFI_BAND                        (1 << 8)
#define REG_WIFI_WIFI_BAND_DR                     (1 << 9)
#define REG_WIFI_WIFI_RXON                        (1 << 12)
#define REG_WIFI_WIFI_RXON_DR                     (1 << 13)
#define REG_WIFI_WIFI_TXON                        (1 << 14)
#define REG_WIFI_WIFI_TXON_DR                     (1 << 15)

//WFRF_REG_0092
#define REG_RX_LDO_LOCKB_DR                       (1 << 6)
#define REG_RX_LDO_LOCKB                          (1 << 5)

//WFRF_REG_0096
#define REG_WIFI_EPTA_GRANT                       (1 << 2)
#define REG_WIFI_EPTA_GRANT_DR                    (1 << 5)
#define REG_WIFI_RFPLL_GRANT_DR                   (1 << 8)
#define REG_WIFI_RFPLL_GRANT                      (1 << 9)

//WFRF_REG_00A0
#define REG_RFPLL_CAL_LINEAR_MODE                 (1 << 11)

//WFRF_REG_00CB
#define REG_RFPLL_VCO_TC_CNT_SHIFT                0
#define REG_RFPLL_VCO_TC_CNT_MASK                 (0xFFFF << REG_RFPLL_VCO_TC_CNT_SHIFT)
#define REG_RFPLL_VCO_TC_CNT(n)                   BITFIELD_VAL(REG_RFPLL_VCO_TC_CNT, n)

//WFRF_REG_00CD
#define REG_RFPLL_VCO_TC_RST_CNT_SHIFT            0
#define REG_RFPLL_VCO_TC_RST_CNT_MASK             (0xFFFF << REG_RFPLL_VCO_TC_RST_CNT_SHIFT)
#define REG_RFPLL_VCO_TC_RST_CNT(n)               BITFIELD_VAL(REG_RFPLL_VCO_TC_RST_CNT, n)

//WFRF_REG_0113
#define REG_WIFI_RX_RCOSC_PU                      (1 << 15)

//WFRF_REG_0116
#define REG_WIFI_CAL_CLK_DIV_VALUE_SHIFT          8
#define REG_WIFI_CAL_CLK_DIV_VALUE_MASK           (0x3F << REG_WIFI_CAL_CLK_DIV_VALUE_SHIFT)
#define REG_WIFI_CAL_CLK_DIV_VALUE(n)             BITFIELD_VAL(REG_WIFI_CAL_CLK_DIV_VALUE, n)

//WFRF_REG_0119
#define REG_WIFI_TRX_CAL_EN                       (1 << 0)
#define REG_WIFI_RXLOWIFDC_CAL_RESETN             (1 << 7)
#define REG_WIFI_ADC_TST_RSTN                     (1 << 8)
#define REG_WIFI_ADC_TST_EN                       (1 << 9)
#define REG_WIFI_ADC_VIN_SEL                      (1 << 10)

//WFRF_REG_0151
#define REG_WIFI_TXGAIN_INDEX_SHIFT               8
#define REG_WIFI_TXGAIN_INDEX_MASK                (0x07 << REG_WIFI_TXGAIN_INDEX_SHIFT)
#define REG_WIFI_TXGAIN_INDEX(n)                  BITFIELD_VAL(REG_WIFI_TXGAIN_INDEX, n)

#define REG_WIFI_TXGAIN_INDEX_DR                  (1 << 7)

#define REG_WIFI_RXGAIN_INDEX_SHIFT               1
#define REG_WIFI_RXGAIN_INDEX_MASK                (0x1F << REG_WIFI_RXGAIN_INDEX_SHIFT)
#define REG_WIFI_RXGAIN_INDEX(n)                  BITFIELD_VAL(REG_WIFI_RXGAIN_INDEX, n)

#define REG_WIFI_RXGAIN_INDEX_DR                  (1 << 0)

//WFRF_REG_0158
#define REG_WIFI_RCCAL_FLAG                       (1 << 15)

#define REG_WIFI_RCCAL_RESULT_SHIFT               0
#define REG_WIFI_RCCAL_RESULT_MASK                (0x7FFF << REG_WIFI_RCCAL_RESULT_SHIFT)
#define REG_WIFI_RCCAL_RESULT(n)                  BITFIELD_VAL(REG_WIFI_RCCAL_RESULT, n)

//WFRF_REG_015B
#define REG_WIFI_DCCAL_FLAG                       (1 << 14)

#define REG_WIFI_DCCAL_Q_RESULT_SHIFT             6
#define REG_WIFI_DCCAL_Q_RESULT_MASK              (0x3F << REG_WIFI_DCCAL_Q_RESULT_SHIFT)
#define REG_WIFI_DCCAL_Q_RESULT(n)                BITFIELD_VAL(REG_WIFI_DCCAL_Q_RESULT, n)

#define REG_WIFI_DCCAL_I_RESULT_SHIFT             0
#define REG_WIFI_DCCAL_I_RESULT_MASK              (0x3F << REG_WIFI_DCCAL_I_RESULT_SHIFT)
#define REG_WIFI_DCCAL_I_RESULT(n)                BITFIELD_VAL(REG_WIFI_DCCAL_I_RESULT, n)

//WFRF_REG_0166
#define REG_WIFI_DCCAL_I_RECV_CNT_SHIFT           0
#define REG_WIFI_DCCAL_I_RECV_CNT_MASK            (0xFF << REG_WIFI_DCCAL_I_RECV_CNT_SHIFT)
#define REG_WIFI_DCCAL_I_RECV_CNT(n)              BITFIELD_VAL(REG_WIFI_DCCAL_I_RECV_CNT, n)

//WFRF_REG_0167
#define REG_WIFI_DCCAL_Q_RECV_CNT_SHIFT           0
#define REG_WIFI_DCCAL_Q_RECV_CNT_MASK            (0xFF << REG_WIFI_DCCAL_Q_RECV_CNT_SHIFT)
#define REG_WIFI_DCCAL_Q_RECV_CNT(n)              BITFIELD_VAL(REG_WIFI_DCCAL_Q_RECV_CNT, n)

//WFRF_REG_0185
#define REG_WIFI_2G4_I2V_DC_CAL_WAIT_SHIFT        0
#define REG_WIFI_2G4_I2V_DC_CAL_WAIT_MASK         (0x3FF << REG_WIFI_2G4_I2V_DC_CAL_WAIT_SHIFT)
#define REG_WIFI_2G4_I2V_DC_CAL_WAIT(n)           BITFIELD_VAL(REG_WIFI_2G4_I2V_DC_CAL_WAIT, n)

//WFRF_REG_018C
#define REG_WIFI_RFPLL_TEMP_WIN_TEST_RES_SHIFT    14
#define REG_WIFI_RFPLL_TEMP_WIN_TEST_RES_MASK     (0x0003 << REG_WIFI_RFPLL_TEMP_WIN_TEST_RES_SHIFT)
#define REG_WIFI_RFPLL_TEMP_WIN_TEST_RES(n)       BITFIELD_VAL(REG_WIFI_RFPLL_TEMP_WIN_TEST_RES, n)

//WFRF_REG_01C1
#define REG_WIFI_RFPLL_TEMP_WINC_SHIFT            12
#define REG_WIFI_RFPLL_TEMP_WINC_MASK             (0x0007 << REG_WIFI_RFPLL_TEMP_WINC_SHIFT)
#define REG_WIFI_RFPLL_TEMP_WINC(n)               BITFIELD_VAL(REG_WIFI_RFPLL_TEMP_WINC, n)

//WFRF_REG_01C2
#define REG_WIFI_RFPLL_TEMP_WINR_SHIFT            0
#define REG_WIFI_RFPLL_TEMP_WINR_MASK             (0x0007 << REG_WIFI_RFPLL_TEMP_WINR_SHIFT)
#define REG_WIFI_RFPLL_TEMP_WINR(n)               BITFIELD_VAL(REG_WIFI_RFPLL_TEMP_WINR, n)

//WFRF_REG_01E9
#define REG_WIFI_DIG_VCO_CAPBANK_5G_TEMP_SHIFT    8
#define REG_WIFI_DIG_VCO_CAPBANK_5G_TEMP_MASK     (0x000F << REG_WIFI_DIG_VCO_CAPBANK_5G_TEMP_SHIFT)
#define REG_WIFI_DIG_VCO_CAPBANK_5G_TEMP(n)       BITFIELD_VAL(REG_WIFI_DIG_VCO_CAPBANK_5G_TEMP, n)
#define REG_WIFI_DIG_VCO_CAPBANK_5G_TEMP_DR       (1 << 12)

//WFRF_REG_01ED
#define REG_WIFI_DIG_VCO_CG_5G_BIT_SHIFT          0
#define REG_WIFI_DIG_VCO_CG_5G_BIT_MASK           (0x0FFF << REG_WIFI_DIG_VCO_CG_5G_BIT_SHIFT)
#define REG_WIFI_DIG_VCO_CG_5G_BIT(n)             BITFIELD_VAL(REG_WIFI_DIG_VCO_CG_5G_BIT, n)
#define REG_WIFI_DIG_VCO_CG_5G_BIT_DR             (1 << 12)

//WFRF_REG_0200
#define REG_WIFI_ADC_SEL_GAIN_DR                  (0x1 << 14)

#define REG_WIFI_ADC_SEL_GAIN_SHIFT               10
#define REG_WIFI_ADC_SEL_GAIN_MASK                (0x0F << REG_WIFI_ADC_SEL_GAIN_SHIFT)
#define REG_WIFI_ADC_SEL_GAIN(n)                  BITFIELD_VAL(REG_WIFI_ADC_SEL_GAIN, n)

#define REG_WIFI_ADC_RIN_CSEL_DR                  (0x1 << 9)

#define REG_WIFI_ADC_RIN_CSEL_SHIFT               4
#define REG_WIFI_ADC_RIN_CSEL_MASK                (0x1F << REG_WIFI_ADC_RIN_CSEL_SHIFT)
#define REG_WIFI_ADC_RIN_CSEL(n)                  BITFIELD_VAL(REG_WIFI_ADC_RIN_CSEL, n)

#define REG_WIFI_ADC_DIGGAIN_DR                   (0x1 << 3)

#define REG_WIFI_ADC_DIGGAIN_SHIFT                0
#define REG_WIFI_ADC_DIGGAIN_MASK                 (0x7 << REG_WIFI_ADC_DIGGAIN_SHIFT)
#define REG_WIFI_ADC_DIGGAIN(n)                   BITFIELD_VAL(REG_WIFI_ADC_DIGGAIN, n)

//WFRF_REG_0201
#define REG_WIFI_I2V_GAIN_DR                      (0x1 << 13)

#define REG_WIFI_I2V_GAIN_SHIFT                   9
#define REG_WIFI_I2V_GAIN_MASK                    (0x0F << REG_WIFI_I2V_GAIN_SHIFT)
#define REG_WIFI_I2V_GAIN(n)                      BITFIELD_VAL(REG_WIFI_I2V_GAIN, n)

#define REG_WIFI_I2V_CAP_DR                       (0x1 << 8)

#define REG_WIFI_I2V_CAP_SHIFT                    0
#define REG_WIFI_I2V_CAP_MASK                     (0xFF << REG_WIFI_I2V_CAP_SHIFT)
#define REG_WIFI_I2V_CAP(n)                       BITFIELD_VAL(REG_WIFI_I2V_CAP, n)

//WFRF_REG_0202
#define REG_WIFI_LNA_2G_GM1_FBRES_SHIFT           13
#define REG_WIFI_LNA_2G_GM1_FBRES_MASK            (0x07 << REG_WIFI_LNA_2G_GM1_FBRES_SHIFT)
#define REG_WIFI_LNA_2G_GM1_FBRES(n)              BITFIELD_VAL(REG_WIFI_LNA_2G_GM1_FBRES, n)

#define REG_WIFI_I2V_OP_STB_DR                    (0x1 << 12)

#define REG_WIFI_I2V_OP_STB_SHIFT                 4
#define REG_WIFI_I2V_OP_STB_MASK                  (0xFF << REG_WIFI_I2V_OP_STB_SHIFT)
#define REG_WIFI_I2V_OP_STB(n)                    BITFIELD_VAL(REG_WIFI_I2V_OP_STB, n)

#define REG_WIFI_I2V_INRES_SEL_DR                 (0x1 << 3)

#define REG_WIFI_I2V_INRES_SEL_SHIFT              0
#define REG_WIFI_I2V_INRES_SEL_MASK               (0x07 << REG_WIFI_I2V_INRES_SEL_SHIFT)
#define REG_WIFI_I2V_INRES_SEL(n)                 BITFIELD_VAL(REG_WIFI_I2V_INRES_SEL, n)

//WFRF_REG_022A
#define REG_WIFI_RXGAIN2_0_ADC_RIN_CSEL_SHIFT     11
#define REG_WIFI_RXGAIN2_0_ADC_RIN_CSEL_MASK      (0x1F << REG_WIFI_RXGAIN2_0_ADC_RIN_CSEL_SHIFT)
#define REG_WIFI_RXGAIN2_0_ADC_RIN_CSEL(n)        BITFIELD_VAL(REG_WIFI_RXGAIN2_0_ADC_RIN_CSEL, n)

//WFRF_REG_023B
#define REG_WIFI_RXGAIN3_0_I2V_CAP_SHIFT          0
#define REG_WIFI_RXGAIN3_0_I2V_CAP_MASK           (0xFF << REG_WIFI_RXGAIN3_0_I2V_CAP_SHIFT)
#define REG_WIFI_RXGAIN3_0_I2V_CAP(n)             BITFIELD_VAL(REG_WIFI_RXGAIN3_0_I2V_CAP, n)

//WFRF_REG_024C
#define REG_WIFI_RXGAIN4_0_SHIFT                  0
#define REG_WIFI_RXGAIN4_0_MASK                   (0x07 << REG_WIFI_RXGAIN4_0_SHIFT)
#define REG_WIFI_RXGAIN4_0(n)                     BITFIELD_VAL(REG_WIFI_RXGAIN4_0, n)

#define REG_WIFI_RXGAIN4_1_SHIFT                  3
#define REG_WIFI_RXGAIN4_1_MASK                   (0x07 << REG_WIFI_RXGAIN4_1_SHIFT)
#define REG_WIFI_RXGAIN4_1(n)                     BITFIELD_VAL(REG_WIFI_RXGAIN4_1, n)

#define REG_WIFI_RXGAIN4_10_SHIFT                 6
#define REG_WIFI_RXGAIN4_10_MASK                  (0x07 << REG_WIFI_RXGAIN4_10_SHIFT)
#define REG_WIFI_RXGAIN4_10(n)                    BITFIELD_VAL(REG_WIFI_RXGAIN4_10, n)

#define REG_WIFI_RXGAIN4_11_SHIFT                 9
#define REG_WIFI_RXGAIN4_11_MASK                  (0x07 << REG_WIFI_RXGAIN4_11_SHIFT)
#define REG_WIFI_RXGAIN4_11(n)                    BITFIELD_VAL(REG_WIFI_RXGAIN4_11, n)

#define REG_WIFI_RXGAIN4_12_SHIFT                 12
#define REG_WIFI_RXGAIN4_12_MASK                  (0x07 << REG_WIFI_RXGAIN4_12_SHIFT)
#define REG_WIFI_RXGAIN4_12(n)                    BITFIELD_VAL(REG_WIFI_RXGAIN4_12, n)

//WFRF_REG_024D
#define REG_WIFI_RXGAIN4_13_SHIFT                 0
#define REG_WIFI_RXGAIN4_13_MASK                  (0x07 << REG_WIFI_RXGAIN4_13_SHIFT)
#define REG_WIFI_RXGAIN4_13(n)                    BITFIELD_VAL(REG_WIFI_RXGAIN4_13, n)

#define REG_WIFI_RXGAIN4_14_SHIFT                 3
#define REG_WIFI_RXGAIN4_14_MASK                  (0x07 << REG_WIFI_RXGAIN4_14_SHIFT)
#define REG_WIFI_RXGAIN4_14(n)                    BITFIELD_VAL(REG_WIFI_RXGAIN4_14, n)

#define REG_WIFI_RXGAIN4_15_SHIFT                 6
#define REG_WIFI_RXGAIN4_15_MASK                  (0x07 << REG_WIFI_RXGAIN4_15_SHIFT)
#define REG_WIFI_RXGAIN4_15(n)                    BITFIELD_VAL(REG_WIFI_RXGAIN4_15, n)

#define REG_WIFI_RXGAIN4_16_SHIFT                 9
#define REG_WIFI_RXGAIN4_16_MASK                  (0x07 << REG_WIFI_RXGAIN4_16_SHIFT)
#define REG_WIFI_RXGAIN4_16(n)                    BITFIELD_VAL(REG_WIFI_RXGAIN4_16, n)

#define REG_WIFI_RXGAIN4_2_SHIFT                  12
#define REG_WIFI_RXGAIN4_2_MASK                   (0x07 << REG_WIFI_RXGAIN4_2_SHIFT)
#define REG_WIFI_RXGAIN4_2(n)                     BITFIELD_VAL(REG_WIFI_RXGAIN4_2, n)

//WFRF_REG_024E
#define REG_WIFI_RXGAIN4_3_SHIFT                  0
#define REG_WIFI_RXGAIN4_3_MASK                   (0x07 << REG_WIFI_RXGAIN4_3_SHIFT)
#define REG_WIFI_RXGAIN4_3(n)                     BITFIELD_VAL(REG_WIFI_RXGAIN4_3, n)

#define REG_WIFI_RXGAIN4_4_SHIFT                  3
#define REG_WIFI_RXGAIN4_4_MASK                   (0x07 << REG_WIFI_RXGAIN4_4_SHIFT)
#define REG_WIFI_RXGAIN4_4(n)                     BITFIELD_VAL(REG_WIFI_RXGAIN4_4, n)

#define REG_WIFI_RXGAIN4_5_SHIFT                  6
#define REG_WIFI_RXGAIN4_5_MASK                   (0x07 << REG_WIFI_RXGAIN4_5_SHIFT)
#define REG_WIFI_RXGAIN4_5(n)                     BITFIELD_VAL(REG_WIFI_RXGAIN4_5, n)

#define REG_WIFI_RXGAIN4_6_SHIFT                  9
#define REG_WIFI_RXGAIN4_6_MASK                   (0x07 << REG_WIFI_RXGAIN4_6_SHIFT)
#define REG_WIFI_RXGAIN4_6(n)                     BITFIELD_VAL(REG_WIFI_RXGAIN4_6, n)

#define REG_WIFI_RXGAIN4_7_SHIFT                  12
#define REG_WIFI_RXGAIN4_7_MASK                   (0x07 << REG_WIFI_RXGAIN4_7_SHIFT)
#define REG_WIFI_RXGAIN4_7(n)                     BITFIELD_VAL(REG_WIFI_RXGAIN4_7, n)

//WFRF_REG_024F
#define REG_WIFI_RXGAIN4_8_SHIFT                  0
#define REG_WIFI_RXGAIN4_8_MASK                   (0x07 << REG_WIFI_RXGAIN4_8_SHIFT)
#define REG_WIFI_RXGAIN4_8(n)                     BITFIELD_VAL(REG_WIFI_RXGAIN4_8, n)

#define REG_WIFI_RXGAIN4_9_SHIFT                  3
#define REG_WIFI_RXGAIN4_9_MASK                   (0x07 << REG_WIFI_RXGAIN4_9_SHIFT)
#define REG_WIFI_RXGAIN4_9(n)                     BITFIELD_VAL(REG_WIFI_RXGAIN4_9, n)

//WFRF_REG_0258
#define REG_WIFI_DAC_GAIN_CTRL_5G_SHIFT           0
#define REG_WIFI_DAC_GAIN_CTRL_5G_MASK            (0x07 << REG_WIFI_DAC_GAIN_CTRL_5G_SHIFT)
#define REG_WIFI_DAC_GAIN_CTRL_5G(n)              BITFIELD_VAL(REG_WIFI_DAC_GAIN_CTRL_5G, n)

#define REG_WIFI_DAC_OUT_RES_5G_SHIFT             3
#define REG_WIFI_DAC_OUT_RES_5G_MASK              (0x1FF << REG_WIFI_DAC_OUT_RES_5G_SHIFT)
#define REG_WIFI_DAC_OUT_RES_5G(n)                BITFIELD_VAL(REG_WIFI_DAC_OUT_RES_5G, n)

#define REG_WIFI_DAC_MIXER_BIAS_EN_5G             (1 << 12)

#define REG_WIFI_TMX_5G_MIX_GAIN_CTRL_SHIFT       13
#define REG_WIFI_TMX_5G_MIX_GAIN_CTRL_MASK        (0x07 << REG_WIFI_TMX_5G_MIX_GAIN_CTRL_SHIFT)
#define REG_WIFI_TMX_5G_MIX_GAIN_CTRL(n)          BITFIELD_VAL(REG_WIFI_TMX_5G_MIX_GAIN_CTRL, n)

//WFRF_REG_0260
#define REG_WIFI_PA_5G_PRE_GAIN_CTRL_SHIFT        0
#define REG_WIFI_PA_5G_PRE_GAIN_CTRL_MASK         (0x3F << REG_WIFI_PA_5G_PRE_GAIN_CTRL_SHIFT)
#define REG_WIFI_PA_5G_PRE_GAIN_CTRL(n)           BITFIELD_VAL(REG_WIFI_PA_5G_PRE_GAIN_CTRL, n)

#define REG_WIFI_PA_5G_DRV_GAIN_CTRL_SHIFT        6
#define REG_WIFI_PA_5G_DRV_GAIN_CTRL_MASK         (0xF << REG_WIFI_PA_5G_DRV_GAIN_CTRL_SHIFT)
#define REG_WIFI_PA_5G_DRV_GAIN_CTRL(n)           BITFIELD_VAL(REG_WIFI_PA_5G_DRV_GAIN_CTRL, n)

//WFRF_REG_0278
#define WIFI_PA_5G_VCAS_I_SEL_SHIFT               1
#define WIFI_PA_5G_VCAS_I_SEL_MASK                (0x1F << WIFI_PA_5G_VCAS_I_SEL_SHIFT)
#define WIFI_PA_5G_VCAS_I_SEL(n)                  BITFIELD_VAL(WIFI_PA_5G_VCAS_I_SEL, n)

#define WIFI_PA_5G_VCAS_I_SEL_DR                  (1 << 6)

//WFRF_REG_027F
#define REG_WIFI_DAC_GAIN_CTRL_2G_SHIFT           0
#define REG_WIFI_DAC_GAIN_CTRL_2G_MASK            (0x07 << REG_WIFI_DAC_GAIN_CTRL_2G_SHIFT)
#define REG_WIFI_DAC_GAIN_CTRL_2G(n)              BITFIELD_VAL(REG_WIFI_DAC_GAIN_CTRL_2G, n)

#define REG_WIFI_DAC_OUT_RES_2G_SHIFT             3
#define REG_WIFI_DAC_OUT_RES_2G_MASK              (0x1FF << REG_WIFI_DAC_OUT_RES_2G_SHIFT)
#define REG_WIFI_DAC_OUT_RES_2G(n)                BITFIELD_VAL(REG_WIFI_DAC_OUT_RES_2G, n)

#define REG_WIFI_DAC_MIXER_BIAS_EN_2G             (1 << 12)

#define REG_WIFI_PA_2G_PAD_GAIN_CTRL_SHIFT        13
#define REG_WIFI_PA_2G_PAD_GAIN_CTRL_MASK         (0x07 << REG_WIFI_PA_2G_PAD_GAIN_CTRL_SHIFT)
#define REG_WIFI_PA_2G_PAD_GAIN_CTRL(n)           BITFIELD_VAL(REG_WIFI_PA_2G_PAD_GAIN_CTRL, n)


//WFRF_REG_0287
#define REG_WIFI_PA_2G_PA_VCS_I_SEL_SHIFT         6
#define REG_WIFI_PA_2G_PA_VCS_I_SEL_MASK          (0x7F << REG_WIFI_PA_2G_PA_VCS_I_SEL_SHIFT)
#define REG_WIFI_PA_2G_PA_VCS_I_SEL(n)            BITFIELD_VAL(REG_WIFI_PA_2G_PA_VCS_I_SEL, n)

#define REG_WIFI_PA_SLICE_SEL_LEVEL_5_SHIFT       0
#define REG_WIFI_PA_SLICE_SEL_LEVEL_5_MASK        (0x3F << REG_WIFI_PA_SLICE_SEL_LEVEL_5_SHIFT)
#define REG_WIFI_PA_SLICE_SEL_LEVEL_5(n)          BITFIELD_VAL(REG_WIFI_PA_SLICE_SEL_LEVEL_5, n)


//WFRF_REG_02CD
#define REG_WIFI_LNA_2G_EN_DR                     (1 << 15)
#define REG_WIFI_LNA_2G_EN                        (1 << 14)
#define REG_WIFI_I2V_RSTB_DR                      (1 << 13)
#define REG_WIFI_I2V_RSTB                         (1 << 12)
#define REG_WIFI_I2V_PU_DR                        (1 << 11)
#define REG_WIFI_I2V_PU                           (1 << 10)
#define REG_WIFI_I2V_OP_RSTB_DR                   (1 << 9)
#define REG_WIFI_I2V_OP_RSTB                      (1 << 8)
#define REG_WIFI_DAC_PU_DR                        (1 << 7)
#define REG_WIFI_DAC_PU                           (1 << 6)
#define REG_WIFI_DAC_PRECHARGE_DR                 (1 << 5)
#define REG_WIFI_DAC_PRECHARGE                    (1 << 4)
#define REG_WIFI_ADC_RSTB_DR                      (1 << 3)
#define REG_WIFI_ADC_RSTB                         (1 << 2)
#define REG_WIFI_ADC_PU_DR                        (1 << 1)
#define REG_WIFI_ADC_PU                           (1 << 0)

//WFRF_REG_02CE
#define REG_WIFI_LNA_PU_LDO_DR                    (1 << 11)
#define REG_WIFI_LNA_PU_LDO                       (1 << 10)
#define REG_WIFI_LNA_MIX_PU_DR                    (1 << 7)
#define REG_WIFI_LNA_MIX_PU                       (1 << 6)

//WFRF_REG_02CF
#define REG_WIFI_PA_2G_PU_PA_LOW_DR               (1 << 11)
#define REG_WIFI_PA_2G_PU_PA_LOW                  (1 << 10)
#define REG_WIFI_PA_2G_PU_PA_HIGH_DR              (1 << 9)
#define REG_WIFI_PA_2G_PU_PA_HIGH                 (1 << 8)

//WFRF_REG_02D0
#define REG_WIFI_PA_5G_PU_PA_LOW_DR               (1 << 9)
#define REG_WIFI_PA_5G_PU_PA_LOW                  (1 << 8)
#define REG_WIFI_PA_5G_PU_PA_HIGH_DR              (1 << 7)
#define REG_WIFI_PA_5G_PU_PA_HIGH                 (1 << 6)

//WFRF_REG_02F5
#define REG_WIFI_TMX_2G_LDO_PRECHARGE             (1 << 0)
#define REG_WIFI_TMX_2G_LDO_PRECHARGE_DR          (1 << 1)

#define REG_WIFI_TMX_2G_PU                        (1 << 2)
#define REG_WIFI_TMX_2G_PU_DR                     (1 << 3)

#define REG_WIFI_TMX_5G_PRECHG_LDO                (1 << 4)
#define REG_WIFI_TMX_5G_PRECHG_LDO_DR             (1 << 5)

#define REG_WIFI_TMX_5G_PU                        (1 << 6)
#define REG_WIFI_TMX_5G_PU_DR                     (1 << 7)

//WFRF_REG_02F6
#define REG_WIFI_TIMING_BBPLL_CLK_ADC_EN_U_SHIFT  4
#define REG_WIFI_TIMING_BBPLL_CLK_ADC_EN_U_MASK   (0xFF << REG_WIFI_TIMING_BBPLL_CLK_ADC_EN_U_SHIFT)
#define REG_WIFI_TIMING_BBPLL_CLK_ADC_EN_U(n)     BITFIELD_VAL(REG_WIFI_TIMING_BBPLL_CLK_ADC_EN_U, n)

#define REG_BBPLL_CLK_ADC_EN                      (1 << 0)
#define REG_BBPLL_CLK_ADC_EN_DR                   (1 << 1)
#define REG_BBPLL_CLK_DAC_EN                      (1 << 2)
#define REG_BBPLL_CLK_DAC_EN_DR                   (1 << 3)

//WFRF_REG_02FC
#define REG_WIFI_RFADC_RSTN_DR                    (1 << 4)
#define REG_WIFI_RFADC_RSTN                       (1 << 3)

//WFRF_REG_0311
#define REG_DIG_WIFI_2G4_I2V_DCCAL_DAC_EN_DR      (1 << 3)
#define REG_DIG_WIFI_2G4_I2V_DCCAL_DAC_EN         (1 << 4)

//WFRF_REG_0312
#define REG_WIFI_2G4_I2V_DC_CAL_EN                (1 << 0)
#define REG_WIFI_5G_I2V_DC_CAL_EN                 (1 << 15)

//WFRF_REG_0315
#define REG_WIFI_ADC_DVDD_SAR_RC_SHIFT            10
#define REG_WIFI_ADC_DVDD_SAR_RC_MASK             (0x3F << REG_WIFI_ADC_DVDD_SAR_RC_SHIFT)
#define REG_WIFI_ADC_DVDD_SAR_RC(n)               BITFIELD_VAL(REG_WIFI_ADC_DVDD_SAR_RC, n)

#define REG_WIFI_ADC_DVDD_CLKGEN_RC_SHIFT         6
#define REG_WIFI_ADC_DVDD_CLKGEN_RC_MASK          (0x0F << REG_WIFI_ADC_DVDD_CLKGEN_RC_SHIFT)
#define REG_WIFI_ADC_DVDD_CLKGEN_RC(n)            BITFIELD_VAL(REG_WIFI_ADC_DVDD_CLKGEN_RC, n)

#define REG_WIFI_ADC_CLK_DLY_SHIFT                0
#define REG_WIFI_ADC_CLK_DLY_MASK                 (0x3F << REG_WIFI_ADC_CLK_DLY_SHIFT)
#define REG_WIFI_ADC_CLK_DLY(n)                   BITFIELD_VAL(REG_WIFI_ADC_CLK_DLY, n)

//WFRF_REG_0316
#define REG_WIFI_ADC_ISEL_OP1_SHIFT               7
#define REG_WIFI_ADC_ISEL_OP1_MASK                (0x1FF << REG_WIFI_ADC_ISEL_OP1_SHIFT)
#define REG_WIFI_ADC_ISEL_OP1(n)                  BITFIELD_VAL(REG_WIFI_ADC_ISEL_OP1, n)

#define REG_WIFI_ADC_IBIAS_OP1_SHIFT              2
#define REG_WIFI_ADC_IBIAS_OP1_MASK               (0x1F << REG_WIFI_ADC_IBIAS_OP1_SHIFT)
#define REG_WIFI_ADC_IBIAS_OP1(n)                 BITFIELD_VAL(REG_WIFI_ADC_IBIAS_OP1, n)

#define REG_WIFI_ADC_EN_RECV                      (1 << 1)
#define REG_WIFI_ADC_EN_DWA                       (1 << 0)

//WFRF_REG_0317
#define REG_WIFI_ADC_SAR_RSTB_MODE                (0x1 << 15)

#define REG_WIFI_ADC_SAR_DLY_SEL_SHIFT            13
#define REG_WIFI_ADC_SAR_DLY_SEL_MASK             (0x03 << REG_WIFI_ADC_SAR_DLY_SEL_SHIFT)
#define REG_WIFI_ADC_SAR_DLY_SEL(n)               BITFIELD_VAL(REG_WIFI_ADC_SAR_DLY_SEL, n)

#define REG_WIFI_ADC_RECV_ENRST_SDM               (0x1 << 12)

#define REG_WIFI_ADC_OP1_STB_SHIFT                3
#define REG_WIFI_ADC_OP1_STB_MASK                 (0x1FF << REG_WIFI_ADC_OP1_STB_SHIFT)
#define REG_WIFI_ADC_OP1_STB(n)                   BITFIELD_VAL(REG_WIFI_ADC_OP1_STB, n)

#define REG_WIFI_ADC_MDET_SHIFT                   0
#define REG_WIFI_ADC_MDET_MASK                    (0x07 << REG_WIFI_ADC_MDET_SHIFT)
#define REG_WIFI_ADC_MDET(n)                      BITFIELD_VAL(REG_WIFI_ADC_MDET, n)

//WFRF_REG_0318
#define REG_WIFI_ADC_SEL_SAR_INT_RSTB             (1 << 15)

#define REG_WIFI_ADC_SEL_DAC_IC_SHIFT             9
#define REG_WIFI_ADC_SEL_DAC_IC_MASK              (0x3F << REG_WIFI_ADC_SEL_DAC_IC_SHIFT)
#define REG_WIFI_ADC_SEL_DAC_IC(n)                BITFIELD_VAL(REG_WIFI_ADC_SEL_DAC_IC, n)

#define REG_WIFI_ADC_SEL_CORNER_SHIFT             1
#define REG_WIFI_ADC_SEL_CORNER_MASK              (0xFF << REG_WIFI_ADC_SEL_CORNER_SHIFT)
#define REG_WIFI_ADC_SEL_CORNER(n)                BITFIELD_VAL(REG_WIFI_ADC_SEL_CORNER, n)

#define REG_WIFI_ADC_SEL_CK                       (1 << 0)

//WFRF_REG_0319
#define REG_WIFI_ADC_VREF0P7_SHIFT                0
#define REG_WIFI_ADC_VREF0P7_MASK                 (0xF << REG_WIFI_ADC_VREF0P7_SHIFT)
#define REG_WIFI_ADC_VREF0P7(n)                   BITFIELD_VAL(REG_WIFI_ADC_VREF0P7, n)

//WFRF_REG_0320
#define REG_WIFI_LNA_PDT_PU                       (1 << 0)
#define REG_WIFI_LNA_PDT_PU_DR                    (1 << 1)
#define REG_WIFI_RX_LDO_PRECHG                    (1 << 2)
#define REG_WIFI_RX_LDO_PRECHG_DR                 (1 << 3)
#define REG_WIFI_RX_LDO_PU                        (1 << 4)
#define REG_WIFI_RX_LDO_PU_DR                     (1 << 5)
#define REG_WIFI_RX_PDT_PU                        (1 << 6)
#define REG_WIFI_RX_PDT_PU_DR                     (1 << 7)
#define REG_WIFI_LNA_PDT_RSTB_DR                  (1 << 8)
#define REG_WIFI_LNA_PDT_RSTB_PU                  (1 << 9)

//WFRF_REG_0356
#define REG_WIFI_DPD_2G_EN                        (1 << 15)

//WFRF_REG_0357
#define REG_WIFI_DPD_DIV_VCTRL_SHIFT              13
#define REG_WIFI_DPD_DIV_VCTRL_MASK               (0x07 << REG_WIFI_DPD_DIV_VCTRL_SHIFT)
#define REG_WIFI_DPD_DIV_VCTRL(n)                 BITFIELD_VAL(REG_WIFI_DPD_DIV_VCTRL, n)

#define REG_WIFI_DPD_CAP_VSEL_SHIFT               11
#define REG_WIFI_DPD_CAP_VSEL_MASK                (0x03 << REG_WIFI_DPD_CAP_VSEL_SHIFT)
#define REG_WIFI_DPD_CAP_VSEL(n)                  BITFIELD_VAL(REG_WIFI_DPD_CAP_VSEL, n)

#define REG_WIFI_DPD_CAP_SEL_PRE_SHIFT            6
#define REG_WIFI_DPD_CAP_SEL_PRE_MASK             (0x1F << REG_WIFI_DPD_CAP_SEL_PRE_SHIFT)
#define REG_WIFI_DPD_CAP_SEL_PRE(n)               BITFIELD_VAL(REG_WIFI_DPD_CAP_SEL_PRE, n)

#define REG_WIFI_DPD_CAP_SEL_SHIFT                1
#define REG_WIFI_DPD_CAP_SEL_MASK                 (0x1F << REG_WIFI_DPD_CAP_SEL_SHIFT)
#define REG_WIFI_DPD_CAP_SEL(n)                   BITFIELD_VAL(REG_WIFI_DPD_CAP_SEL, n)

#define REG_WIFI_DPD_5G_EN                        (1 << 0)

//WFRF_REG_0358
#define REG_WIFI_DPD_PU_MUX_LDO                   (1 << 12)
#define REG_WIFI_DPD_PU_LDO                       (1 << 11)
#define REG_WIFI_DPD_PU                           (1 << 10)

#define REG_WIFI_DPD_IP_BIAS_P_SHIFT              4
#define REG_WIFI_DPD_IP_BIAS_P_MASK               (0x0F << REG_WIFI_DPD_IP_BIAS_P_SHIFT)
#define REG_WIFI_DPD_IP_BIAS_P(n)                 BITFIELD_VAL(REG_WIFI_DPD_IP_BIAS_P, n)

#define REG_WIFI_DPD_IP_BIAS_SHIFT                0
#define REG_WIFI_DPD_IP_BIAS_MASK                 (0x0F << REG_WIFI_DPD_IP_BIAS_SHIFT)
#define REG_WIFI_DPD_IP_BIAS(n)                   BITFIELD_VAL(REG_WIFI_DPD_IP_BIAS, n)

//WFRF_REG_0359
#define REG_WIFI_I2V_OP_ISEL_3RD_SHIFT            11
#define REG_WIFI_I2V_OP_ISEL_3RD_MASK             (0x03 << REG_WIFI_I2V_OP_ISEL_3RD_SHIFT)
#define REG_WIFI_I2V_OP_ISEL_3RD(n)               BITFIELD_VAL(REG_WIFI_I2V_OP_ISEL_3RD, n)

#define REG_WIFI_I2V_OP_ISEL_2ND_SHIFT            9
#define REG_WIFI_I2V_OP_ISEL_2ND_MASK             (0x03 << REG_WIFI_I2V_OP_ISEL_2ND_SHIFT)
#define REG_WIFI_I2V_OP_ISEL_2ND(n)               BITFIELD_VAL(REG_WIFI_I2V_OP_ISEL_2ND, n)

#define REG_WIFI_I2V_OP_ISEL_1ST_SHIFT            7
#define REG_WIFI_I2V_OP_ISEL_1ST_MASK             (0x03 << REG_WIFI_I2V_OP_ISEL_1ST_SHIFT)
#define REG_WIFI_I2V_OP_ISEL_1ST(n)               BITFIELD_VAL(REG_WIFI_I2V_OP_ISEL_1ST, n)

#define REG_WIFI_I2V_DCCAL_RANGE_SHIFT            5
#define REG_WIFI_I2V_DCCAL_RANGE_MASK             (0x03 << REG_WIFI_I2V_DCCAL_RANGE_SHIFT)
#define REG_WIFI_I2V_DCCAL_RANGE(n)               BITFIELD_VAL(REG_WIFI_I2V_DCCAL_RANGE, n)

#define REG_WIFI_DPD_VRES_SHIFT                   3
#define REG_WIFI_DPD_VRES_MASK                    (0x03 << REG_WIFI_DPD_VRES_SHIFT)
#define REG_WIFI_DPD_VRES(n)                      BITFIELD_VAL(REG_WIFI_DPD_VRES, n)

#define REG_WIFI_DPD_SEL_VCM_SHIFT                1
#define REG_WIFI_DPD_SEL_VCM_MASK                 (0x03 << REG_WIFI_DPD_SEL_VCM_SHIFT)
#define REG_WIFI_DPD_SEL_VCM(n)                   BITFIELD_VAL(REG_WIFI_DPD_SEL_VCM, n)

//WFRF_REG_035A
#define REG_WIFI_LNA_2G_BIASP_SEL_SHIFT           12
#define REG_WIFI_LNA_2G_BIASP_SEL_MASK            (0x07 << REG_WIFI_LNA_2G_BIASP_SEL_SHIFT)
#define REG_WIFI_LNA_2G_BIASP_SEL(n)              BITFIELD_VAL(REG_WIFI_LNA_2G_BIASP_SEL, n)

#define REG_WIFI_I2V_TRX_LOOP_SEL_SHIFT           10
#define REG_WIFI_I2V_TRX_LOOP_SEL_MASK            (0x03 << REG_WIFI_I2V_TRX_LOOP_SEL_SHIFT)
#define REG_WIFI_I2V_TRX_LOOP_SEL(n)              BITFIELD_VAL(REG_WIFI_I2V_TRX_LOOP_SEL, n)

#define REG_WIFI_I2V_TEST_EN                      (0x1 << 9)

#define REG_WIFI_I2V_VCM_SHIFT                    5
#define REG_WIFI_I2V_VCM_MASK                     (0x0F << REG_WIFI_I2V_VCM_SHIFT)
#define REG_WIFI_I2V_VCM(n)                       BITFIELD_VAL(REG_WIFI_I2V_VCM, n)

#define REG_WIFI_I2V_SEL_IRDROP                   (0x1 << 4)

#define REG_WIFI_I2V_SEL_IBIAS_SHIFT              0
#define REG_WIFI_I2V_SEL_IBIAS_MASK               (0x0F << REG_WIFI_I2V_SEL_IBIAS_SHIFT)
#define REG_WIFI_I2V_SEL_IBIAS(n)                 BITFIELD_VAL(REG_WIFI_I2V_SEL_IBIAS, n)

//WFRF_REG_035E
#define REG_WIFI_PA_2G_PAD_CAP_IN_SHIFT           3
#define REG_WIFI_PA_2G_PAD_CAP_IN_MASK            (0x1F << REG_WIFI_PA_2G_PAD_CAP_IN_SHIFT)
#define REG_WIFI_PA_2G_PAD_CAP_IN(n)              BITFIELD_VAL(REG_WIFI_PA_2G_PAD_CAP_IN, n)

//WFRF_REG_0364
#define REG_WIFI_TSTBUF_SEL_VCM_SHIFT             10
#define REG_WIFI_TSTBUF_SEL_VCM_MASK              (0x07 << REG_WIFI_TSTBUF_SEL_VCM_SHIFT)
#define REG_WIFI_TSTBUF_SEL_VCM(n)                BITFIELD_VAL(REG_WIFI_TSTBUF_SEL_VCM, n)

#define REG_WIFI_TSTBUF_SEL_OUT                   (0x1 << 9)

#define REG_WIFI_TSTBUF_SEL_IN_Q_SHIFT            6
#define REG_WIFI_TSTBUF_SEL_IN_Q_MASK             (0x07 << REG_WIFI_TSTBUF_SEL_IN_Q_SHIFT)
#define REG_WIFI_TSTBUF_SEL_IN_Q(n)               BITFIELD_VAL(REG_WIFI_TSTBUF_SEL_IN_Q, n)

#define REG_WIFI_TSTBUF_SEL_IN_SHIFT              3
#define REG_WIFI_TSTBUF_SEL_IN_MASK               (0x07 << REG_WIFI_TSTBUF_SEL_IN_SHIFT)
#define REG_WIFI_TSTBUF_SEL_IN(n)                 BITFIELD_VAL(REG_WIFI_TSTBUF_SEL_IN, n)

#define REG_WIFI_TSTBUF_SEL_GAIN_SHIFT            0
#define REG_WIFI_TSTBUF_SEL_GAIN_MASK             (0x07 << REG_WIFI_TSTBUF_SEL_GAIN_SHIFT)
#define REG_WIFI_TSTBUF_SEL_GAIN(n)               BITFIELD_VAL(REG_WIFI_TSTBUF_SEL_GAIN, n)

//WFRF_REG_0381
#define REG_WIFI_PA_5G_PA_IN_CAP_SHIFT            5
#define REG_WIFI_PA_5G_PA_IN_CAP_MASK             (0x1F << REG_WIFI_PA_5G_PA_IN_CAP_SHIFT)
#define REG_WIFI_PA_5G_PA_IN_CAP(n)               BITFIELD_VAL(REG_WIFI_PA_5G_PA_IN_CAP, n)

//WFRF_REG_0383
#define REG_WIFI_RFPLL_RESET                      WFRF_REG_0383
#define REG_RFPLL_WIFI_SW_PU                      (1 << 5)

//WFRF_REG_039F
#define REG_WIFI_EN_RXCK_DR                       (1 << 3)
#define REG_WIFI_EN_RXCK                          (1 << 4)

//WFRF_REG_03A0
#define REG_DIG_WIFI_DCCAL_I_RESULT_SHIFT         0
#define REG_DIG_WIFI_DCCAL_I_RESULT_MASK          (0xFFF << REG_DIG_WIFI_DCCAL_I_RESULT_SHIFT)
#define REG_DIG_WIFI_DCCAL_I_RESULT(n)            BITFIELD_VAL(REG_DIG_WIFI_DCCAL_I_RESULT, n)
#define REG_DCCAL_OUT_VLD                         (1 << 12)

//WFRF_REG_03A1
#define REG_DIG_WIFI_DCCAL_Q_RESULT_SHIFT         0
#define REG_DIG_WIFI_DCCAL_Q_RESULT_MASK          (0xFFF << REG_DIG_WIFI_DCCAL_Q_RESULT_SHIFT)
#define REG_DIG_WIFI_DCCAL_Q_RESULT(n)            BITFIELD_VAL(REG_DIG_WIFI_DCCAL_Q_RESULT, n)

//WFRF_REG_03C3
#define I_TXDD_GAIN_SHIFT                         0
#define I_TXDD_GAIN_MASK                          (0x3FFF << I_TXDD_GAIN_SHIFT)
#define I_TXDD_GAIN(n)                            BITFIELD_VAL(I_TXDD_GAIN, n)

#define I_TXDD_GAIN_BYPASS                        (1 << 14)

//WFRF_REG_03F0
#define REG_DC_OFFSET_I_SHIFT                     0
#define REG_DC_OFFSET_I_MASK                      (0x1FFF << REG_DC_OFFSET_I_SHIFT)
#define REG_DC_OFFSET_I(n)                        BITFIELD_VAL(REG_DC_OFFSET_I, n)

//WFRF_REG_03F1
#define REG_DC_OFFSET_Q_SHIFT                     0
#define REG_DC_OFFSET_Q_MASK                      (0x1FFF << REG_DC_OFFSET_Q_SHIFT)
#define REG_DC_OFFSET_Q(n)                        BITFIELD_VAL(REG_DC_OFFSET_Q, n)

#define REG_DC_OFFSET_BYPASS_FIRST                (1 << 13)

#define REG_DC_OFFSET_BYPASS_LAST                 (1 << 14)

//WFRF_REG_03F2
#define REG_DCCAL_FIR_BYPASS                      (1 << 0)
#define REG_DCCAL_START                           (1 << 1)

#define REG_DCCAL_LENGTH_SHIFT                    2
#define REG_DCCAL_LENGTH_MASK                     (0x07 << REG_DCCAL_LENGTH_SHIFT)
#define REG_DCCAL_LENGTH(n)                       BITFIELD_VAL(REG_DCCAL_LENGTH, n)

#define REG_DCCAL_SIGNED_SEL                      (1 << 5)
#define REG_DCCAL_FSM_LOCK                        (1 << 6)
#define REG_DCCAL_EN                              (1 << 7)
#define REG_DCCAL_IIR_BYPASS                      (1 << 14)

//WFRF_REG_03F6
#define REG_DIG_WIFI_DAC_CAL_EN                   (1 << 8)
#define REG_DIG_WIFI_DAC_CAL_EN_DR                (1 << 7)
#define REG_DIG_WIFI_DAC_CAL_RST                  (1 << 6)
#define REG_DIG_WIFI_DAC_CAL_RST_DR               (1 << 5)
#define I_RF_DAC_DCALQ_DR                         (1 << 4)
#define I_RF_DAC_DCALI_DR                         (1 << 3)

#define I_RF_ADC_DOWNSAMPLE_MODE_RX_SHIFT         0
#define I_RF_ADC_DOWNSAMPLE_MODE_RX_MASK          (0x07 << I_RF_ADC_DOWNSAMPLE_MODE_RX_SHIFT)
#define I_RF_ADC_DOWNSAMPLE_MODE_RX(n)            BITFIELD_VAL(I_RF_ADC_DOWNSAMPLE_MODE_RX, n)

//WFRF_REG_03F9
#define I_RFADC_IQ_SWAP                           (1 << 2)
#define I_RF_DAC_UPSAMPLE_MODE_SHIFT              5
#define I_RF_DAC_UPSAMPLE_MODE_MASK               (0x07 << I_RF_DAC_UPSAMPLE_MODE_SHIFT)
#define I_RF_DAC_UPSAMPLE_MODE(n)                 BITFIELD_VAL(I_RF_DAC_UPSAMPLE_MODE, n)

// REG_3FD
#define I_RFDAC_DOUT_DR                           (1 << 0)
#define I_RFDAC_DOUT_I_REG_SHIFT                  1
#define I_RFDAC_DOUT_I_REG_MASK                   (0xFFF << I_RFDAC_DOUT_I_REG_SHIFT)
#define I_RFDAC_DOUT_I_REG(n)                     BITFIELD_VAL(I_RFDAC_DOUT_I_REG, n)

/*DIG REG ADDR*/
// dpd cali reg
// reg_0x72c03000
#define DIG_REG_CFG_DPD_TABLE_SW_WRITE_EN         (1 << 7)
#define DIG_REG_CFG_PATXGAIN_BYPASS               (1 << 19)
#define DIG_REG_CFG_TXPREAMPGAIN_BYPASS           (1 << 21)
#define DIG_REG_CFG_IQ_COMP_BYPASS                (1 << 23)
// reg_0x72c0301c
#define DIG_REG_CFG_TXPREAMPGAIN_VAL_SHIFT        0
#define DIG_REG_CFG_TXPREAMPGAIN_VAL_MASK         (0x1FFF << DIG_REG_CFG_TXPREAMPGAIN_VAL_SHIFT)
#define DIG_REG_CFG_TXPREAMPGAIN_VAL(n)           BITFIELD_VAL(DIG_REG_CFG_TXPREAMPGAIN_VAL, n)
// reg_0x72c03064
#define DIG_REG_CFG_DPD_COMP_EN                   (1 << 24)
// reg_0x72c03080
#define DIG_REG_CFG_DC_COMP_BYPASS                (1 << 22)
// reg_0x72c03088
#define DIG_REG_CFG_RX_MPIFREQ_DR                 (1 << 12)
#define DIG_REG_CFG_RX_MPIFREQ_DR_VAL             (1 << 13)
// reg_0x72c03108
#define DIG_REG_CFG_TXGAIN_COMP0_VAL_SHIFT        0
#define DIG_REG_CFG_TXGAIN_COMP0_VAL_MASK         (0x1FFF << DIG_REG_CFG_TXGAIN_COMP0_VAL_SHIFT)
#define DIG_REG_CFG_TXGAIN_COMP0_VAL(n)           BITFIELD_VAL(DIG_REG_CFG_TXGAIN_COMP0_VAL, n)

#define DIG_REG_CFG_TXGAIN_COMP0_DR               (1 << 13)
#define DIG_REG_CFG_TXGAIN_COMP0_BYPASS           (1 << 15)

#define DIG_REG_CFG_TXGAIN_COMP1_VAL_SHIFT        16
#define DIG_REG_CFG_TXGAIN_COMP1_VAL_MASK         (0x1FFF << DIG_REG_CFG_TXGAIN_COMP1_VAL_SHIFT)
#define DIG_REG_CFG_TXGAIN_COMP1_VAL(n)           BITFIELD_VAL(DIG_REG_CFG_TXGAIN_COMP1_VAL, n)

#define DIG_REG_CFG_TXGAIN_COMP1_BYPASS           (1 << 31)
// reg_0x72c0310c
#define DIG_REG_CFG_TXGAIN_COMP2_VAL_SHIFT        0
#define DIG_REG_CFG_TXGAIN_COMP2_VAL_MASK         (0x1FFF << DIG_REG_CFG_TXGAIN_COMP2_VAL_SHIFT)
#define DIG_REG_CFG_TXGAIN_COMP2_VAL(n)           BITFIELD_VAL(DIG_REG_CFG_TXGAIN_COMP2_VAL, n)

#define DIG_REG_CFG_TXGAIN_COMP2_BYPASS           (1 << 15)

#define DIG_REG_CFG_TXGAIN_COMP3_VAL_SHIFT        16
#define DIG_REG_CFG_TXGAIN_COMP3_VAL_MASK         (0x1FFF << DIG_REG_CFG_TXGAIN_COMP3_VAL_SHIFT)
#define DIG_REG_CFG_TXGAIN_COMP3_VAL(n)           BITFIELD_VAL(DIG_REG_CFG_TXGAIN_COMP3_VAL, n)

#define DIG_REG_CFG_TXGAIN_COMP3_DR               (1 << 29)
#define DIG_REG_CFG_TXGAIN_COMP3_BYPASS           (1 << 31)

// reg_0x72c03110
#define RF_TXRF_CLK_MODE_DR                       (1 << 21)
#define RF_TXRF_CLK_MODE                          (1 << 19)
// reg_0x72c03114
#define RF_RXRF_CLK_MODE_DR                       (1 << 21)
#define RF_RXRF_CLK_MODE                          (1 << 19)

// reg_0x72c03120
#define DIG_REG_CFG_DIG_TONE1_MODE_SHIFT          0
#define DIG_REG_CFG_DIG_TONE1_MODE_MASK           (0x03 << DIG_REG_CFG_DIG_TONE1_MODE_SHIFT)
#define DIG_REG_CFG_DIG_TONE1_MODE(n)             BITFIELD_VAL(DIG_REG_CFG_DIG_TONE1_MODE, n)

#define DIG_REG_CFG_DIG_TONE2_MODE_SHIFT          2
#define DIG_REG_CFG_DIG_TONE2_MODE_MASK           (0x03 << DIG_REG_CFG_DIG_TONE2_MODE_SHIFT)
#define DIG_REG_CFG_DIG_TONE2_MODE(n)             BITFIELD_VAL(DIG_REG_CFG_DIG_TONE2_MODE, n)

#define DIG_REG_CFG_DIG_TONE1_EN                  (1 << 4)
#define DIG_REG_CFG_DIG_TONE2_EN                  (1 << 5)
// reg_0x72c03128
#define DIG_REG_CFG_DIG_TONE1_FREQ_SHIFT          0
#define DIG_REG_CFG_DIG_TONE1_FREQ_MASK           (0x7FF << DIG_REG_CFG_DIG_TONE1_FREQ_SHIFT)
#define DIG_REG_CFG_DIG_TONE1_FREQ(n)             BITFIELD_VAL(DIG_REG_CFG_DIG_TONE1_FREQ, n)
// reg_0x72c03130
#define DIG_REG_CFG_DIG_TONE2_FREQ_SHIFT          0
#define DIG_REG_CFG_DIG_TONE2_FREQ_MASK           (0x7FF << DIG_REG_CFG_DIG_TONE2_FREQ_SHIFT)
#define DIG_REG_CFG_DIG_TONE2_FREQ(n)             BITFIELD_VAL(DIG_REG_CFG_DIG_TONE2_FREQ, n)
// reg_0x72c033b0
#define DIG_REG_CFG_HW_DPD_START                  (1 << 0)
#define DIG_REG_CFG_HW_DPD_EN                     (1 << 1)
#define DIG_REG_CFG_HW_DPD_STEP1_EN               (1 << 2)
#define DIG_REG_CFG_HW_DPD_DCCAL_EN               (1 << 4)
#define DIG_REG_CFG_HW_DPD_RESET_EN               (1 << 5)
#define DIG_REG_CFG_HW_DPD_MEM_PATH_EN            (1 << 6)
#define DIG_REG_CFG_HW_DPD_DUMP_EN                (1 << 7)

#define DIG_REG_CFG_HW_DPD_SMOOTH_ORDER_SHIFT     8
#define DIG_REG_CFG_HW_DPD_SMOOTH_ORDER_MASK      (0x7 << DIG_REG_CFG_HW_DPD_SMOOTH_ORDER_SHIFT)
#define DIG_REG_CFG_HW_DPD_SMOOTH_ORDER(n)        BITFIELD_VAL(DIG_REG_CFG_HW_DPD_SMOOTH_ORDER, n)

#define DIG_REG_CFG_HW_DPD_DUMP_DELAY_SHIFT       12
#define DIG_REG_CFG_HW_DPD_DUMP_DELAY_MASK        (0xFF << DIG_REG_CFG_HW_DPD_DUMP_DELAY_SHIFT)
#define DIG_REG_CFG_HW_DPD_DUMP_DELAY(n)          BITFIELD_VAL(DIG_REG_CFG_HW_DPD_DUMP_DELAY, n)
// reg_0x72c033b4

// reg_0x72c033b8
#define DIG_REG_CFG_DPD_TRIANGLE_SLOPE_SHIFT      0
#define DIG_REG_CFG_DPD_TRIANGLE_SLOPE_MASK       (0x3FFF << DIG_REG_CFG_DPD_TRIANGLE_SLOPE_SHIFT)
#define DIG_REG_CFG_DPD_TRIANGLE_SLOPE(n)         BITFIELD_VAL(DIG_REG_CFG_DPD_TRIANGLE_SLOPE, n)

#define DIG_REG_CFG_DPD_TRIANGLE_DUR_SHIFT        16
#define DIG_REG_CFG_DPD_TRIANGLE_DUR_MASK         (0xFFFF << DIG_REG_CFG_DPD_TRIANGLE_DUR_SHIFT)
#define DIG_REG_CFG_DPD_TRIANGLE_DUR(n)           BITFIELD_VAL(DIG_REG_CFG_DPD_TRIANGLE_DUR, n)
// reg_0x72c033c4
#define DIG_REG_CFG_HW_DPD_DUMP_METHOD            (1 << 16)

#define DIG_REG_CFG_HW_DPD_SEL_SEG_SHIFT          28
#define DIG_REG_CFG_HW_DPD_SEL_SEG_MASK           (0xF << DIG_REG_CFG_HW_DPD_SEL_SEG_SHIFT)
#define DIG_REG_CFG_HW_DPD_SEL_SEG(n)             BITFIELD_VAL(DIG_REG_CFG_HW_DPD_SEL_SEG, n)
// reg_0x72c033c8 ~ 0x72c033dc for dpd filter param

// specify two intervals, in which to find maxabs
// the two regs changes according to triangle duration
// reg_0x72c03474
#define DIG_REG_STATUS_HWDPD_DUMP_DONE            (1 << 18)
// reg_0x72c03484
#define DIG_REG_CFG_DPD_MAXPOINT0_LEFT_SHIFT      0
#define DIG_REG_CFG_DPD_MAXPOINT0_LEFT_MASK       (0xFFFF << DIG_REG_CFG_DPD_MAXPOINT0_LEFT_SHIFT)
#define DIG_REG_CFG_DPD_MAXPOINT0_LEFT(n)         BITFIELD_VAL(DIG_REG_CFG_DPD_MAXPOINT0_LEFT, n)

#define DIG_REG_CFG_DPD_MAXPOINT0_RIGHT_SHIFT     16
#define DIG_REG_CFG_DPD_MAXPOINT0_RIGHT_MASK      (0xFFFF << DIG_REG_CFG_DPD_MAXPOINT0_RIGHT_SHIFT)
#define DIG_REG_CFG_DPD_MAXPOINT0_RIGHT(n)        BITFIELD_VAL(DIG_REG_CFG_DPD_MAXPOINT0_RIGHT, n)
// reg_0x72c03488
#define DIG_REG_CFG_FORCE_TB                      (1 << 16)
// reg_0x72c0349c
#define DIG_REG_CFG_TPCGAIN_COMP_EN               (1 << 31)
// reg_0x72c034b0
#define DIG_REG_CFG_TXIQ_COMP_LEVEL0_SHIFT        0
#define DIG_REG_CFG_TXIQ_COMP_LEVEL0_MASK         (0xFFFFFF << DIG_REG_CFG_TXIQ_COMP_LEVEL0_SHIFT)
#define DIG_REG_CFG_TXIQ_COMP_LEVEL0(n)           BITFIELD_VAL(DIG_REG_CFG_TXIQ_COMP_LEVEL0, n)

#define DIG_REG_CFG_TPCGAIN_COMP_DR               (1 << 31)
// reg_0x72c034b4
#define DIG_REG_CFG_TXIQ_COMP_LEVEL1_SHIFT        0
#define DIG_REG_CFG_TXIQ_COMP_LEVEL1_MASK         (0xFFFFFF << DIG_REG_CFG_TXIQ_COMP_LEVEL1_SHIFT)
#define DIG_REG_CFG_TXIQ_COMP_LEVEL1(n)           BITFIELD_VAL(DIG_REG_CFG_TXIQ_COMP_LEVEL1, n)

#define DIG_REG_CFG_TPC_LEVEL_SHIFT               24
#define DIG_REG_CFG_TPC_LEVEL_MASK                (0x7 << DIG_REG_CFG_TPC_LEVEL_SHIFT)
#define DIG_REG_CFG_TPC_LEVEL(n)                  BITFIELD_VAL(DIG_REG_CFG_TPC_LEVEL, n)

#define DIG_REG_CFG_TPC_LEVEL_DR                  (1 << 27)
// reg_0x72c034b8
#define DIG_REG_CFG_TXIQ_COMP_LEVEL2_SHIFT        0
#define DIG_REG_CFG_TXIQ_COMP_LEVEL2_MASK         (0xFFFFFF << DIG_REG_CFG_TXIQ_COMP_LEVEL2_SHIFT)
#define DIG_REG_CFG_TXIQ_COMP_LEVEL2(n)           BITFIELD_VAL(DIG_REG_CFG_TXIQ_COMP_LEVEL2, n)
// reg_0x72c034bc
#define DIG_REG_CFG_TXIQ_COMP_LEVEL3_SHIFT        0
#define DIG_REG_CFG_TXIQ_COMP_LEVEL3_MASK         (0xFFFFFF << DIG_REG_CFG_TXIQ_COMP_LEVEL3_SHIFT)
#define DIG_REG_CFG_TXIQ_COMP_LEVEL3(n)           BITFIELD_VAL(DIG_REG_CFG_TXIQ_COMP_LEVEL3, n)
// reg_0x72c034c0
#define DIG_REG_CFG_TXIQ_COMP_LEVEL4_SHIFT        0
#define DIG_REG_CFG_TXIQ_COMP_LEVEL4_MASK         (0xFFFFFF << DIG_REG_CFG_TXIQ_COMP_LEVEL4_SHIFT)
#define DIG_REG_CFG_TXIQ_COMP_LEVEL4(n)           BITFIELD_VAL(DIG_REG_CFG_TXIQ_COMP_LEVEL4, n)
// reg_0x72c034c4
#define DIG_REG_CFG_TXIQ_COMP_LEVEL5_SHIFT        0
#define DIG_REG_CFG_TXIQ_COMP_LEVEL5_MASK         (0xFFFFFF << DIG_REG_CFG_TXIQ_COMP_LEVEL5_SHIFT)
#define DIG_REG_CFG_TXIQ_COMP_LEVEL5(n)           BITFIELD_VAL(DIG_REG_CFG_TXIQ_COMP_LEVEL5, n)
// reg_0x72c034c8
#define DIG_REG_CFG_TXDC_COMP_LEVEL0_SHIFT        0
#define DIG_REG_CFG_TXDC_COMP_LEVEL0_MASK         (0xFFFFFF << DIG_REG_CFG_TXDC_COMP_LEVEL0_SHIFT)
#define DIG_REG_CFG_TXDC_COMP_LEVEL0(n)           BITFIELD_VAL(DIG_REG_CFG_TXDC_COMP_LEVEL0, n)
// reg_0x72c034cc
#define DIG_REG_CFG_TXDC_COMP_LEVEL1_SHIFT        0
#define DIG_REG_CFG_TXDC_COMP_LEVEL1_MASK         (0xFFFFFF << DIG_REG_CFG_TXDC_COMP_LEVEL1_SHIFT)
#define DIG_REG_CFG_TXDC_COMP_LEVEL1(n)           BITFIELD_VAL(DIG_REG_CFG_TXDC_COMP_LEVEL1, n)
// reg_0x72c034d0
#define DIG_REG_CFG_TXDC_COMP_LEVEL2_SHIFT        0
#define DIG_REG_CFG_TXDC_COMP_LEVEL2_MASK         (0xFFFFFF << DIG_REG_CFG_TXDC_COMP_LEVEL2_SHIFT)
#define DIG_REG_CFG_TXDC_COMP_LEVEL2(n)           BITFIELD_VAL(DIG_REG_CFG_TXDC_COMP_LEVEL2, n)
// reg_0x72c034d4
#define DIG_REG_CFG_TXDC_COMP_LEVEL3_SHIFT        0
#define DIG_REG_CFG_TXDC_COMP_LEVEL3_MASK         (0xFFFFFF << DIG_REG_CFG_TXDC_COMP_LEVEL3_SHIFT)
#define DIG_REG_CFG_TXDC_COMP_LEVEL3(n)           BITFIELD_VAL(DIG_REG_CFG_TXDC_COMP_LEVEL3, n)
// reg_0x72c034d8
#define DIG_REG_CFG_TXDC_COMP_LEVEL4_SHIFT        0
#define DIG_REG_CFG_TXDC_COMP_LEVEL4_MASK         (0xFFFFFF << DIG_REG_CFG_TXDC_COMP_LEVEL4_SHIFT)
#define DIG_REG_CFG_TXDC_COMP_LEVEL4(n)           BITFIELD_VAL(DIG_REG_CFG_TXDC_COMP_LEVEL4, n)
// reg_0x72c034dc
#define DIG_REG_CFG_TXDC_COMP_LEVEL5_SHIFT        0
#define DIG_REG_CFG_TXDC_COMP_LEVEL5_MASK         (0xFFFFFF << DIG_REG_CFG_TXDC_COMP_LEVEL5_SHIFT)
#define DIG_REG_CFG_TXDC_COMP_LEVEL5(n)           BITFIELD_VAL(DIG_REG_CFG_TXDC_COMP_LEVEL5, n)
// reg_0x72c034ec
#define DIG_REG_CFG_GAIN_LIN_SHIFT                0
#define DIG_REG_CFG_GAIN_LIN_MASK                 (0xFF << DIG_REG_CFG_GAIN_LIN_SHIFT)
#define DIG_REG_CFG_GAIN_LIN(n)                   BITFIELD_VAL(DIG_REG_CFG_GAIN_LIN, n)

#define DIG_REG_CFG_GAIN_6DB_SHIFT                8
#define DIG_REG_CFG_GAIN_6DB_MASK                 (0xFF << DIG_REG_CFG_GAIN_6DB_SHIFT)
#define DIG_REG_CFG_GAIN_6DB(n)                   BITFIELD_VAL(DIG_REG_CFG_GAIN_6DB, n)

// reg_0x72c03e64
#define DIG_REG_CFG_RXDC_COMP_LEVEL_DR            (1 << 29)
#define DIG_REG_CFG_RXDC_COMP_LEVEL_SHIFT        24
#define DIG_REG_CFG_RXDC_COMP_LEVEL_MASK          (0x1F << DIG_REG_CFG_RXDC_COMP_LEVEL_SHIFT)
#define DIG_REG_CFG_RXDC_COMP_LEVEL(n)            BITFIELD_VAL(DIG_REG_CFG_RXDC_COMP_LEVEL, n)
//reg_0x72c09004
#define DIG_REG_CFG_RXDC_COMP_TRIGGER             (1 << 31)
// reg_0x72c0b004
#define DIG_REG_CFG_RX_PATH_EN                    (1 << 0)
// reg_0x72c0b390
#define DIG_REG_CFG_AGC_FSM_RESET                 (1 << 12)
// reg_0x72c0b600
#define DIG_REG_CFG_TX_LOOP_TIMES_SHIFT           0
#define DIG_REG_CFG_TX_LOOP_TIMES_MASK            (0xFFFF << DIG_REG_CFG_TX_LOOP_TIMES_SHIFT)
#define DIG_REG_CFG_TX_LOOP_TIMES(n)              BITFIELD_VAL(DIG_REG_CFG_TX_LOOP_TIMES, n)

#define DIG_REG_CFG_TX_SOFT_RESET_EN              (1 << 17)

#define DIG_REG_CFG_SRAM0_SEL_MODE_SHIFT          18
#define DIG_REG_CFG_SRAM0_SEL_MODE_MASK           (0x07 << DIG_REG_CFG_SRAM0_SEL_MODE_SHIFT)
#define DIG_REG_CFG_SRAM0_SEL_MODE(n)             BITFIELD_VAL(DIG_REG_CFG_SRAM0_SEL_MODE, n)

#define DIG_REG_CFG_SRAM1_SEL_MODE_SHIFT          21
#define DIG_REG_CFG_SRAM1_SEL_MODE_MASK           (0x07 << DIG_REG_CFG_SRAM1_SEL_MODE_SHIFT)
#define DIG_REG_CFG_SRAM1_SEL_MODE(n)             BITFIELD_VAL(DIG_REG_CFG_SRAM1_SEL_MODE, n)

#define DIG_REG_CFG_SRAM2_SEL_MODE_SHIFT          24
#define DIG_REG_CFG_SRAM2_SEL_MODE_MASK           (0x07 << DIG_REG_CFG_SRAM2_SEL_MODE_SHIFT)
#define DIG_REG_CFG_SRAM2_SEL_MODE(n)             BITFIELD_VAL(DIG_REG_CFG_SRAM2_SEL_MODE, n)

#define DIG_REG_CFG_SRAM3_SEL_MODE_SHIFT          27
#define DIG_REG_CFG_SRAM3_SEL_MODE_MASK           (0x07 << DIG_REG_CFG_SRAM3_SEL_MODE_SHIFT)
#define DIG_REG_CFG_SRAM3_SEL_MODE(n)             BITFIELD_VAL(DIG_REG_CFG_SRAM3_SEL_MODE, n)

#define DIG_REG_CFG_TX_DIV_SHIFT                  30
#define DIG_REG_CFG_TX_DIV_MASK                   (0x03 << DIG_REG_CFG_TX_DIV_SHIFT)
#define DIG_REG_CFG_TX_DIV(n)                     BITFIELD_VAL(DIG_REG_CFG_TX_DIV, n)
// reg_0x72c0b604
#define DIG_REG_CFG_RX_EN                         (1 << 0)

#define DIG_REG_CFG_RX_SEL_MODE_SHIFT             1
#define DIG_REG_CFG_RX_SEL_MODE_MASK              (0x03 << DIG_REG_CFG_RX_SEL_MODE_SHIFT)
#define DIG_REG_CFG_RX_SEL_MODE(n)                BITFIELD_VAL(DIG_REG_CFG_RX_SEL_MODE, n)

#define DIG_REG_CFG_RX_SOFT_RESET_EN              (1 << 3)

#define DIG_REG_CFG_RX_SEL_DATA_SHIFT             4
#define DIG_REG_CFG_RX_SEL_DATA_MASK              (0x07 << DIG_REG_CFG_RX_SEL_DATA_SHIFT)
#define DIG_REG_CFG_RX_SEL_DATA(n)                BITFIELD_VAL(DIG_REG_CFG_RX_SEL_DATA, n)

#define DIG_REG_CFG_RX_DIV_VAL_SHIFT              7
#define DIG_REG_CFG_RX_DIV_VAL_MASK               (0x07 << DIG_REG_CFG_RX_DIV_VAL_SHIFT)
#define DIG_REG_CFG_RX_DIV_VAL(n)                 BITFIELD_VAL(DIG_REG_CFG_RX_DIV_VAL, n)

#define DIG_REG_CFG_RX_OFDM_EN                    (1 << 14)
#define DIG_REG_CFG_RX_DSSS_EN                    (1 << 15)
#define DIG_REG_CFG_RX_DUMP_MEM_EN                (1 << 16)

#define DIG_REG_CFG_TX_SEL_MEM_SHIFT              18
#define DIG_REG_CFG_TX_SEL_MEM_MASK               (0x03 << DIG_REG_CFG_TX_SEL_MEM_SHIFT)
#define DIG_REG_CFG_TX_SEL_MEM(n)                 BITFIELD_VAL(DIG_REG_CFG_TX_SEL_MEM, n)

#define DIG_REG_CFG_RX_SEL_MEM_SHIFT              20
#define DIG_REG_CFG_RX_SEL_MEM_MASK               (0x03 << DIG_REG_CFG_RX_SEL_MEM_SHIFT)
#define DIG_REG_CFG_RX_SEL_MEM(n)                 BITFIELD_VAL(DIG_REG_CFG_RX_SEL_MEM, n)

#define DIG_REG_CFG_RX_DUMP_END_REQ_EN            (1 << 22)
#define DIG_REG_CFG_TX_EN                         (1 << 23)
#define DIG_REG_CFG_RX_DUMP_SRAM_EN               (1 << 24)
#define DIG_REG_CFG_RX_DUMP_80M_EN                (1 << 25)
#define DIG_REG_CFG_RX_MODE2_SEL_TRIG             (1 << 26)
#define DIG_REG_CFG_RX_MODE2_LOC_EN               (1 << 27)
// reg_0x72c0b60c
#define DIG_REG_CFG_RX_DUMP_DCCAL_EN              (1 << 0)

#define DIG_REG_CFG_RX_DUMP_DCCAL_LEN_SHIFT       1
#define DIG_REG_CFG_RX_DUMP_DCCAL_LEN_MASK        (0x3 << DIG_REG_CFG_RX_DUMP_DCCAL_LEN_SHIFT)
#define DIG_REG_CFG_RX_DUMP_DCCAL_LEN(n)          BITFIELD_VAL(DIG_REG_CFG_RX_DUMP_DCCAL_LEN, n)

#define DIG_REG_CFG_RX_DUMP_DCCOMP_EN             (1 << 3)
#define DIG_REG_CFG_RX_DUMP_FIR_EN                (1 << 4)
#define DIG_REG_CFG_RX_DUMP_IIR_EN                (1 << 5)
#define DIG_REG_CFG_RX_DUMP_SRAM_IQ_SPLIT         (1 << 6)

#define DIG_REG_CFG_RX_DUMP_DS_SEL_SHIFT          7
#define DIG_REG_CFG_RX_DUMP_DS_SEL_MASK           (0x7 << DIG_REG_CFG_RX_DUMP_DS_SEL_SHIFT)
#define DIG_REG_CFG_RX_DUMP_DS_SEL(n)             BITFIELD_VAL(DIG_REG_CFG_RX_DUMP_DS_SEL, n)

#define DIG_REG_CFG_RX_DELETE_OFFSET_SHIFT        10
#define DIG_REG_CFG_RX_DELETE_OFFSET_MASK         (0x3FFFF << DIG_REG_CFG_RX_DELETE_OFFSET_SHIFT)
#define DIG_REG_CFG_RX_DELETE_OFFSET(n)           BITFIELD_VAL(DIG_REG_CFG_RX_DELETE_OFFSET, n)
// reg_0x72c0b610
#define DIG_REG_CFG_TX_MEM_START_ADDR_SHIFT       0
#define DIG_REG_CFG_TX_MEM_START_ADDR_MASK        (0x1FFFF << DIG_REG_CFG_TX_MEM_START_ADDR_SHIFT)
#define DIG_REG_CFG_TX_MEM_START_ADDR(n)          BITFIELD_VAL(DIG_REG_CFG_TX_MEM_START_ADDR, n)
// reg_0x72c0b614
#define DIG_REG_CFG_TX_MEM_END_ADDR_SHIFT         0
#define DIG_REG_CFG_TX_MEM_END_ADDR_MASK          (0x1FFFF << DIG_REG_CFG_TX_MEM_END_ADDR_SHIFT)
#define DIG_REG_CFG_TX_MEM_END_ADDR(n)            BITFIELD_VAL(DIG_REG_CFG_TX_MEM_END_ADDR, n)
// reg_0x72c0b618
#define DIG_REG_CFG_RX_MEM_START_ADDR_SHIFT       0
#define DIG_REG_CFG_RX_MEM_START_ADDR_MASK        (0x1FFFF << DIG_REG_CFG_RX_MEM_START_ADDR_SHIFT)
#define DIG_REG_CFG_RX_MEM_START_ADDR(n)          BITFIELD_VAL(DIG_REG_CFG_RX_MEM_START_ADDR, n)
// reg_0x72c0b61C
#define DIG_REG_CFG_RX_MEM_END_ADDR_SHIFT         0
#define DIG_REG_CFG_RX_MEM_END_ADDR_MASK          (0x1FFFF << DIG_REG_CFG_RX_MEM_END_ADDR_SHIFT)
#define DIG_REG_CFG_RX_MEM_END_ADDR(n)            BITFIELD_VAL(DIG_REG_CFG_RX_MEM_END_ADDR, n)
// reg_0x72c0b620
#define DIG_REG_CFG_RX_MEM_QSTART_ADDR_SHIFT      0
#define DIG_REG_CFG_RX_MEM_QSTART_ADDR_MASK       (0x1FFFF << DIG_REG_CFG_RX_MEM_QSTART_ADDR_SHIFT)
#define DIG_REG_CFG_RX_MEM_QSTART_ADDR(n)         BITFIELD_VAL(DIG_REG_CFG_RX_MEM_QSTART_ADDR, n)
// reg_0x72c0b624
#define DIG_REG_CFG_RX_MEM_QEND_ADDR_SHIFT        0
#define DIG_REG_CFG_RX_MEM_QEND_ADDR_MASK         (0x1FFFF << DIG_REG_CFG_RX_MEM_QEND_ADDR_SHIFT)
#define DIG_REG_CFG_RX_MEM_QEND_ADDR(n)           BITFIELD_VAL(DIG_REG_CFG_RX_MEM_QEND_ADDR, n)
// reg_0x72c0b640
#define DIG_REG_STATUS_TX_DONE                    (1 << 0)

#define DIG_REG_STATUS_TX_SHIFT                   1
#define DIG_REG_STATUS_TX_MASK                    (0x03 << DIG_REG_STATUS_TX_SHIFT)
#define DIG_REG_STATUS_TX(n)                      BITFIELD_VAL(DIG_REG_STATUS_TX, n)

#define DIG_REG_STATUS_RX_DONE                    (1 << 3)

#define DIG_REG_STATUS_RX_SHIFT                   4
#define DIG_REG_STATUS_RX_MASK                    (0x0F << DIG_REG_STATUS_RX_SHIFT)
#define DIG_REG_STATUS_RX(n)                      BITFIELD_VAL(DIG_REG_STATUS_RX, n)

#define DIG_REG_STATUS_RX_DUMP_SRAM_FINISH        (1 << 11)

#define DIG_REG_STATUS_RX_BLOCK_ACC_SHIFT         14
#define DIG_REG_STATUS_RX_BLOCK_ACC_MASK          (0x03 << DIG_REG_STATUS_RX_BLOCK_ACC_SHIFT)
#define DIG_REG_STATUS_RX_BLOCK_ACC(n)            BITFIELD_VAL(DIG_REG_STATUS_RX_BLOCK_ACC, n)
// reg_0x72c0b644
#define DIG_REG_RES_RXDC_CAL_I_SHIFT              6
#define DIG_REG_RES_RXDC_CAL_I_MASK               (0x1FFF << DIG_REG_RES_RXDC_CAL_I_SHIFT)
#define DIG_REG_RES_RXDC_CAL_I(n)                 BITFIELD_VAL(DIG_REG_RES_RXDC_CAL_I, n)

#define DIG_REG_RES_RXDC_CAL_Q_SHIFT              19
#define DIG_REG_RES_RXDC_CAL_Q_MASK               (0x1FFF << DIG_REG_RES_RXDC_CAL_Q_SHIFT)
#define DIG_REG_RES_RXDC_CAL_Q(n)                 BITFIELD_VAL(DIG_REG_RES_RXDC_CAL_Q, n)
// reg_0x72c0b648
#define DIG_REG_STATUS_TX_MEM_CURADDR_SHIFT       0
#define DIG_REG_STATUS_TX_MEM_CURADDR_MASK        (0xFFFFFFFF << DIG_REG_STATUS_TX_MEM_CURADDR_SHIFT)
#define DIG_REG_STATUS_TX_MEM_CURADDR(n)          BITFIELD_VAL(DIG_REG_STATUS_TX_MEM_CURADDR, n)
// reg_0x72c0b64C
#define DIG_REG_STATUS_RX_DUMP_SRAM_CURADDR_SHIFT 0
#define DIG_REG_STATUS_RX_DUMP_SRAM_CURADDR_MASK  (0x1FFFF << DIG_REG_STATUS_RX_DUMP_SRAM_CURADDR_SHIFT)
#define DIG_REG_STATUS_RX_DUMP_SRAM_CURADDR(n)    BITFIELD_VAL(DIG_REG_STATUS_RX_DUMP_SRAM_CURADDR, n)
// reg_0x72c0b6a8
#define DIG_REG_CFG_RX_BLOCKACC_NUMS_SHIFT        18
#define DIG_REG_CFG_RX_BLOCKACC_NUMS_MASK         (0x1FF << DIG_REG_CFG_RX_BLOCKACC_NUMS_SHIFT)
#define DIG_REG_CFG_RX_BLOCKACC_NUMS(n)           BITFIELD_VAL(DIG_REG_CFG_RX_BLOCKACC_NUMS, n)

#define DIG_REG_CFG_RX_BLOCKACC_EN                (1 << 27)
// reg_0x72c0b6e8
#define DIG_REG_CFG_RX_GAIN_RANGE0_L_SHIFT        0
#define DIG_REG_CFG_RX_GAIN_RANGE0_L_MASK         (0x3F << DIG_REG_CFG_RX_GAIN_RANGE0_L_SHIFT)
#define DIG_REG_CFG_RX_GAIN_RANGE0_L(n)           BITFIELD_VAL(DIG_REG_CFG_RX_GAIN_RANGE0_L, n)

#define DIG_REG_CFG_RX_GAIN_RANGE0_H_SHIFT        6
#define DIG_REG_CFG_RX_GAIN_RANGE0_H_MASK         (0x3F << DIG_REG_CFG_RX_GAIN_RANGE0_H_SHIFT)
#define DIG_REG_CFG_RX_GAIN_RANGE0_H(n)           BITFIELD_VAL(DIG_REG_CFG_RX_GAIN_RANGE0_H, n)

#define DIG_REG_CFG_RX_GAIN_RANGE1_L_SHIFT        12
#define DIG_REG_CFG_RX_GAIN_RANGE1_L_MASK         (0x3F << DIG_REG_CFG_RX_GAIN_RANGE1_L_SHIFT)
#define DIG_REG_CFG_RX_GAIN_RANGE1_L(n)           BITFIELD_VAL(DIG_REG_CFG_RX_GAIN_RANGE1_L, n)

#define DIG_REG_CFG_RX_GAIN_RANGE1_H_SHIFT        18
#define DIG_REG_CFG_RX_GAIN_RANGE1_H_MASK         (0x3F << DIG_REG_CFG_RX_GAIN_RANGE1_H_SHIFT)
#define DIG_REG_CFG_RX_GAIN_RANGE1_H(n)           BITFIELD_VAL(DIG_REG_CFG_RX_GAIN_RANGE1_H, n)

#define DIG_REG_CFG_EXT_LNA_EN_INV                (1 << 24)
#define DIG_REG_CFG_EXT_LNA_EN                    (1 << 25)
#define DIG_REG_CFG_EXT_LNA_EN_DR                 (1 << 26)

// reg_0x72c0b6ec
#define DIG_REG_CFG_RX_GAIN_RANGE2_L_SHIFT        0
#define DIG_REG_CFG_RX_GAIN_RANGE2_L_MASK         (0x3F << DIG_REG_CFG_RX_GAIN_RANGE2_L_SHIFT)
#define DIG_REG_CFG_RX_GAIN_RANGE2_L(n)           BITFIELD_VAL(DIG_REG_CFG_RX_GAIN_RANGE2_L, n)

#define DIG_REG_CFG_RX_GAIN_RANGE2_H_SHIFT        6
#define DIG_REG_CFG_RX_GAIN_RANGE2_H_MASK         (0x3F << DIG_REG_CFG_RX_GAIN_RANGE2_H_SHIFT)
#define DIG_REG_CFG_RX_GAIN_RANGE2_H(n)           BITFIELD_VAL(DIG_REG_CFG_RX_GAIN_RANGE2_H, n)

#define DIG_REG_CFG_RX_GAIN_RANGE3_L_SHIFT        12
#define DIG_REG_CFG_RX_GAIN_RANGE3_L_MASK         (0x3F << DIG_REG_CFG_RX_GAIN_RANGE3_L_SHIFT)
#define DIG_REG_CFG_RX_GAIN_RANGE3_L(n)           BITFIELD_VAL(DIG_REG_CFG_RX_GAIN_RANGE3_L, n)

#define DIG_REG_CFG_RX_GAIN_RANGE3_H_SHIFT        18
#define DIG_REG_CFG_RX_GAIN_RANGE3_H_MASK         (0x3F << DIG_REG_CFG_RX_GAIN_RANGE3_H_SHIFT)
#define DIG_REG_CFG_RX_GAIN_RANGE3_H(n)           BITFIELD_VAL(DIG_REG_CFG_RX_GAIN_RANGE3_H, n)

#define DIG_REG_CFG_EXT_LNA_FEM_SEL_SHIFT         24
#define DIG_REG_CFG_EXT_LNA_FEM_SEL_MASK          (0x07 << DIG_REG_CFG_EXT_LNA_FEM_SEL_SHIFT)
#define DIG_REG_CFG_EXT_LNA_FEM_SEL(n)            BITFIELD_VAL(DIG_REG_CFG_EXT_LNA_FEM_SEL, n)

// reg_0x72c0b710
#define DIG_REG_CFG_TX_DC_ACCL_EN                 (1 << 0)

#define DIG_REG_CFG_TX_DC_ACCL_LEN_SHIFT          1
#define DIG_REG_CFG_TX_DC_ACCL_LEN_MASK           (0x1FFF << DIG_REG_CFG_TX_DC_ACCL_LEN_SHIFT)
#define DIG_REG_CFG_TX_DC_ACCL_LEN(n)             BITFIELD_VAL(DIG_REG_CFG_TX_DC_ACCL_LEN, n)

#define DIG_REG_CFG_SW_TRIG_MODE2_EN              (1 << 28)

#define DIG_REG_SW_TRIG                           (1 << 29)

#define DIG_REG_CFG_FCS_FAIL_SEL                  (1 << 31)
// reg_0x72c0b714
#define DIG_REG_CFG_TX_IQ_CORR_ACCL_EN            (1 << 0)

#define DIG_REG_CFG_TX_IQ_ACCL_LEN_SHIFT          1
#define DIG_REG_CFG_TX_IQ_ACCL_LEN_MASK           (0x7FF << DIG_REG_CFG_TX_IQ_ACCL_LEN_SHIFT)
#define DIG_REG_CFG_TX_IQ_ACCL_LEN(n)             BITFIELD_VAL(DIG_REG_CFG_TX_IQ_ACCL_LEN, n)

#define DIG_REG_CFG_TX_IQ_CORR_WINDOW_SIZE_SHIFT  12
#define DIG_REG_CFG_TX_IQ_CORR_WINDOW_SIZE_MASK   (0x7F << DIG_REG_CFG_TX_IQ_CORR_WINDOW_SIZE_SHIFT)
#define DIG_REG_CFG_TX_IQ_CORR_WINDOW_SIZE(n)     BITFIELD_VAL(DIG_REG_CFG_TX_IQ_CORR_WINDOW_SIZE, n)

#define DIG_REG_CFG_FCS_FAIL_DUMP_EN              (1 << 28)
#define DIG_REG_CFG_PHY_END_DUMP_EN               (1 << 29)
// reg_0x72c0b718
#define DIG_REG_CFG_SHMEM4_SEL_MODE_SHIFT         0
#define DIG_REG_CFG_SHMEM4_SEL_MODE_MASK          (0x07 << DIG_REG_CFG_SHMEM4_SEL_MODE_SHIFT)
#define DIG_REG_CFG_SHMEM4_SEL_MODE(n)            BITFIELD_VAL(DIG_REG_CFG_SHMEM4_SEL_MODE, n)

#define DIG_REG_CFG_SHMEM5_SEL_MODE_SHIFT         3
#define DIG_REG_CFG_SHMEM5_SEL_MODE_MASK          (0x07 << DIG_REG_CFG_SHMEM5_SEL_MODE_SHIFT)
#define DIG_REG_CFG_SHMEM5_SEL_MODE(n)            BITFIELD_VAL(DIG_REG_CFG_SHMEM5_SEL_MODE, n)

#define DIG_REG_CFG_SHMEM6_SEL_MODE_SHIFT         6
#define DIG_REG_CFG_SHMEM6_SEL_MODE_MASK          (0x07 << DIG_REG_CFG_SHMEM6_SEL_MODE_SHIFT)
#define DIG_REG_CFG_SHMEM6_SEL_MODE(n)            BITFIELD_VAL(DIG_REG_CFG_SHMEM6_SEL_MODE, n)

#define DIG_REG_CFG_SHMEM7_SEL_MODE_SHIFT         9
#define DIG_REG_CFG_SHMEM7_SEL_MODE_MASK          (0x07 << DIG_REG_CFG_SHMEM7_SEL_MODE_SHIFT)
#define DIG_REG_CFG_SHMEM7_SEL_MODE(n)            BITFIELD_VAL(DIG_REG_CFG_SHMEM7_SEL_MODE, n)

#define DIG_REG_CFG_SHMEM8_SEL_MODE_SHIFT         12
#define DIG_REG_CFG_SHMEM8_SEL_MODE_MASK          (0x07 << DIG_REG_CFG_SHMEM8_SEL_MODE_SHIFT)
#define DIG_REG_CFG_SHMEM8_SEL_MODE(n)            BITFIELD_VAL(DIG_REG_CFG_SHMEM8_SEL_MODE, n)

#define DIG_REG_CFG_SHMEM9_SEL_MODE_SHIFT         15
#define DIG_REG_CFG_SHMEM9_SEL_MODE_MASK          (0x07 << DIG_REG_CFG_SHMEM9_SEL_MODE_SHIFT)
#define DIG_REG_CFG_SHMEM9_SEL_MODE(n)            BITFIELD_VAL(DIG_REG_CFG_SHMEM9_SEL_MODE, n)

#define DIG_REG_CFG_PREDUMP_DELETE_OFFSET_SHIFT   18
#define DIG_REG_CFG_PREDUMP_DELETE_OFFSET_MASK    (0x3FFF << DIG_REG_CFG_PREDUMP_DELETE_OFFSET_SHIFT)
#define DIG_REG_CFG_PREDUMP_DELETE_OFFSET(n)      BITFIELD_VAL(DIG_REG_CFG_PREDUMP_DELETE_OFFSET, n)
// reg_0x72c0b730
#define DIG_REG_STATUS_TXDC_ACCL_LEN_SHIFT        0
#define DIG_REG_STATUS_TXDC_ACCL_LEN_MASK         (0x1FFF << DIG_REG_STATUS_TXDC_ACCL_LEN_SHIFT)
#define DIG_REG_STATUS_TXDC_ACCL_LEN(n)           BITFIELD_VAL(DIG_REG_STATUS_TXDC_ACCL_LEN, n)

#define DIG_REG_STATUS_TXIQ_CORR_ACCL_SHIFT       13
#define DIG_REG_STATUS_TXIQ_CORR_ACCL_MASK        (0x7 << DIG_REG_STATUS_TXIQ_CORR_ACCL_SHIFT)
#define DIG_REG_STATUS_TXIQ_CORR_ACCL(n)          BITFIELD_VAL(DIG_REG_STATUS_TXIQ_CORR_ACCL, n)
// reg_0x72c0b74c
#define DIG_REG_CFG_TX_PATH_DR                    (1 << 16)
#define DIG_REG_CFG_TX_PATH_EN                    (1 << 17)
// reg_0x72c03f40
#define DIG_REG_CFG_DPD_MAXPOINT1_LEFT_SHIFT      0
#define DIG_REG_CFG_DPD_MAXPOINT1_LEFT_MASK       (0xFFFF << DIG_REG_CFG_DPD_MAXPOINT1_LEFT_SHIFT)
#define DIG_REG_CFG_DPD_MAXPOINT1_LEFT(n)         BITFIELD_VAL(DIG_REG_CFG_DPD_MAXPOINT1_LEFT, n)

#define DIG_REG_CFG_DPD_MAXPOINT1_RIGHT_SHIFT     16
#define DIG_REG_CFG_DPD_MAXPOINT1_RIGHT_MASK      (0xFFFF << DIG_REG_CFG_DPD_MAXPOINT1_RIGHT_SHIFT)
#define DIG_REG_CFG_DPD_MAXPOINT1_RIGHT(n)        BITFIELD_VAL(DIG_REG_CFG_DPD_MAXPOINT1_RIGHT, n)
// reg_0x72940008
#define DIG_REG_CFG_PHYCLK_FREQ_SEL_SHIFT         26
#define DIG_REG_CFG_PHYCLK_FREQ_SEL_MASK          (0x3 << DIG_REG_CFG_PHYCLK_FREQ_SEL_SHIFT)
#define DIG_REG_CFG_PHYCLK_FREQ_SEL(n)            BITFIELD_VAL(DIG_REG_CFG_PHYCLK_FREQ_SEL, n)

#define DIG_REG_CFG_FE_FREQ_DIV_SEL_SHIFT         28
#define DIG_REG_CFG_FE_FREQ_DIV_SEL_MASK          (0x3 << DIG_REG_CFG_FE_FREQ_DIV_SEL_SHIFT)
#define DIG_REG_CFG_FE_FREQ_DIV_SEL(n)            BITFIELD_VAL(DIG_REG_CFG_FE_FREQ_DIV_SEL, n)

#define DIG_REG_CFG_REF44_DIV_SEL_SHIFT           30
#define DIG_REG_CFG_REF44_DIV_SEL_MASK            (0x3 << DIG_REG_CFG_REF44_DIV_SEL_SHIFT)
#define DIG_REG_CFG_REF44_DIV_SEL(n)              BITFIELD_VAL(DIG_REG_CFG_REF44_DIV_SEL, n)
// reg_0x72940010
#define DIG_REG_CFG_TX_DFECLK_EN                  (1 << 24)
#define DIG_REG_CFG_TX_RCCLK_EN                   (1 << 27)
// reg_0x729403c0
#define DIG_REG_CFG_BW2P5_SEL                     (1 << 12)
#define DIG_REG_CFG_BW1P25_SEL                    (1 << 13)
#endif //__REG_WIFI_BEST1607_H__

