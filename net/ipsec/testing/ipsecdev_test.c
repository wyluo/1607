#include "ipsec/ipsec.h"
#include "ipsec/types.h"
#include "string.h"
#include "hal_trace.h"

static char pcAuthKey[41] = "F67D18F3180886A13C28047FC85FC5D900000000";
static char pcDstAddr[40] = "fe80::aa08:e07d:79e5:59b5";
static char pcSrcAddr[40] = "FE80::212:34FF:FE56:7890";
//static char pcEalgKey[48] = "123456789012345678901234567890123456789012345678";
//static char pcEalgKey[48] = "f6ddb555acfd9d77b03ea3843f2653255afe8eb5573965df";
static char pcEalgKey[48] = "86EE64A9FF35244A001058977E26EDAA059B9FC701C68322";
static uint32_t inSpi = 0x00001234;
static uint32_t outSpi = 0x00004321;

static spd_entry outbound_spd[IPSEC_MAX_SPD_ENTRIES] = {0} ;
static spd_entry inbound_spd[IPSEC_MAX_SPD_ENTRIES] = {0};

static sad_entry outbound_sad[IPSEC_MAX_SAD_ENTRIES] = {0};
static sad_entry inbound_sad[IPSEC_MAX_SAD_ENTRIES] = {0};
static db_set_netif *sasp_table_bases = NULL;

//static netif *netif;
static void ipsec_test_dumpkey1(char *src, char *dst, uint32_t len)
{
    int i = 0,n = 2 * len;
    while( src[i] != '\0' && i < n){
        switch(src[i]){
        case 'A' ... 'F':
            dst[i/2] |= (src[i] - 'A' + 10) << (4 *((i % 2) ? 0 : 1));
            break;
        case '0' ... '9':
            dst[i/2] |= (src[i] - '0' ) << (4 *((i % 2) ? 0 : 1));
            break;
        case 'a' ... 'f':
            dst[i/2] |= (src[i] - 'a' + 10) << (4 *((i % 2) ? 0 : 1));
            break;
        default:
            break;
        }
        i++;
    }
}

static void add_sad(void)
{
    sad_entry * sa_add = (sad_entry *)malloc(sizeof(sad_entry));
        if(sa_add == NULL){
        TRACE(0,"[%s %d]malloc fail",__func__,__LINE__);
        return ;
    }
    int i;
    memset((void *)sa_add,0,sizeof(sad_entry));
    sa_add->spi = ipsec_htonl(inSpi);
    sa_add->sequence_number = 0;
    sa_add->replay_win = 0;
    sa_add->lifetime = 0;
    sa_add->path_mtu = 1450;
    sa_add->mode = IPSEC_TRANSPORT;
    sa_add->protocol = IPSEC_PROTO_ESP;
    int iEncType = 2;
    int iAuthType = 2;
    char *pcEncKey = NULL;


    if(iEncType == 2)
        sa_add->enc_alg = IPSEC_3DES;
    if(pcEalgKey != NULL)
        ipsec_test_dumpkey1((char *)pcEalgKey, (char *)&(sa_add->enckey),24);
    for(i=0;i<24;i++)
    {
        printf("%02x ",sa_add->enckey[i]);
    }
    printf("\n");

    if(iAuthType == 2)
        sa_add->auth_alg = IPSEC_HMAC_SHA1;
    else if(iAuthType == 1)
        sa_add->auth_alg = IPSEC_HMAC_MD5;

    if(pcAuthKey != NULL)
        ipsec_test_dumpkey1((char *)pcAuthKey, (char *)&(sa_add->authkey),20);
    for(i=0;i<20;i++)
    {
        printf("%02x ",sa_add->authkey[i]);
    }
    printf("\n");
    if(pcEncKey != NULL){
        ipsec_test_dumpkey1(pcEncKey, (char *)&(sa_add->enckey),24);

//    for(i = 0; i < 24; i++)
//    {
//        printf("%02x ",sa_add->authkey[i]);
//    }
//    printf("\n");
    }
    /*if(pcSrcAddr != NULL)*/
    if(pcSrcAddr != NULL){

        ipsec_inet6_aton(AF_INET6, pcSrcAddr,&sa_add->dest);
    }
    ipsec_sad_add(sa_add, &(sasp_table_bases->inbound_sad));

    sa_add->spi = ipsec_htonl(outSpi);
    if(pcDstAddr != NULL){
        ipsec_inet6_aton(AF_INET6, pcDstAddr,&sa_add->dest);
    }
    ipsec_sad_add(sa_add, &(sasp_table_bases->outbound_sad));
    free(sa_add);

}

