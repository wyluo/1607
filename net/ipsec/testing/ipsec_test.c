#include "ipsec/ipsec.h"
#include "ipsec/types.h"
#include "string.h"
#include "hal_trace.h"

/*
 * test func ipsec_input_ipv6 and ipsec_output_ipv6.
 * because need to add in lwip,so ipsec_input_ipv6 and ipsec_output_ipv6 be changed.
 * please use ipsecdev_test.
 *
*/

#if 0
//#define IPSEC_EXTENSION_HEADER_TEST     1 //have ip extension header
#define IPSEC_ESP_TEST                    //ESP pack test,only authentication no encryption
//#define IPSEC_ESP_ENC_TEST

static char ipv6_out_data[200] = {0};
#ifdef IPSEC_ESP_TEST
static char ipv6_in_data[104] = {
/*ipv6 header*/
0x6e,0x08,0xb0,0xf2,0x00,0x40,0x32,0x3b,
0x24,0x09,0x80,0x15,0x80,0x29,0x00,0x25,0xff,0x28,0x00,0x00,0x00,0x00,0x00,0x44,
0x24,0x09,0x88,0x05,0x88,0x2a,0xdb,0x45,0xae,0x99,0x75,0xff,0xfe,0x10,0x35,0x66,
/*ESP header*/
0x00,0x00,0x12,0x34,0x00,0x00,0x00,0x01,
/*TCP pack*/
0x13,0xc6,0x9a,0xf3,0x12,0xf5,0x0f,0x8c,0xb2,0xc6,0xfb,0x64,0xa0,0x12,0x23,0x00,
0xa3,0xb3,0x00,0x00,0x02,0x04,0x04,0x60,0x01,0x03,0x03,0x00,0x01,0x01,0x08,0x0a,
0x01,0x6d,0xe7,0xfb,0xff,0xff,0x91,0x60,
/*padding data*/
0x01,0x02,0x02,
/*next header*/
0x06,
/*AH IV*/
0xd5,0x77,0x03,0xd3,0x91,0x42,0x5a,0xb2,0x21,0xd2,0x48,0x44};
static unsigned char tcp_pack[40] = {
0x13,0xc6,0x9a,0xf3,0x12,0xf5,0x0f,0x8c,0xb2,0xc6,0xfb,0x64,0xa0,0x12,0x23,0x00,
0xa3,0xb3,0x00,0x00,0x02,0x04,0x04,0x60,0x01,0x03,0x03,0x00,0x01,0x01,0x08,0x0a,
0x01,0x6d,0xe7,0xfb,0xff,0xff,0x91,0x60
};
#endif

#ifdef IPSEC_ESP_ENC_TEST
static char ipv6_in_data[200] = {
/*ipv6 header*/
0x6e,0x08,0xb0,0xf2,0x00,0x40,0x32,0x3b,
0x24,0x09,0x80,0x15,0x80,0x29,0x00,0x25,0xff,0x28,0x00,0x00,0x00,0x00,0x00,0x44,
0x24,0x09,0x88,0x05,0x88,0x2a,0xdb,0x45,0xae,0x99,0x75,0xff,0xfe,0x10,0x35,0x66,
/*ESP header*/
0x00,0x12,0x34,0x00,0x00,0x00,0x2d,
/*ESP IV*/
0x83,0x29,0xe9,0x12,0xee,0x3a,0x0d,0xea,
/*enc data*/
0x8c,0x53,0x04,0x64,0xc1,0xe7,0xdb,0x99,0x60,0x01,0xe4,0x5a,0xcc,0x65,
0x0f,0x19,0x92,0x5c,0x9a,0x83,0x0a,0xa7,0xda,0x1c,0x7b,0x1f,0x13,0x0b,0xef,0x52,
0xf3,0x72,0x79,0xa3,0xdc,0x26,0xa2,0x1d,0x39,0x23,0xb5,0x5b,0x14,0x95,0x69,0x8f,
0x8e,0x48,0x5c,0x0a,0xf0,0xb1,0xf7,0x5c,0x89,0xe0,0xa6,0xd8,0x7a,0x94,0x24,0x93,
0xf8,0xc2,0x90,0x00,0x82,0x33,0xe8,0xf1,0x11,0xab,0x2a,0x35,0x6b,0xb2,0xef,0xc3,
0x2c,0x9e,0xf7,0xef,0x6c,0xc5};

