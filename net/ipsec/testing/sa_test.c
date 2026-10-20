#include <string.h>
#include "ipsec/debug.h"
#include "ipsec/util.h"

#include "ipsec/sa.h"
#include "ipsec/ah.h"
#include "ipsec/esp.h"
#if 0
ZINT ZIpsec_test(void)
{
    ZUINT iSpi1 = 0x00001234;
    ZUINT iSaType1 = 0;/*defaul is ESP*/
    ZUINT iModeType1 = 0;/*defaul is transport*/
    ZUINT iAuthType1 = EN_ZIPSEC_AALG_SHA1HMAC;/* sha1 */
    const char pcAuthKey1[40] = "F67D18F3180886A13C28047FC85FC5D900000000";
    ZUINT iEncType1 = 0;/*don't support*/
    ZUINT iSrcUlProtoType1 = EN_ZIPSEC_ULPROTO_ANY;/*any or TCP or UDP*/
    ZUINT iSrcAfType1 = EN_ZIPSEC_AF_INET6;/*only ip6*/
    const char pcSrcAddr1[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
    const char pcSrcPort1[10] = "5358";
    ZUINT iDstUlProtoType1 = EN_ZIPSEC_ULPROTO_ANY;
    ZUINT iDstAfType1 = EN_ZIPSEC_AF_INET6;
    const char pcDstAddr1[40] = "2409:8015:8029:25:ff28::44";
    const char pcDstPort1[10] = "5063";
    ZUINT iReqId1 = 0;/*don't support*/

    ZUINT iSpi2 = 0x00004321;
    ZUINT iSaType2 = 0;/*defaul is ESP*/
    ZUINT iModeType2 = 0;/*defaul is transport*/
    ZUINT iAuthType2 = EN_ZIPSEC_AALG_SHA1HMAC;/* sha1 */
    const char pcAuthKey2[40] = "F67D18F3180886A13C28047FC85FC5D900000000";
    ZUINT iEncType2 = 0;/*don't support*/
    ZUINT iSrcUlProtoType2 = EN_ZIPSEC_ULPROTO_ANY;/*any or TCP or UDP*/
    ZUINT iSrcAfType2 = EN_ZIPSEC_AF_INET6;/*only ip6*/
    const char pcSrcAddr2[40] = "2409:8015:8029:25:ff28::44";
    const char pcSrcPort2[10] = "5063";
    ZUINT iDstUlProtoType2 = EN_ZIPSEC_ULPROTO_ANY;
    ZUINT iDstAfType2 = EN_ZIPSEC_AF_INET6;
    const char pcDstAddr2[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
    const char pcDstPort2[10] = "5358";
    ZUINT iReqId2 = 0;/*don't support*/

    ZUINT iSpi3 = 0x00008765;
    ZUINT iSaType3 = 0;/*defaul is ESP*/
    ZUINT iModeType3 = 0;/*defaul is transport*/
    ZUINT iAuthType3 = EN_ZIPSEC_AALG_SHA1HMAC;/* sha1 */
    const char pcAuthKey3[40] = "F67D18F3180886A13C28047FC85FC5D900000000";
    ZUINT iEncType3 = 0;/*don't support*/
    ZUINT iSrcUlProtoType3 = EN_ZIPSEC_ULPROTO_ANY;/*any or TCP or UDP*/
    ZUINT iSrcAfType3 = EN_ZIPSEC_AF_INET6;/*only ip6*/
    const char pcSrcAddr3[40] = "2409:2222:2222:2222:2222:2222:2222:2222";
    const char pcSrcPort3[10] = "2222";
    ZUINT iDstUlProtoType3 = EN_ZIPSEC_ULPROTO_ANY;
    ZUINT iDstAfType3 = EN_ZIPSEC_AF_INET6;
    const char pcDstAddr3[40] = "2409:1111:1111:1111:1111:1111:1111:1111";
    const char pcDstPort3[10] = "1111";
    ZUINT iReqId3 = 0;/*don't support*/

    ZUINT iSpi4 = 0x00005678;
    ZUINT iSaType4 = 0;/*defaul is ESP*/
    ZUINT iModeType4 = 0;/*defaul is transport*/
    ZUINT iAuthType4 = EN_ZIPSEC_AALG_SHA1HMAC;/* sha1 */
    const char pcAuthKey4[40] = "F67D18F3180886A13C28047FC85FC5D900000000";
    ZUINT iEncType4 = 0;/*don't support*/
    ZUINT iSrcUlProtoType4 = EN_ZIPSEC_ULPROTO_ANY;/*any or TCP or UDP*/
    ZUINT iSrcAfType4 = EN_ZIPSEC_AF_INET6;/*only ip6*/
    const char pcSrcAddr4[40] = "2409:1111:1111:1111:1111:1111:1111:1111";
    const char pcSrcPort4[10] = "1111";
    ZUINT iDstUlProtoType4 = EN_ZIPSEC_ULPROTO_ANY;
    ZUINT iDstAfType4 = EN_ZIPSEC_AF_INET6;
    const char pcDstAddr4[40] = "2409:2222:2222:2222:2222:2222:2222:2222";
    const char pcDstPort4[10] = "2222";
    ZUINT iReqId4 = 0;

    ZIpsec_PfkeyOpen();
    ZIpsec_PfkeySaAdd(iSpi1, iSaType1, iModeType1,
                      iAuthType1, pcAuthKey1,
                      iEncType1, NULL,
                      iSrcUlProtoType1, iSrcAfType1,
                      pcSrcAddr1, pcSrcPort1,
                      iDstUlProtoType1, iDstAfType1,
                      pcDstAddr1, pcDstPort1,
                      iReqId1);
    ZIpsec_PfkeySaAdd(iSpi2, iSaType2, iModeType2,
                      iAuthType2, pcAuthKey2,
                      iEncType2, NULL,
                      iSrcUlProtoType2, iSrcAfType2,
                      pcSrcAddr2, pcSrcPort2,
                      iDstUlProtoType2, iDstAfType2,
                      pcDstAddr2, pcDstPort2,
                      iReqId2);
    ZIpsec_PfkeySaAdd(iSpi3, iSaType3, iModeType3,
                      iAuthType3, pcAuthKey3,
                      iEncType3, NULL,
                      iSrcUlProtoType3, iSrcAfType3,
                      pcSrcAddr3, pcSrcPort3,
                      iDstUlProtoType3, iDstAfType3,
                      pcDstAddr3, pcDstPort3,
                      iReqId3);
    ZIpsec_PfkeySaAdd(iSpi4, iSaType4, iModeType4,
                      iAuthType4, pcAuthKey4,
                      iEncType4, NULL,
                      iSrcUlProtoType4, iSrcAfType4,
                      pcSrcAddr4, pcSrcPort4,
                      iDstUlProtoType4, iDstAfType4,
                      pcDstAddr4, pcDstPort4,
                      iReqId4);

//    ZUINT iSaType = EN_ZIPSEC_SA_ESP;
    ZUINT iPolicyType1 = EN_ZIPSEC_POLICY_IPSEC;/*ipsec*/
    ZUINT iDirType1 = EN_ZIPSEC_DIR_INBOUND;/* in or out*/
    ZUINT iProtoType1 = EN_ZIPSEC_PROTO_ESP;
//    ZUINT iModeType = 0;/*defaul is transport*/
    ZUINT iLevelType1 = 0;/*don't support*/
//    ZUINT iSrcUlProtoType = EN_ZIPSEC_ULPROTO_ANY;
//    ZUINT iSrcAfType = EN_ZIPSEC_AF_INET6;
//    ZCHAR pcSrcAddr[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
//    ZCHAR pcSrcPort[10] = "5358";
    ZUINT iSrcPrefix1 = 0;/*don't support*/
    const ZCHAR *pcSrcSelector1 = NULL;/*tunnel support */
//    ZUINT iDstUlProtoType = EN_ZIPSEC_ULPROTO_ANY;
//    ZUINT iDstAfType = EN_ZIPSEC_AF_INET6;
//    ZCHAR pcDstAddr[40] = "2409:8015:8029:25:ff28::44";
//    ZCHAR pcDstPort[10] = "5063";
    ZUINT iDstPrefix1 = 0;/*don't support*/
    const ZCHAR *pcDstSelector1 = NULL;/*tunnel support */
//    ZUINT iReqId = 0;

//    ZUINT iSaType2 = EN_ZIPSEC_SA_ESP;
    ZUINT iPolicyType2 = EN_ZIPSEC_POLICY_IPSEC;/*ipsec*/
    ZUINT iDirType2 = EN_ZIPSEC_DIR_OUTBOUND;/* in or out*/
    ZUINT iProtoType2 = EN_ZIPSEC_PROTO_ESP;
//    ZUINT iModeType2 = 0;/*defaul is transport*/
    ZUINT iLevelType2 = 0;/*don't support*/
//    ZUINT iSrcUlProtoType2 = EN_ZIPSEC_ULPROTO_ANY;
//    ZUINT iSrcAfType2 = EN_ZIPSEC_AF_INET6;
//    ZCHAR pcSrcAddr2[40] = "2409:8015:8029:25:ff28::44";
//    ZCHAR pcSrcPort2[10] = "5063";
    ZUINT iSrcPrefix2 = 0;/*don't support*/
    const ZCHAR *pcSrcSelector2 = NULL;/*tunnel support */
//    ZUINT iDstUlProtoType2 = EN_ZIPSEC_ULPROTO_ANY;
//    ZUINT iDstAfType2 = EN_ZIPSEC_AF_INET6;
//    ZCHAR pcDstAddr2[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
//    ZCHAR pcDstPort2[10] = "5358";
    ZUINT iDstPrefix2 = 0;/*don't support*/
    const ZCHAR *pcDstSelector2 = NULL;/*tunnel support */
//    ZUINT iReqId2 = 0;

//    ZUINT iSaType3 = EN_ZIPSEC_SA_ESP;
    ZUINT iPolicyType3 = EN_ZIPSEC_POLICY_IPSEC;/*ipsec*/
    ZUINT iDirType3 = EN_ZIPSEC_DIR_INBOUND;/* in or out*/
    ZUINT iProtoType3 = EN_ZIPSEC_PROTO_ESP;
//    ZUINT iModeType3 = 0;/*defaul is transport*/
    ZUINT iLevelType3 = 0;/*don't support*/
//    ZUINT iSrcUlProtoType3 = EN_ZIPSEC_ULPROTO_ANY;
//    ZUINT iSrcAfType3 = EN_ZIPSEC_AF_INET6;
//    ZCHAR pcSrcAddr3[40] = "2409:2222:2222:2222:2222:2222:2222:2222";
//    ZCHAR pcSrcPort3[10] = "2222";
    ZUINT iSrcPrefix3 = 0;/*don't support*/
    const ZCHAR *pcSrcSelector3 = NULL;/*tunnel support */
//    ZUINT iDstUlProtoType3 = EN_ZIPSEC_ULPROTO_ANY;
//    ZUINT iDstAfType3 = EN_ZIPSEC_AF_INET6;
//    ZCHAR pcDstAddr3[40] = "2409:1111:1111:1111:1111:1111:1111:1111";;
//    ZCHAR pcDstPort3[10] = "1111";
    ZUINT iDstPrefix3 = 0;/*don't support*/
    const ZCHAR *pcDstSelector3 = NULL;/*tunnel support */
//    ZUINT iReqId3 = 0;

//    ZUINT iSaType4 = EN_ZIPSEC_SA_ESP;
    ZUINT iPolicyType4 = EN_ZIPSEC_POLICY_IPSEC;/*ipsec*/
    ZUINT iDirType4 = EN_ZIPSEC_DIR_OUTBOUND;/* in or out*/
    ZUINT iProtoType4 = EN_ZIPSEC_PROTO_ESP;
//    ZUINT iModeType4 = 0;/*defaul is transport*/
    ZUINT iLevelType4 = 0;/*don't support*/
//    ZUINT iSrcUlProtoType4 = EN_ZIPSEC_ULPROTO_ANY;
//    ZUINT iSrcAfType4 = EN_ZIPSEC_AF_INET6;
//    ZCHAR pcSrcAddr4[40] = "2409:1111:1111:1111:1111:1111:1111:1111";
//    ZCHAR pcSrcPort4[10] = "1111";
    ZUINT iSrcPrefix4 = 0;/*don't support*/
    const ZCHAR *pcSrcSelector4 = NULL;/*tunnel support */
//    ZUINT iDstUlProtoType4 = EN_ZIPSEC_ULPROTO_ANY;
//    ZUINT iDstAfType4 = EN_ZIPSEC_AF_INET6;
    //ZCHAR pcDstAddr4[40] = "2409:2222:2222:2222:2222:2222:2222:2222";
    //ZCHAR pcDstPort4[10] = "2222";
    ZUINT iDstPrefix4 = 0;/*don't support*/
    const ZCHAR *pcDstSelector4 = NULL;/*tunnel support */
    //ZUINT iReqId4 = 0;

    ZIpsec_PfkeySpAdd(iSaType1, iPolicyType1, iDirType1,
                      iProtoType1, iModeType1, iLevelType1,
                      iSrcUlProtoType1, iSrcAfType1,
                      pcSrcAddr1, pcSrcPort1,
                      iSrcPrefix1, pcSrcSelector1,
                      iDstUlProtoType1, iDstAfType1,
                      pcDstAddr1, pcDstPort1,
                      iDstPrefix1, pcDstSelector1, iReqId1);
    ZIpsec_PfkeySpAdd(iSaType2, iPolicyType2, iDirType2,
                      iProtoType2, iModeType2, iLevelType2,
                      iSrcUlProtoType2, iSrcAfType2,
                      pcSrcAddr2, pcSrcPort2,
                      iSrcPrefix2, pcSrcSelector2,
                      iDstUlProtoType2, iDstAfType2,
                      pcDstAddr2, pcDstPort2,
                      iDstPrefix2, pcDstSelector2, iReqId2);
    ZIpsec_PfkeySpAdd(iSaType3, iPolicyType3, iDirType3,
                      iProtoType3, iModeType3, iLevelType3,
                      iSrcUlProtoType3, iSrcAfType3,
                      pcSrcAddr3, pcSrcPort3,
                      iSrcPrefix3, pcSrcSelector3,
                      iDstUlProtoType3, iDstAfType3,
                      pcDstAddr3, pcDstPort3,
                      iDstPrefix3, pcDstSelector3, iReqId3);
    ZIpsec_PfkeySpAdd(iSaType4, iPolicyType4, iDirType4,
                      iProtoType4, iModeType4, iLevelType4,
                      iSrcUlProtoType4, iSrcAfType4,
                      pcSrcAddr4, pcSrcPort4,
                      iSrcPrefix4, pcSrcSelector4,
                      iDstUlProtoType4, iDstAfType4,
                      pcDstAddr4, pcDstPort4,
                      iDstPrefix4, pcDstSelector4, iReqId4);
    TRACE(0,"###########sad ,spd add test");
    ipsec_spd_print(&(sasp_table_bases->inbound_spd));
    ipsec_spd_print(&(sasp_table_bases->outbound_spd));

    ipsec_sad_print(&(sasp_table_bases->inbound_sad));
    ipsec_sad_print(&(sasp_table_bases->outbound_sad));
    TRACE(0,"###########sad ,spd del test");
    ZIpsec_PfkeySpDel(iSaType3, iPolicyType3, iDirType3,
                      iProtoType3, iModeType3, iLevelType3,
                      iSrcUlProtoType3, iSrcAfType3,
                      pcSrcAddr3, pcSrcPort3,
                      iSrcPrefix3, pcSrcSelector3,
                      iDstUlProtoType3, iDstAfType3,
                      pcDstAddr3, pcDstPort3,
                      iDstPrefix3, pcDstSelector3, iReqId3);
    ipsec_spd_print(&(sasp_table_bases->inbound_spd));

    ZIpsec_PfkeySpDel(iSaType2, iPolicyType2, iDirType2,
                      iProtoType2, iModeType2, iLevelType2,
                      iSrcUlProtoType2, iSrcAfType2,
                      pcSrcAddr2, pcSrcPort2,
                      iSrcPrefix2, pcSrcSelector2,
                      iDstUlProtoType2, iDstAfType2,
                      pcDstAddr2, pcDstPort2,
                      iDstPrefix2, pcDstSelector2, iReqId2);
    ipsec_spd_print(&(sasp_table_bases->outbound_spd));

    ZIpsec_PfkeySaDel(iSpi2, iSaType2, iModeType2,
                      iAuthType2, pcAuthKey2,
                      iEncType2, NULL,
                      iSrcUlProtoType2, iSrcAfType2,
                      pcSrcAddr2, pcSrcPort2,
                      iDstUlProtoType2, iDstAfType2,
                      pcDstAddr2, pcDstPort2,
                      iReqId2);
    ZIpsec_PfkeySaDel(iSpi3, iSaType3, iModeType3,
                      iAuthType3, pcAuthKey3,
                      iEncType3, NULL,
                      iSrcUlProtoType3, iSrcAfType3,
                      pcSrcAddr3, pcSrcPort3,
                      iDstUlProtoType3, iDstAfType3,
                      pcDstAddr3, pcDstPort3,
                      iReqId3);
    ipsec_sad_print(&(sasp_table_bases->inbound_sad));
    ipsec_sad_print(&(sasp_table_bases->outbound_sad));
    TRACE(0,"###########sad ,spd flush test");
    ZIpsec_PfkeySpFlush();
    ipsec_spd_print(&(sasp_table_bases->inbound_spd));
    ipsec_spd_print(&(sasp_table_bases->outbound_spd));
    ZIpsec_PfkeySaFlush();
    ipsec_sad_print(&(sasp_table_bases->inbound_sad));
    ipsec_sad_print(&(sasp_table_bases->outbound_sad));
    TRACE(0,"###########sad ,spd add test");
    ZIpsec_PfkeySaAdd(iSpi4, iSaType4, iModeType4,
                      iAuthType4, pcAuthKey4,
                      iEncType4, NULL,
                      iSrcUlProtoType4, iSrcAfType4,
                      pcSrcAddr4, pcSrcPort4,
                      iDstUlProtoType4, iDstAfType4,
                      pcDstAddr4, pcDstPort4,
                      iReqId4);

    ZIpsec_PfkeySpAdd(iSaType4, iPolicyType4, iDirType4,
                      iProtoType4, iModeType4, iLevelType4,
                      iSrcUlProtoType4, iSrcAfType4,
                      pcSrcAddr4, pcSrcPort4,
                      iSrcPrefix4, pcSrcSelector4,
                      iDstUlProtoType4, iDstAfType4,
                      pcDstAddr4, pcDstPort4,
                      iDstPrefix4, pcDstSelector4, iReqId4);
    ipsec_spd_print(&(sasp_table_bases->inbound_spd));
    ipsec_spd_print(&(sasp_table_bases->outbound_spd));

    ipsec_sad_print(&(sasp_table_bases->inbound_sad));
    ipsec_sad_print(&(sasp_table_bases->outbound_sad));
    ZIpsec_PfkeyClose(0);
    return 0;
}


ZUINT Mrf_RegIPsecTest(ZVOID)
{
    ZUINT iSpiPs = 0xcbba92f6;
    ZUINT iSpiUc = 4660;
    ZUINT iSpiUs = 22136;
    ZUINT iSpiPc = 0xcbba92f5;
    ZUINT iAuth = EN_ZIPSEC_AALG_SHA1HMAC;/* sha1 */
    char pcAuthKey[40] = "F67D18F3180886A13C28047FC85FC5D900000000";
    ZUINT iEnc = 0;/*don't support*/
    ZCHAR *pcEncKey = NULL;
    char acIpC[40] = "2409:8015:8029:25:ff28::44";
    char acIpS[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
    char acPortUc[10] = "39667";
    char acPortPs[10] = "5062";
    char acPortPc[10] = "5063";
    char acPortUs[10] = "5358";

    ZUINT ret = 0,iRet = 0;
    char cmd_buf[512] = "";
    ZCHAR *pcParmLst = NULL;
    ZCHAR *pcSrcAddr = "::";
    ZJSON zParmLst = NULL;

    IPSEC_SA_ADD(1, acIpC, acIpS, iSpiPs, acPortUc, acPortPs);
    IPSEC_SA_ADD(2, acIpS, acIpC, iSpiUc, acPortPs, acPortUc);
    IPSEC_SA_ADD(3, acIpS, acIpC, iSpiUs, acPortPc, acPortUs);
    IPSEC_SA_ADD(4, acIpC, acIpS, iSpiPc, acPortUs, acPortPc);

    IPSEC_SP_ADD(1, IPPROTO_TCP, acPortUc, acPortPs, acIpC, acIpS, "out");
    IPSEC_SP_ADD(2, IPPROTO_TCP, acPortPs, acPortUc, acIpS, acIpC, "in");
    IPSEC_SP_ADD(3, IPPROTO_TCP, acPortPc, acPortUs, acIpS, acIpC, "in");
    IPSEC_SP_ADD(4, IPPROTO_TCP, acPortUs, acPortPc, acIpC, acIpS, "out");
    osDelay(1000);
    IPSEC_SP_DEL(1, IPPROTO_TCP, acPortUc, acPortPs, acIpC, acIpS, "out");
    IPSEC_SP_DEL(2, IPPROTO_TCP, acPortPs, acPortUc, acIpS, acIpC, "in");
    IPSEC_SP_DEL(3, IPPROTO_TCP, acPortPc, acPortUs, acIpS, acIpC, "in");
    IPSEC_SP_DEL(4, IPPROTO_TCP, acPortUs, acPortPc, acIpC, acIpS, "out");
    osDelay(1000);
    IPSEC_SA_DEL(1, acIpC, acIpS, iSpiPs, acPortUc, acPortPs);
    IPSEC_SA_DEL(2, acIpS, acIpC, iSpiUc, acPortPs, acPortUc);
    IPSEC_SA_DEL(3, acIpS, acIpC, iSpiUs, acPortPc, acPortUs);
    IPSEC_SA_DEL(4, acIpC, acIpS, iSpiPc, acPortUs, acPortPc);
    osDelay(1000);
    IPSEC_FLUSH();

    IPSEC_SA_ADD(1, acIpC, acIpS, iSpiPs, acPortUc, acPortPs);
    IPSEC_SP_ADD(1, IPPROTO_TCP, acPortUc, acPortPs, acIpC, acIpS, "out");

end_setupsa:
    return ret;
}

#endif