static void add_spd(void)
{
    spd_entry *sp_add = malloc(sizeof(spd_entry));
    if(sp_add == NULL){
        TRACE(0,"[%s %d]malloc fail",__func__,__LINE__);
        return ;
    }
    sad_entry *sa = NULL;
    memset((void *)sp_add,0,sizeof(spd_entry));
//    char pcSrcPort[10] = "39667";
//    char pcDstPort[10] = "5062";
    int iPolicyType = 2;
    int iProtoType = 1;
    int iDirType = 2;

    if(pcDstAddr != NULL){
        ipsec_inet6_aton(AF_INET6, pcDstAddr,&sp_add->dest);
    }
    if(pcSrcAddr != NULL){
        ipsec_inet6_aton(AF_INET6, pcSrcAddr,&sp_add->src);
    }
//    if(pcSrcPort != NULL){
//        port_aton((char *)pcSrcPort, &(sp_add->src_port));
//        sp_add->src_port = lwip_htons(sp_add->src_port);
//    }
//    if(pcDstPort != NULL){
//        port_aton((char *)pcSrcPort, &(sp_add->dest_port));
//        sp_add->dest_port = lwip_htons(sp_add->dest_port);
//    }
    if( iPolicyType == 2 )
        sp_add->policy = POLICY_APPLY;
    else if( iPolicyType == 3 )
        sp_add->policy = POLICY_DISCARD;
    else if( iPolicyType == 4 )
        sp_add->policy = POLICY_BYPASS;

    if(iProtoType == 0)
        sp_add->protocol = IPSEC_PROTO_AH;
    else if(iProtoType == 1)
        sp_add->protocol = IPSEC_PROTO_ESP;
    TRACE(0,"###########spd init over############ ");
    if(iDirType == 1){
        sa = ipsec_sad_lookup(sp_add->dest,sp_add->protocol,0,&(sasp_table_bases->inbound_sad));
        if(sa == NULL)
            TRACE(0,"[%s %d]do not find sa,sp_add->protocol %d ",__func__,__LINE__,sp_add->protocol);
        ipsec_spd_add(sp_add, sa, &(sasp_table_bases->inbound_spd));
    }
    if(iDirType == 2){
        sa = ipsec_sad_lookup(sp_add->dest,sp_add->protocol,0,&(sasp_table_bases->outbound_sad));
        printf(" ###########spd find sa over############\n ");
        if(sa == NULL)
            TRACE(0,"[%s %d]do not find sa,sp_add->protocol %d ",__func__,__LINE__,sp_add->protocol);
        ipsec_spd_add(sp_add, sa, &(sasp_table_bases->outbound_spd));
        TRACE(0,"  ###########spd add over############ ");
    }
    sa->prototype = 0x06;
    memset((void *)sp_add,0,sizeof(spd_entry));
//    char pcDstAddr1[40] = "2409:8015:8029:25:ff28::44";
//    char pcSrcAddr1[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
//    char pcSrcPort1[10] = "5358";
//    char pcDstPort1[10] = "5063";
    iPolicyType = 2;
    iProtoType = 1;
    iDirType = 1;

    if(pcSrcAddr != NULL){
        ipsec_inet6_aton(AF_INET6, pcSrcAddr,&sp_add->dest);
    }
    if(pcDstAddr != NULL){
        ipsec_inet6_aton(AF_INET6, pcDstAddr,&sp_add->src);
    }
//    if(pcSrcPort1 != NULL){
//        port_aton(pcSrcPort1, &(sp_add->src_port));
//        sp_add->src_port = lwip_htons(sp_add->src_port);
//    }
//    if(pcDstPort1 != NULL){
//        port_aton(pcSrcPort1, &(sp_add->dest_port));
//        sp_add->dest_port = lwip_htons(sp_add->dest_port);
//    }
    if( iPolicyType == 2 )
        sp_add->policy = POLICY_APPLY;
    else if( iPolicyType == 3 )
        sp_add->policy = POLICY_DISCARD;
    else if( iPolicyType == 4 )
        sp_add->policy = POLICY_BYPASS;

    if(iProtoType == 0)
        sp_add->protocol = IPSEC_PROTO_AH;
    else if(iProtoType == 1)
        sp_add->protocol = IPSEC_PROTO_ESP;


    if(iDirType == 1){
        sa = ipsec_sad_lookup(sp_add->dest,sp_add->protocol,0,&(sasp_table_bases->inbound_sad));
        if(sa == NULL)
            TRACE(0,"[%s %d]do not find sa,,sp_add->protocol %d ",__func__,__LINE__,sp_add->protocol);
        ipsec_spd_add(sp_add, sa, &(sasp_table_bases->inbound_spd));
    }
    if(iDirType == 2){
        sa = ipsec_sad_lookup(sp_add->dest,sp_add->protocol,0,&(sasp_table_bases->outbound_sad));
        if(sa == NULL)
            TRACE(0,"[%s %d]do not find sa,,sp_add->protocol %d ",__func__,__LINE__,sp_add->protocol);
        ipsec_spd_add(sp_add, sa, &(sasp_table_bases->outbound_spd));
    }
    sa->prototype = 0x06;
    free(sp_add);
    return ;

}

//static void get_ip6_addr();
//{
//
//}

static int ipsec_init(void)
{
    /*init sad spd table*/
    if(sasp_table_bases != NULL)
    {
        return 0;
    }
    sasp_table_bases = ipsec_spd_load_dbs(inbound_spd, outbound_spd, inbound_sad, outbound_sad) ;
    if(sasp_table_bases == NULL){
        TRACE(0,"[%s %d]ipsec_spd_load_dbs fail",__func__,__LINE__);
        return 1;
    }
    //get_ip6_addr();
    /*add spd and sad*/
    add_sad();
    //TRACE(0,"ipsec add sad success");
    add_spd();
    //TRACE(0,"ipsec add spd success");

    return 0;

}

int ipsecdev_test(void)
{
    ipsec_init();
    TRACE(0,"init over");
    TRACE(0,"src_addr : %s",pcSrcAddr);
    TRACE(0,"dst_addr : %s",pcDstAddr);
    TRACE(0,"auth key : %s",pcAuthKey);
    TRACE(0,"INSPI : %x",inSpi);
    TRACE(0,"OUTSPI : %x",outSpi);
    return 0;
}