#endif
static char *data_input= NULL,*data_output = NULL;
static int packet_size=0;
static void ipv6_indata()
{
    int payload_offset,payload_size;
#ifndef IPSEC_ESP_TEST
   ipsec_ipv6_header *new_ipv6_header = (ipsec_ipv6_header *)data_input;
#else
   ipsec_ipv6_header *new_ipv6_header = (ipsec_ipv6_header *)ipv6_in_data;
#endif
    ip6_addr_t src={0};
    src.addr[0]=(new_ipv6_header->src)[0];
    src.addr[1]=(new_ipv6_header->src)[1];
    src.addr[2]=(new_ipv6_header->src)[2];
    src.addr[3]=(new_ipv6_header->src)[3];
    (new_ipv6_header->src)[0]  = (new_ipv6_header->dest)[0];
    (new_ipv6_header->src)[1]  = (new_ipv6_header->dest)[1];
    (new_ipv6_header->src)[2]  = (new_ipv6_header->dest)[2];
    (new_ipv6_header->src)[3]  = (new_ipv6_header->dest)[3];
    (new_ipv6_header->dest)[0] = src.addr[0];
    (new_ipv6_header->dest)[1] = src.addr[1];
    (new_ipv6_header->dest)[2] = src.addr[2];
    (new_ipv6_header->dest)[3] = src.addr[3];
#ifdef IPSEC_EXTENSION_HEADER_TEST
    ipsec_input_ipv6((unsigned char *)data_input, packet_size, &payload_offset, &payload_size, sasp_table_bases);
    char *data = (char *)data_input + payload_offset;
    printf("\n\r");
    for(int i = 0;i<payload_size;i++)
    {
        printf("%c",data[i]);
    }
    printf("\n\r");
#endif
#ifdef IPSEC_ESP_TEST
    ipsec_input_ipv6((unsigned char *)ipv6_in_data, packet_size, &payload_offset, &payload_size, sasp_table_bases);
    uint8_t *data = (uint8_t *)ipv6_in_data + payload_offset;
    TRACE(0,"payload_size is %d",payload_size);
    for(int i = 0;i < payload_size;i++)
    {
        if(tcp_pack[i] != data[i]){
            TRACE(0,"test error");
            TRACE(0,"tcp_pack 0x%02x data 0x%02x i %d ",tcp_pack[i],data[i],i);
        }
    }
    TRACE(0,"IPSEC_ESP_TEST success");
#endif
}


    TRACE(0,"data init start");
    ipsec_ipv6_header *new_ipv6_header = (ipsec_ipv6_header *)ipv6_out_data;
    new_ipv6_header->v_DS_ECN_FL = ipsec_htonl(0x60083054);
    uint8_t len = 0;
#if IPSEC_EXTENSION_HEADER_TEST
    new_ipv6_header->payload_length = 0x1400;
    new_ipv6_header->next_heard = 0;
    len = 60;
#else
    new_ipv6_header->payload_length = 0x0c00;
    new_ipv6_header->next_heard = 0x06;
    len = 52;
#endif //IPSEC_EXTENSION_HEADER_TEST
    new_ipv6_header->hop_limit = 0x59;
    char pcDstAddr[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
    char pcSrcAddr[30] = "2409:8015:8029:25:ff28::44";
    ip6_addr_t src,dst;
    if(pcDstAddr != NULL){
        ipsec_inet6_aton(AF_INET6, pcDstAddr,&dst);
    }
    if(pcSrcAddr != NULL){
        ipsec_inet6_aton(AF_INET6, pcSrcAddr,&src);
    }
    new_ipv6_header->src[0]  = src.addr[0];
    new_ipv6_header->src[1]  = src.addr[1];
    new_ipv6_header->src[2]  = src.addr[2];
    new_ipv6_header->src[3]  = src.addr[3];
    new_ipv6_header->dest[0] = dst.addr[0];
    new_ipv6_header->dest[1] = dst.addr[1];
    new_ipv6_header->dest[2] = dst.addr[2];
    new_ipv6_header->dest[3] = dst.addr[3];
    char *data = (char *)(new_ipv6_header + 1);
#if IPSEC_EXTENSION_HEADER_TEST
    memcpy(data,extension_header,8);
    data = data + 8;
#endif//IPSEC_EXTENSION_HEADER_TEST
    memcpy(data,"hello,world",12);
    /*move all info to right,make room for ESP*/
    data_output = ipv6_out_data + 50;
    memmove(data_output, ipv6_out_data, len);
    memset(ipv6_out_data,0,8);
    uint32_t *data32 =  (uint32_t *)data_output;
    TRACE(0," ###########data init over############ ");
//    for(int i =0 ;i<len/4;i++)
//    {
//        printf("%x ",data32[i]);
//    }
    TRACE(0,"  ###########data out start############");
    //TRACE(0," This is data : %s ",data);
    int payload_offset,payload_size;
    spd_entry * spd = ipsec_spd_lookup_only_srcdst((ipsec_ipv6_header *)data_output,&(sasp_table_bases->outbound_spd));
    if(spd == NULL)TRACE(0,"don't find spd");
    ipsec_output_ipv6((unsigned char *)data_output, len, &payload_offset, &payload_size, src, dst, spd);
    data_input = data_output + payload_offset;
    packet_size = payload_size;
    data32 =  (uint32_t *)data_input;
    for(int i =0 ;i<payload_size/4+1;i++)
    {
        printf("%x ",data32[i]);
    }

}



int ipsec_test(void)
{
#ifdef IPSEC_EXTENSION_HEADER_TEST
    if(ipsec_init()) TRACE(0,"ipsec init fail");
    //TRACE(0,"ipsec init success");
    ipv6_outdata();
    //TRACE(0,"ipsec outdata success");
    ipv6_indata();
    //TRACE(0,"ipsec indata success");
#endif
#ifdef IPSEC_ESP_TEST
    if(ipsec_init()) TRACE(0,"ipsec init fail");
    TRACE(0,"ipsec init success");
    ipv6_indata();
#endif
#ifdef IPSEC_ESP_ENC_TEST
    if(ipsec_init()) TRACE(0,"ipsec init fail");
    TRACE(0,"ipsec init success");

#endif

    return 1;
}


#define ipsec_ip6_addr_set_hton(dest, src) do{(dest)->addr[0] = (src) == NULL ? 0 : lwip_htonl((src)->addr[0]); \
                                              (dest)->addr[1] = (src) == NULL ? 0 : lwip_htonl((src)->addr[1]); \
                                              (dest)->addr[2] = (src) == NULL ? 0 : lwip_htonl((src)->addr[2]); \
                                              (dest)->addr[3] = (src) == NULL ? 0 : lwip_htonl((src)->addr[3]); }while(0)

static spd_entry outbound_spd[IPSEC_MAX_SPD_ENTRIES] = {0} ;
static spd_entry inbound_spd[IPSEC_MAX_SPD_ENTRIES] = {0};

static sad_entry outbound_sad[IPSEC_MAX_SAD_ENTRIES] = {0};
static sad_entry inbound_sad[IPSEC_MAX_SAD_ENTRIES] = {0};
static db_set_netif *sasp_table_bases = NULL;
static char extension_header[8] = {0x06,0x00,0x05,0x02,0,0,0x01,0x00};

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

static void port_aton(char *src, unsigned short *dst)
{
    short temp = 0;
    while(*src != '\0'){
        temp = temp * 10 + (short)(*src - '0');
        src++;
    }
    *dst = temp;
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
    uint32_t iSpi = 0x00001234;
    sa_add->spi = lwip_htonl(iSpi);
    sa_add->sequence_number = 0;
    sa_add->replay_win = 0;
    sa_add->lifetime = 0;
    sa_add->path_mtu = 1450;
    sa_add->mode = IPSEC_TRANSPORT;
    sa_add->protocol = IPSEC_PROTO_ESP;
    int iEncType = 0;
    int iAuthType = 2;
    char pcAuthKey[40] = "F67D18F3180886A13C28047FC85FC5D900000000";
    char pcEncKey[24] = {0};
    char pcDstAddr[40] = "2409:8015:8029:25:ff28::44";

    if(iEncType == 2)
        sa_add->enc_alg = IPSEC_3DES;

    if(iAuthType == 2)
        sa_add->auth_alg = IPSEC_HMAC_SHA1;
    else if(iAuthType == 1)
        sa_add->auth_alg = IPSEC_HMAC_MD5;

    if(pcAuthKey != NULL)
        ipsec_test_dumpkey1((char *)pcAuthKey, (char *)&(sa_add->authkey),20);
//    for(i=0;i<20;i++)
//    {
//        printf("%02x ",sa_add->authkey[i]);
//    }
    if(pcEncKey != NULL){
//        ipsec_test_dumpkey1(pcEncKey, &(sa_add->enckey),24);
//        printf("\n");
//        for(i = 0; i < 24; i++)
//        {
//            printf("%02x ",sa_add->authkey[i]);
//        }
//        printf("\n");
    }
    /*if(pcSrcAddr != NULL)*/
    if(pcDstAddr != NULL){
        //ip6_addr_t temp = {0};
        ipsec_inet6_aton(AF_INET6, pcDstAddr,&sa_add->dest);
        //ipsec_ip6_addr_set_hton(&sa_add->dest,&temp);
    }
    ipsec_sad_add(sa_add, &(sasp_table_bases->inbound_sad));

    uint32_t iSpi2 = 0x00001234;
    sa_add->spi = lwip_htonl(iSpi2);
    char pcDstAddr2[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
    if(pcDstAddr2 != NULL){
        //ip6_addr_t temp2 = {0};
        ipsec_inet6_aton(AF_INET6, pcDstAddr2,&sa_add->dest);
        //ipsec_ip6_addr_set_hton(&sa_add->dest,&temp2);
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
    char pcDstAddr[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
    char pcSrcAddr[40] = "2409:8015:8029:25:ff28::44";
    char pcSrcPort[10] = "39667";
    char pcDstPort[10] = "5062";
    int iPolicyType = 2;
    int iProtoType = 1;
    int iDirType = 2;

    if(pcDstAddr != NULL){
        //ip6_addr_t dst_temp = {0};
        ipsec_inet6_aton(AF_INET6, pcDstAddr,&sp_add->dest);
        //ipsec_ip6_addr_set_hton(&sp_add->dest,&dst_temp);
    }
    if(pcSrcAddr != NULL){
        //ip6_addr_t src_temp = {0};
        ipsec_inet6_aton(AF_INET6, pcSrcAddr,&sp_add->src);
        //ipsec_ip6_addr_set_hton(&sp_add->src,&src_temp);
    }
    if(pcSrcPort != NULL){
        port_aton((char *)pcSrcPort, &(sp_add->src_port));
        sp_add->src_port = lwip_htons(sp_add->src_port);
    }
    if(pcDstPort != NULL){
        port_aton((char *)pcSrcPort, &(sp_add->dest_port));
        sp_add->dest_port = lwip_htons(sp_add->dest_port);
    }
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
            TRACE(0,"[%s %d]do not find sa,dest %d ,sp_add->protocol %d ",__func__,__LINE__,sp_add->dest.addr[0],sp_add->protocol);
        ipsec_spd_add(sp_add->src,  sp_add->dest,  sp_add->protocol, sp_add->src_port, sp_add->dest_port, sp_add->policy, sa, &(sasp_table_bases->inbound_spd));
    }
    if(iDirType == 2){
        sa = ipsec_sad_lookup(sp_add->dest,sp_add->protocol,0,&(sasp_table_bases->outbound_sad));
        printf(" ###########spd find sa over############ ");
        if(sa == NULL)
            TRACE(0,"[%s %d]do not find sa,dest %d ,sp_add->protocol %d ",__func__,__LINE__,sp_add->dest.addr[0],sp_add->protocol);
        ipsec_spd_add(sp_add->src, sp_add->dest,  sp_add->protocol, sp_add->src_port, sp_add->dest_port, sp_add->policy, sa, &(sasp_table_bases->outbound_spd));
        TRACE(0,"  ###########spd add over############ ");
    }
    memset((void *)sp_add,0,sizeof(spd_entry));
    char pcDstAddr1[40] = "2409:8015:8029:25:ff28::44";
    char pcSrcAddr1[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
    char pcSrcPort1[10] = "5358";
    char pcDstPort1[10] = "5063";
    iPolicyType = 2;
    iProtoType = 1;
    iDirType = 1;

    if(pcDstAddr1 != NULL){
        //ip6_addr_t dst_temp = {0};
        ipsec_inet6_aton(AF_INET6, pcDstAddr1,&sp_add->dest);
        //ipsec_ip6_addr_set_hton(&sp_add->dest,&dst_temp);
    }
    if(pcSrcAddr1 != NULL){
        //ip6_addr_t src_temp = {0};
        ipsec_inet6_aton(AF_INET6, pcSrcAddr1,&sp_add->src);
        //ipsec_ip6_addr_set_hton(&sp_add->src,&src_temp);
    }
    if(pcSrcPort1 != NULL){
        port_aton(pcSrcPort1, &(sp_add->src_port));
        sp_add->src_port = lwip_htons(sp_add->src_port);
    }
    if(pcDstPort1 != NULL){
        port_aton(pcSrcPort1, &(sp_add->dest_port));
        sp_add->dest_port = lwip_htons(sp_add->dest_port);
    }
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
            TRACE(0,"[%s %d]do not find sa,dest %d ,sp_add->protocol %d ",__func__,__LINE__,sp_add->dest.addr[0],sp_add->protocol);
        ipsec_spd_add(sp_add->src,  sp_add->dest,  sp_add->protocol, sp_add->src_port, sp_add->dest_port, sp_add->policy, sa, &(sasp_table_bases->inbound_spd));
    }
    if(iDirType == 2){
        sa = ipsec_sad_lookup(sp_add->dest,sp_add->protocol,0,&(sasp_table_bases->outbound_sad));
        if(sa == NULL)
            TRACE(0,"[%s %d]do not find sa,dest %d ,sp_add->protocol %d ",__func__,__LINE__,sp_add->dest.addr[0],sp_add->protocol);
        ipsec_spd_add(sp_add->src, sp_add->dest,  sp_add->protocol, sp_add->src_port, sp_add->dest_port, sp_add->policy, sa, &(sasp_table_bases->outbound_spd));
    }


    free(sp_add);
    return ;

}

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
    /*add spd and sad*/
    add_sad();
    //TRACE(0,"ipsec add sad success");
    add_spd();
    //TRACE(0,"ipsec add spd success");

    return 0;

}
static char x[10] = {0};

static unsigned char ip_pack[]={
    0x6e,0x08,0xb0,0xf2,0x00,0x40,0x32,0x3b,
    0x24,0x09,0x80,0x15,0x80,0x29,0x00,0x25,0xff,0x28,0x00,0x00,0x00,0x00,0x00,0x44,
    0x24,0x09,0x88,0x05,0x88,0x2a,0xdb,0x45,0xae,0x99,0x75,0xff,0xfe,0x10,0x35,0x66,
    /*ESP header*/
    0x00,0x00,0x12,0x34,0x00,0x00,0x00,0x01,
    /*TCP pack*/
    0x13,0xc6,0x9a,0xf3,0x12,0xf5,0x0f,0x8c,0xb2,0xc6,0xfb,0x64,0xa0,0x12,0x23,0x00,
    0xa3,0xb3,0x00,0x00,0x02,0x04,0x04,0x60,0x01,0x03,0x03,0x00,0x01,0x01,0x08,0x0a,
    0x01,0x6d,0xe7,0xfb,0xff,0xff,0x91,0x60,
    /*padding data*/
    0x01,0x02,0x02,
    /*next header*/
    0x06,
    /*AH IV*/
    0xd5,0x77,0x03,0xd3,0x91,0x42,0x5a,0xb2,0x21,0xd2,0x48,0x44

};
static unsigned char tcp_pack[40] = {
0x13,0xc6,0x9a,0xf3,0x12,0xf5,0x0f,0x8c,0xb2,0xc6,0xfb,0x64,0xa0,0x12,0x23,0x00,
0xa3,0xb3,0x00,0x00,0x02,0x04,0x04,0x60,0x01,0x03,0x03,0x00,0x01,0x01,0x08,0x0a,
0x01,0x6d,0xe7,0xfb,0xff,0xff,0x91,0x60
};

static void ipv6_outdata()
{
    unsigned char ipv6_out_data[104]={
0x6e,0x08,0xb0,0xf2,0x00,0x28,0x06,0x3b,
0x24,0x09,0x80,0x15,0x80,0x29,0x00,0x25,0xff,0x28,0x00,0x00,0x00,0x00,0x00,0x44,
0x24,0x09,0x88,0x05,0x88,0x2a,0xdb,0x45,0xae,0x99,0x75,0xff,0xfe,0x10,0x35,0x66,

0x13,0xc6,0x9a,0xf3,0x12,0xf5,0x0f,0x8c,0xb2,0xc6,0xfb,0x64,0xa0,0x12,0x23,0x00,
0xa3,0xb3,0x00,0x00,0x02,0x04,0x04,0x60,0x01,0x03,0x03,0x00,0x01,0x01,0x08,0x0a,
0x01,0x6d,0xe7,0xfb,0xff,0xff,0x91,0x60
/*len 80*/
};
    int payload_offset,payload_size;
    spd_entry * spd = NULL;
    ip6_addr_t src,dst;
    char pcDstAddr[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
    char pcSrcAddr[40] = "2409:8015:8029:25:ff28::44";
    unsigned char *pack;
    pack = ipv6_out_data+24;
    memmove(pack,ipv6_out_data,80);
    if(pcDstAddr != NULL){
    //ip6_addr_t dst_temp = {0};
    ipsec_inet6_aton(AF_INET6, pcDstAddr,&dst);
    //ipsec_ip6_addr_set_hton(&sp_add->dest,&dst_temp);
    }
    if(pcSrcAddr != NULL){
        //ip6_addr_t src_temp = {0};
        ipsec_inet6_aton(AF_INET6, pcSrcAddr,&src);
        //ipsec_ip6_addr_set_hton(&sp_add->src,&src_temp);
    }
    spd = ipsec_spd_lookup_only_srcdst((ipsec_ipv6_header *)pack, &(sasp_table_bases->outbound_spd));
    ipsec_output_ipv6(pack,80, &payload_offset, &payload_size, src, dst, spd);
//    uint32_t *data32 =  (uint32_t *)(pack + payload_offset);
//    printf("payload_offset %d payload_size %d \n",payload_offset, payload_size);
//    printf("\n");
//    for(int i =0 ;i<payload_size/4;i++)
//    {
//        printf("%x ",data32[i]);
//    }
//    printf("\n");
    printf("payload_offset %d payload_size %d \n",payload_offset, payload_size);
    unsigned char *data8 = pack + payload_offset;
    for(int i =0 ;i<payload_size-12;i++)
    {
        if(data8[i] != ip_pack[i])
            TRACE(0,"error outdata 0x%02x ip_pack 0x%02x i %d",data8[i],ip_pack[i],i);
    }
    ip_pack[47]++;
}
static void ipv6_indata()
{
    unsigned char ipv6_in_data[104] = {
    /*ipv6 header*/
    /*0x6e,0x08,0xb0,0xf2,0x00,0x40,0x32,0x3b,
    0x24,0x09,0x80,0x15,0x80,0x29,0x00,0x25,0xff,0x28,0x00,0x00,0x00,0x00,0x00,0x44,
    0x24,0x09,0x88,0x05,0x88,0x2a,0xdb,0x45,0xae,0x99,0x75,0xff,0xfe,0x10,0x35,0x66,*/
    /*ESP header*/
    0x00,0x00,0x12,0x34,0x00,0x00,0x00,0x01,
    /*TCP pack*/
    0x13,0xc6,0x9a,0xf3,0x12,0xf5,0x0f,0x8c,0xb2,0xc6,0xfb,0x64,0xa0,0x12,0x23,0x00,
    0xa3,0xb3,0x00,0x00,0x02,0x04,0x04,0x60,0x01,0x03,0x03,0x00,0x01,0x01,0x08,0x0a,
    0x01,0x6d,0xe7,0xfb,0xff,0xff,0x91,0x60,
    /*padding data*/
    0x01,0x02,0x02,
    /*next header*/
    0x06,
    /*AH IV*/
    0xd5,0x77,0x03,0xd3,0x91,0x42,0x5a,0xb2,0x21,0xd2,0x48,0x44
    /*len 64*/};
    static unsigned char x=1;
    ipv6_in_data[7] = x;
    int payload_offset,payload_size;
    spd_entry * spd = NULL;
    ip6_addr_t src,dst;
    char pcDstAddr[40] = "2409:8805:882a:db45:ae99:75ff:fe10:3566";
    char pcSrcAddr[40] = "2409:8015:8029:25:ff28::44";
    unsigned char *pack;
    const unsigned char *nexth=NULL;
    if(pcSrcAddr != NULL){
    ipsec_inet6_aton(AF_INET6, pcSrcAddr,&dst);
    }
    pack = ipv6_in_data;
    printf("ipv6_indata start");
    ipsec_input_ipv6(pack,64, &payload_offset, &payload_size, dst, &nexth, sasp_table_bases);
//    uint32_t *data32 =  (uint32_t *)(pack + payload_offset);
//    printf("\n");
//    for(int i =0 ;i<payload_size/4;i++)
//    {
//        printf("%x ",data32[i]);
//    }
//    printf("\n");
    printf("payload_offset %d payload_size %d  \n",payload_offset, payload_size);
    unsigned char *data8 = pack + payload_offset;
    for(int i =0 ;i<payload_size;i++)
    {
        if(data8[i] != tcp_pack[i])
            TRACE(0,"error indata 0x%02x tcp_pack 0x%02x i %d",data8[i],tcp_pack[i],i);
    }
    x++;
}

int ipsec_test(void)
{
    if(ipsec_init()) TRACE(0,"ipsec init fail");
    TRACE(0,"ipsec init success");
    int i = 100;
        printf("***********************************i %d\n",i);
        ipv6_outdata();
        TRACE(0,"ipsec outdata success");
        ipv6_indata();
        TRACE(0,"ipsec indata success");
    return 1;
}
#endif

