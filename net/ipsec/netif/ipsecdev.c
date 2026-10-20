/*
 * embedded IPsec
 * Copyright (c) 2003 Niklaus Schild and Christian Scheurer, HTI Biel/Bienne
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT
 * OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 *
 */

/** @file ipsecdev.c
 *  @brief IPsec network adapter for lwIP
 *
 *  @author Christian Scheurer <http://www.christianscheurer.ch> <BR>
 *
 *  <B>OUTLINE:</B>
 *
 *  This network interface will be inserted between the TCP/IP stack and the
 *  driver of the physical network adapter. With this, all inbound and outbound
 *  traffic can be intercepted and forwarded to the IPsec stack if required.
 *
 *  <B>IMPLEMENTATION:</B>
 *
 *  The main duty of ipsecdev device is to identify the network traffic and
 *  forward it to the appropriate protocol handler:
 *
 *     - AH/ESP => forward to ipsec_input()
 *     - IP traffic with policy BYPASS => forward to ip_input()
 *     - IP traffic with policy DISCARD, or traffic with policy APPLY but without
 *       IPsec header
 *
 *  To decide how packets must be processed, a lookup in the Security Policy
 *  Database is required. With this, all IPsec logic and IPsec related processing
 *  is put outside ipsecdev. The motivation is to separate IPsec processing from
 *  TCP/IP-Stack and network driver peculiarities.
 *  If the ipsec stack need to be ported to an other target, all major changes
 *  can be done in this module while the rest can be left untouched.
 *
 *  <B>NOTES:</B>
 *
 * This version of ipsecdev is able to handle traffic passed by a cs8900 driver
 * in combination with lwIP 0.6.3 STABLE. It has a similar structure as dumpdev
 * or cs9800if.
 *
 * This document is part of <EM>embedded IPsec<BR>
 * Copyright (c) 2003 Niklaus Schild and Christian Scheurer, HTI Biel/Bienne<BR>
 * All rights reserved.</EM><HR>
 */

#include "ipsec/debug.h"
#include "ipsec/ipsec.h"
#include "ipsec/util.h"
#include "ipsec/sa.h"
#include "ipsec/esp.h"
#include "netif/ipsecdev.h"

#if defined ( LWIP_SUPPORT ) || defined ( LITEOS_SOCKET_ENABLE )

#if ETHARP_SUPPORT_VLAN
#define ETH_HAD_OFFSET  (SIZEOF_ETH_HDR + SIZEOF_VLAN_HDR)
#else
#define ETH_HAD_OFFSET  (SIZEOF_ETH_HDR)
#endif

extern void lte_out_hw_checksum(uint8_t* packet, int len);

/**
 * This function is used to process incomming IP packets.
 *
 * This function is called by the physical network driver when a new packet has been
 * received. To decide how to handle the packet, the Security Policy Database
 * is called. ESP and AH packets are directly forwarded to ipsec_input() while other
 * packets must pass the SPD lookup.
 *
 * @param p      pbuf containing the received packet
 * @param inp    lwIP network interface data structure for this device. The structure must be
 *               initialized with IP, netmask and gateway address.
 * @return err_t return code
 */
err_t ipsecdev_input_ip6_lwip_wifi(struct pbuf *p, struct netif *inp)
{
    int ofs = 0;
    int len = 0;
    int retcode = IPSEC_STATUS_NOT_INITIALIZED;
    db_set_netif* db = NULL;
    //spd_entry* spd;
    if(p == NULL || inp == NULL)
    {
        return ERR_OK ;
    }
    /*get sad and spd table, only one netif so is 0*/
    db = ipsec_get_dbs(0);
    if(db == NULL){
        IPSEC_DEBUG_TRACE(0,"[%s %d ESP don't init]",__func__,__LINE__);
        return ERR_OK ;
    }

    /* check packet has data */
    if (p == NULL || p->payload == NULL) {
        IPSEC_LOG_ERR("ipsecdev_input",
                      IPSEC_STATUS_DATA_SIZE_ERROR,
                      ("Packet has no payload. Can't pass it to higher level protocol stacks."));
        return ERR_CONN ;
    }

    /* cannot handle chained pbufs */
    if (p->next != NULL) {
        IPSEC_LOG_ERR("ipsecdev_input",
                      IPSEC_STATUS_DATA_SIZE_ERROR,
                      ("can not handle chained pbuf - (packet must be < %d bytes )",
                      PBUF_POOL_BUFSIZE - PBUF_LINK_HLEN - IPSEC_ESP_MAX_LEN));
        /* in case of error, free pbuf and return ERR_OK as lwIP does */
        return ERR_CONN ;
    }

    ip6_addr_t dest;
    ipsec_ipv6_header* hdr = (ipsec_ipv6_header*)(p->payload + ETH_HAD_OFFSET);
    if(hdr->next_heard != 50)
    {
        return ERR_OK ;
    }
    __u16 ip_len = p->len - ETH_HAD_OFFSET;
    IPSEC_DEBUG_TRACE(0,"payload_size %d  %d",ip_len,p->tot_len - ETH_HAD_OFFSET);
    trace_in_data("ipsec_device_input in_data : ",hdr,ip_len);
    dest.addr[0]=(hdr->dest)[0];
    dest.addr[1]=(hdr->dest)[1];
    dest.addr[2]=(hdr->dest)[2];
    dest.addr[3]=(hdr->dest)[3];
    /* subject to IPSec processing? */
    retcode = ipsec_input_ipv6((__u8 *)hdr, ip_len, &ofs, &len, dest, db);
    if (retcode == IPSEC_STATUS_SUCCESS) {
        memmove(p->payload + ofs, p->payload ,ETH_HAD_OFFSET);
        if (pbuf_remove_header(p, ofs) != 0) {
            IPSEC_LOG_ERR("ipsecdev_input",
                          IPSEC_STATUS_FAILURE,
                          ("failed to remove IPSec header"));
            return ERR_BUF;
        }
        /*because ipsec pack have padding data and lwip need next_header,
          so ipsec_input_ipv6 don't overwrite padding date and next_header.
          but,padding date and next_header Uncounted length */
        IPSEC_DEBUG_TRACE(0,"payload_size %d ofs %d ",len,ofs);
        trace_out_data("ipsec_device_input out_data : ",((__u8*)p->payload + ETH_HAD_OFFSET ),len);
        pbuf_realloc(p,len + ETH_HAD_OFFSET);
        IPSEC_LOG_MSG("ipsecdev_input", ("fwd decapsulated IPsec packet"));

    } else {
        IPSEC_LOG_ERR("ipsecdev_input",
                      retcode,
                      ("error on ipsec_input() processing (retcode = %d)",
                      retcode));
        return ERR_CONN;
    }
    /* usually return ERR_OK as lwIP does */
    return ERR_OK;

}

/*deal p->payload*/
static err_t ipsecdev_output_ip6_deal_lwip_wifi(struct netif *netif, struct pbuf *p, spd_entry* relevant_sp)
{
    int ofs = 0;
    int len = 0;
    ipsec_status status = IPSEC_STATUS_NOT_INITIALIZED;
    __u16 space_overhead = 0;
    ip6_addr_t src,dest;
    unsigned char eth_had_data[ETH_HAD_OFFSET] = {0};
    /** backup of physical destination IP address (inner IP header may become encrypted) */
    ipsec_ipv6_header* hdr = (ipsec_ipv6_header*)(p->payload + ETH_HAD_OFFSET);
    /* RFC Conform IPSec Processing */
    switch(relevant_sp->policy) {
    case POLICY_APPLY:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_APPLY, ("POLICY_APPLY: processing IPsec packet")) ;

        /* add space to pbuf for AH/ESP overhead */
        if(relevant_sp->sa != NULL)
        {
            space_overhead = IPSEC_ESP_MAX_LEN;
            if(relevant_sp->sa->enc_alg == 0)
                space_overhead -= IPSEC_ESP_IV_SIZE;
            if(relevant_sp->sa->authkey == 0)
                space_overhead -= IPSEC_AUTH_ICV;
        }

        IPSEC_DEBUG_TRACE(0,"payload_size %d  %d",p->len - ETH_HAD_OFFSET,p->tot_len - ETH_HAD_OFFSET);
        //trace_in_data("ipsec_device_output in_data : ",hdr,p->len - ETH_HAD_OFFSET);
        memcpy(eth_had_data, p->payload, ETH_HAD_OFFSET);
        if (pbuf_add_header(p, space_overhead) != 0) {
            IPSEC_LOG_ERR("ipsecdev_output", IPSEC_AUDIT_FAILURE, ("failed to add space for ESP data to pbuf"));
            //pbuf_free(p);
            return ERR_MEM;
        }

        src.addr[0]=(hdr->src)[0];
        src.addr[1]=(hdr->src)[1];
        src.addr[2]=(hdr->src)[2];
        src.addr[3]=(hdr->src)[3];
        dest.addr[0]=(hdr->dest)[0];
        dest.addr[1]=(hdr->dest)[1];
        dest.addr[2]=(hdr->dest)[2];
        dest.addr[3]=(hdr->dest)[3];
        status = (ipsec_status)ipsec_output_ipv6((__u8*)hdr, p->len - space_overhead -ETH_HAD_OFFSET, &ofs, &len, src, dest, relevant_sp, IPSEC_HEAD_SPACE);
        IPSEC_DEBUG_TRACE(0,"payload_offset %d payload_size %d ",ofs, len);
        trace_out_data("ipsec_device_output out_data : ",((__u8*)hdr+ofs),len);
        memcpy(((__u8*)hdr + ofs - ETH_HAD_OFFSET), eth_had_data, ETH_HAD_OFFSET);
        /* todo: check length of output after ipsec is applied and remove unneeded space */
        if (status == IPSEC_STATUS_SUCCESS) {
            /* remove unused space (likely to occur in ESP mode due to variable padding.)
            ipsec_output_impl should guarantee that any extra space is at the FRONT of p->payload */
            space_overhead = ((char*)hdr + ofs- ETH_HAD_OFFSET) - (char*)p->payload;
            if (pbuf_remove_header(p, space_overhead) != 0) {
                IPSEC_LOG_ERR("ipsecdev_output", IPSEC_AUDIT_FAILURE, ("failed to remove unnecessary IPSec space"));
            }
            IPSEC_LOG_MSG("ipsec_output", ("fwd IPsec packet to HW mapped device") );
        } else {
            IPSEC_LOG_ERR("ipsec_output", status, ("error on ipsec_output() processing"));
            return ERR_CONN;
        }
        return ERR_OK;
    case POLICY_DISCARD:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_DISCARD, ("POLICY_DISCARD: dropping packet")) ;
        break;
    case POLICY_BYPASS:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_BYPASS, ("POLICY_BYPASS: forwarding packet to ip_output")) ;
        break;
    default:
        IPSEC_LOG_ERR("ipsecdev_output", IPSEC_STATUS_FAILURE, ("POLICY_DIRCARD: dropping packet")) ;
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_FAILURE, ("unknown Security Policy: dropping packet")) ;
    }
    IPSEC_LOG_ERR(-1, "ipsecdev_output", ("return = %d", ERR_CONN) );
    return ERR_CONN;

}
/**
 * This function is used to send a packet out to the network device.
 *
 * IPsec processing for outbound traffic is done here before forwarding the IP packet
 * to the physical network device. The SPD is queried in order to know how
 * the packet must be handled.
 *
 * @param  netif   initialized lwIP network interface data structure of this device
 * @param  p       pbuf containing a complete IP packet as payload
 * @param  ipaddr  destination IP address
 * @return err_t   status
 */
/*creat send_ipsec_pbuf*/
err_t ipsecdev_output_ip6_lwip_wifi(struct netif *netif, struct pbuf *p,struct pbuf **send_p)
{
    spd_entry* relevant_sp = NULL;
    db_set_netif* db = NULL;
    struct pbuf * new_p = NULL;
    err_t err = 0;
    ipsec_ipv6_header* hdr = (ipsec_ipv6_header*)(p->payload + ETH_HAD_OFFSET);

    if(p == NULL || netif == NULL || p->len < 44 + ETH_HAD_OFFSET)/* 44 = IP6_HEADER(40) + TCP/UDP port (4) */
    {
        return ERR_CONN ;
    }
    /*get sad and spd table,only one netif so is 0*/
    db = ipsec_get_dbs(0);
    if(db == NULL){
        /*don't need ipsec*/
        return ERR_OK ;
    }
    /*check it have spd*/
    //relevant_sp = ipsec_spd_lookup_only_srcdst(hdr, &(db->outbound_spd));
    relevant_sp = ipsec_spd_lookup(hdr, &(db->outbound_spd));
    if (relevant_sp == NULL ) {
        /*don't need ipsec*/
        return ERR_OK ;
    }
    if(relevant_sp->sa == NULL){
        printf("[%s %d] error sa is NULL\n",__func__,__LINE__);
        return ERR_CONN;
    }

    /* pbuf reference check */
//    if(p->ref != 1) {
//        IPSEC_LOG_ERR("ipsecdev_output",
//                      IPSEC_STATUS_DATA_SIZE_ERROR,
//                      ("can not handle pbuf->ref != 1 - p->ref == %d", p->ref));
//        return ERR_CONN;
//    }

    /* chained pbuf check */
    if(p->tot_len > IPSEC_MTU){
        IPSEC_LOG_ERR("ipsecdev_output", IPSEC_STATUS_DATA_SIZE_ERROR, ("can not handle chained pbuf - use pbuf size of %d bytes", IPSEC_MTU));
        return ERR_CONN;
    }
    /*don't deal with p->next,so put it in a buf*/
    /*because modifying data affects tcp Pointers, so create a new pbuf*/
    IPSEC_DEBUG_TRACE(0,"payload_size %d  %d",p->len,p->tot_len);
    new_p = pbuf_alloc(IPSEC_ESP_MAX_LEN, p->tot_len, PBUF_RAM);
    if (new_p == NULL) {
        printf("[%s %d] error can't alloc new_p\n",__func__,__LINE__);
        return ERR_MEM;
    }
    /*copy payload*/
    new_p->len = pbuf_copy_partial(p, new_p->payload, p->tot_len, 0);
    if(new_p->len != p->tot_len){
        printf("[%s %d] error can't cpoy payload\n",__func__,__LINE__);
        return ERR_MEM;
    }
    /*set other parameter*/
    new_p->tot_len = new_p->len;
    new_p->next    = NULL;
    new_p->flags   = p->flags;
    new_p->ref     = p->ref;
    new_p->if_idx  = p->if_idx;
    new_p->type_internal = p->type_internal;

    /*deal new_p*/
    err = ipsecdev_output_ip6_deal_lwip_wifi(netif, new_p, relevant_sp);
    if(err != ERR_OK){
        pbuf_free(new_p);
        return err;
    }
    *send_p = new_p;
    return err;
}


/**/
unsigned char ipsecdev_tcp_header_lwip_wifi(struct tcp_seg *seg, struct tcp_pcb *pcb, struct netif *netif)
{
    spd_entry* relevant_sp = NULL;
    db_set_netif* db = NULL;
    int inner_len = seg->p->len ;
    /*get sad and spd table,only one netif so is 0*/
    if(seg == NULL || pcb == NULL || netif == NULL)
    {
        return ERR_OK;
    }
    db = ipsec_get_dbs(0);
    if(db == NULL){
        /*don't need ipsec*/
        return ERR_OK ;
    }
    /*check it have spd*/
    //relevant_sp = ipsec_spd_lookup_only_srcdst(hdr, &(db->outbound_spd));
    //relevant_sp = ipsec_spd_lookup(hdr, &(db->outbound_spd));
    relevant_sp = ipsec_spd_lookup_tcpheader(&(db->outbound_spd), pcb->local_ip.u_addr.ip6,pcb->remote_ip.u_addr.ip6,pcb->local_port, pcb->remote_port);
    if (relevant_sp == NULL) {
        /*don't need ipsec*/
        printf("relevant_sp is NULL\n");
        return ERR_OK ;
    }
    if(relevant_sp->sa == NULL){
        printf("sa is NULL\n");
        return ERR_OK;
    }
    if(seg->p->next != NULL)
    {
        printf("p->next is not  NULL\n");
        return ERR_OK;
    }
    __u8 padd_len = 0;
    __u8 *padd_len_ptr = NULL;
    if(relevant_sp->sa->auth_alg != 0)
    {
        padd_len_ptr = ((__u8 *)seg->p->payload + inner_len - IPSEC_AUTH_ICV - 2);/*2 is padd_len and next_header*/
        padd_len = *(padd_len_ptr) + IPSEC_AUTH_ICV + 2 ;/*2 is padd_len and next_header*/
    }

    return padd_len;
}



int ipsecdev_input_ip6_lwip_lte(uint8_t *pack, int packsize, int *ofs, int *len)
{
    int retcode = IPSEC_STATUS_NOT_INITIALIZED;
    db_set_netif* db = NULL;
    //spd_entry* spd;
    if(pack== NULL || packsize == 0 || ofs == NULL || len == NULL)
    {
        return ERR_CONN ;
    }
    /*get sad and spd table, only one netif so is 0*/
    db = ipsec_get_dbs(0);
    if(db == NULL){
        IPSEC_DEBUG_TRACE(0,"[%s %d ESP don't init]",__func__,__LINE__);
        return ERR_CONN ;
    }

    ip6_addr_t dest;
    ipsec_ipv6_header* hdr = (ipsec_ipv6_header*)pack;
    if(hdr->next_heard != 0x32)/* 0x32 is IPSEC-ESP */
    {
        return ERR_OK ;
    }

    __u16 ip_len = packsize;
    IPSEC_DEBUG_TRACE(0,"payload_size %d ",ip_len);
    //trace_in_data("ipsec_device_input in_data : ",hdr,ip_len);
    memcpy(&dest, hdr->dest, sizeof(ip6_addr_t));

    /* subject to IPSec processing? */
    retcode = ipsec_input_ipv6((__u8 *)hdr, ip_len, ofs, len, dest, db);
    if (retcode == IPSEC_STATUS_SUCCESS) {

        /*because ipsec pack have padding data and lwip need next_header,
          so ipsec_input_ipv6 don't overwrite padding date and next_header.
          but,padding date and next_header Uncounted length */
        IPSEC_DEBUG_TRACE(0,"payload_size %d ofs %d ",*len, *ofs);
        //trace_out_data("ipsec_device_input out_data : ",((__u8*)pack + *ofs), *len);

        IPSEC_LOG_MSG("ipsecdev_input", ("fwd decapsulated IPsec packet"));

    } else {
        IPSEC_LOG_ERR("ipsecdev_input",
                      retcode,
                      ("error on ipsec_input() processing (retcode = %d)",
                      retcode));
        return ERR_CONN;
    }
    /* usually return ERR_OK as lwIP does */
    return ERR_OK;

}

int ipsecdev_output_checkdata_lwip_lte(uint8_t *pack, int packsize, int *header_space)
{
    if(pack == NULL || packsize <= 0 || header_space == NULL)
    {
        return ERR_CONN ;
    }
    spd_entry* relevant_sp = NULL;
    db_set_netif* db = NULL;
    ipsec_ipv6_header* hdr = (ipsec_ipv6_header*)pack;
    db = ipsec_get_dbs(0);
    if(db == NULL){
        /*don't need ipsec*/
        return ERR_CONN ;
    }
    relevant_sp = ipsec_spd_lookup(hdr, &(db->outbound_spd));
    if (relevant_sp == NULL ) {
        /*don't need ipsec*/
        return ERR_CONN ;
    }
    if(relevant_sp->sa == NULL){
        printf("[%s %d] error sa is NULL\n",__func__,__LINE__);
        return ERR_CONN;
    }
    *header_space = 8;
    if(relevant_sp->sa->enc_alg == IPSEC_3DES)
        *header_space += 8;


    return ERR_OK;
}

int ipsecdev_output_ip6_lwip_lte(uint8_t *pack, int packsize, int *ofs, int *len)
{
    if(pack == NULL || packsize == 0 || ofs == NULL || len == NULL)
    {
        return ERR_CONN ;
    }
    ipsec_status status = IPSEC_STATUS_NOT_INITIALIZED;
    spd_entry* relevant_sp = NULL;
    db_set_netif* db = NULL;
    ip6_addr_t src = {0},dest = {0};
    ipsec_ipv6_header* hdr = (ipsec_ipv6_header*)pack;
    db = ipsec_get_dbs(0);
    if(db == NULL){
        /*don't need ipsec*/
        return ERR_CONN ;
    }
    relevant_sp = ipsec_spd_lookup(hdr, &(db->outbound_spd));
    if (relevant_sp == NULL ) {
        /*don't need ipsec*/
        return ERR_CONN ;
    }
    if(relevant_sp->sa == NULL){
        printf("[%s %d] error sa is NULL\n",__func__,__LINE__);
        return ERR_CONN;
    }


    switch(relevant_sp->policy) {
    case POLICY_APPLY:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_APPLY, ("POLICY_APPLY: processing IPsec packet")) ;

        IPSEC_DEBUG_TRACE(0,"payload_size %d",packsize);
        //trace_in_data("ipsec_device_output in_data : ",hdr,packsize);
        //memcpy(eth_had_data, dev->d_buf, dev->d_llhdrlen);
        memcpy(&dest, hdr->dest, sizeof(ip6_addr_t));
        memcpy(&src, hdr->src, sizeof(ip6_addr_t));
        /*move ip header*/
        //memmove(((char *)hdr + space_overhead), hdr,dev->d_len - dev->d_llhdrlen);
        //memmove(((char *)hdr - space_overhead), hdr, 40);/*40 is ip6 header len*/
        //hdr = (ipsec_ipv6_header*)((char *)hdr + space_overhead);

        status = (ipsec_status)ipsec_output_ipv6((__u8*)hdr, packsize, ofs, len, src, dest, relevant_sp, IPSEC_HEAD_TAIL_SPACE);
        IPSEC_DEBUG_TRACE(0,"payload_offset %d payload_size %d ",*ofs, *len);
        //memcpy(((__u8*)dev->d_buf + dev->d_llhdrlen), hdr + ofs, ETH_HAD_OFFSET);
        //trace_out_data("ipsec_device_output out_data : ",((__u8*)pack + *ofs), *len);

        /* todo: check length of output after ipsec is applied and remove unneeded space */
        if (status == IPSEC_STATUS_SUCCESS) {
            /* remove unused space (likely to occur in ESP mode due to variable padding.)
            ipsec_output_impl should guarantee that any extra space is at the FRONT of p->payload */
            //dev->d_buf = dev->d_buf + ofs;
            IPSEC_LOG_MSG("ipsec_output", ("fwd IPsec packet to HW mapped device") );
        } else {
            IPSEC_LOG_ERR("ipsec_output", status, ("error on ipsec_output() processing"));
            //memmove(((char *)hdr + space_overhead), hdr,dev->d_len - dev->d_llhdrlen);
            return 1;
        }
        return 0;
    case POLICY_DISCARD:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_DISCARD, ("POLICY_DISCARD: dropping packet")) ;
        break;
    case POLICY_BYPASS:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_BYPASS, ("POLICY_BYPASS: forwarding packet to ip_output")) ;
        break;
    default:
        IPSEC_LOG_ERR("ipsecdev_output", IPSEC_STATUS_FAILURE, ("POLICY_DIRCARD: dropping packet")) ;
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_FAILURE, ("unknown Security Policy: dropping packet")) ;
    }

    IPSEC_LOG_ERR(-1, "ipsecdev_output", ("return = %d", 1) );
    return 1;

}

static int copy_pbuf_to_buf(void *buf, struct pbuf *p, uint32_t offset, uint32_t len)
{
    if(buf == NULL || p == NULL || len <= 0){
        return -1;
    }

    /* Skip to the I/O buffer containing the data offset */
    while (p != NULL && offset > p->len){
        offset -= p->len;
        p       = p->next;
    }

    uint32_t temp_len = 0,copy_len = 0;
    while (p != NULL && len > 0){
        if(len < p->len - offset)
            temp_len = len;
        else
            temp_len = p->len - offset;
        memcpy(buf + copy_len, p->payload + offset, temp_len);
        p         = p->next;
        len      -= temp_len;
        copy_len += temp_len;
        offset = 0;
    }

    return copy_len;

}

static int copy_buf_to_pbuf(struct pbuf *p, void *buf, uint32_t offset, uint32_t len)
{
    if(buf == NULL || p == NULL || len <= 0){
        return -1;
    }

    /* Skip to the I/O buffer containing the data offset */
    while (p != NULL && offset > p->len){
        offset -= p->len;
        p       = p->next;
    }

    uint32_t temp_len = 0,copy_len = 0;
    struct pbuf *temp_p = p;
    while (temp_p!= NULL && len > 0){
        if(len < temp_p->len - offset)
            temp_len = len;
        else
            temp_len = temp_p->len - offset;
        memcpy(temp_p->payload + offset, buf + copy_len, temp_len);
        temp_p    = temp_p->next;
        len      -= temp_len;
        copy_len += temp_len;
        offset = 0;
    }

    if(len > 0 && temp_p == NULL ){
        while(p->next != NULL)
            p = p->next;

            /*alloc iob*/
            temp_p = pbuf_alloc(PBUF_RAW, len, PBUF_RAM);
            if(temp_p == NULL){
                printf("[%s %d]alloc pbuf fail\n",__func__,__LINE__);
                return -1;
            }
            /* set iob */
            p->next = temp_p;
            memcpy(temp_p->payload + offset, buf + copy_len, len);
            temp_p->len = len;
            temp_p->tot_len = p->tot_len;
            copy_len += len;
    }

    return copy_len;
}

int ipsecdev_input_ip6_ipfrag(struct pbuf *p)
{
    if(p == NULL || p->payload == NULL || p->len < IPSEC_MIN_IPv6HDR_SIZE)
    {
        return -1;
    }
    int retcode = IPSEC_STATUS_NOT_INITIALIZED, ofs = 0, len = 0;
    db_set_netif* db = NULL;
    spd_entry* relevant_sp = NULL;
    struct pbuf *q = NULL;
    ipsec_ipv6_header *ipv6_hdr = NULL,*new_ipv6_hdr = NULL;
    uint8_t *ipv6_data = NULL;
    uint16_t ip_len = 0,old_tot_len = 0;
    ip6_addr_t dest= {0};
#ifdef IPSEC_DEBUG
    //print_iob_data(dev);
#endif
    db = ipsec_get_dbs(0);
    if(db == NULL){
        /*don't need ipsec*/
        return 0 ;
    }
    /*check it have spd*/
    if(p->len < IPSEC_MIN_IPv6HDR_SIZE + sizeof(ipsec_ipv6_ESP_header) + IPSEC_TCPUDP_PORTLEN){
        printf("[%s %d]p->len error\n",__func__,__LINE__);
        return -1;
    }
    else{
        ipv6_hdr = (ipsec_ipv6_header *)(p->payload);
    }
    IPSEC_DEBUG_TRACE(0,"[%s %d]\n",__func__,__LINE__);
    relevant_sp = ipsec_spd_lookup(ipv6_hdr, &(db->inbound_spd));
    if (relevant_sp == NULL ) {
        /*don't need ipsec*/
        return 0 ;
    }
    if(relevant_sp->sa == NULL){
        IPSEC_DEBUG_TRACE(0,"[%s %d] error sa is NULL\n",__func__,__LINE__);
        return -1;
    }
    /* copy data */
    ipv6_data = (uint8_t *)malloc(p->tot_len);
    if(ipv6_data == NULL){
        printf("[%s %d]malloc fail\n",__func__,__LINE__);
        return -1;
    }
    ip_len = copy_pbuf_to_buf((void *)ipv6_data, p, 0, p->tot_len);
    if(ip_len != p->tot_len){
        printf("[%s %d]copy data fail\n",__func__,__LINE__);
        free(ipv6_data);
        return -1;
    }
    IPSEC_DEBUG_TRACE(0,"ip_len %d  ",ip_len);
    trace_in_data("ipsecdev_input_ip6_ipfrag in_data : ",ipv6_data,ip_len);
    memcpy(&dest, &ipv6_hdr->dest, sizeof(ip6_addr_t));
    retcode = ipsec_input_ipv6((__u8 *)ipv6_data, ip_len, &ofs, &len, dest, db);
    if(retcode != IPSEC_STATUS_SUCCESS || ofs == 0 || len == 0)
    {
        IPSEC_LOG_ERR("ipsecdev_input_ip6_ipfrag",
                      retcode,
                      ("error on ipsec_input() processing (retcode = %d)",
                      retcode));
        free(ipv6_data);
        return -1;
    }
    IPSEC_DEBUG_TRACE(0,"len %d ",len);
    trace_out_data("ipsecdev_input_ip6_ipfrag out_data : ",ipv6_data+ofs,len);
    /* now, ipv6_data is ip pack,copy data to iob */
    ip_len = copy_buf_to_pbuf(p, (void *)ipv6_data + ofs, ofs, len);
    if(ip_len != len)
    {
        printf("[%s %d]copy data fail\n",__func__,__LINE__);
        free(ipv6_data);
        return -1;
    }

    /* remove header and tail */
    pbuf_remove_header(p,ofs);
    pbuf_realloc(p,len);

#ifdef IPSEC_DEBUG
    //print_iob_data(dev);
#endif
    free(ipv6_data);
    ipv6_data = NULL;
    return 0;
}
#include "hal_trace.h"
int ipsecdev_output_ip6_ipfrag(struct pbuf *p)
{
    if(p == NULL || p->payload == NULL ){
        return 1;
    }
#if 0
    FAR struct eth_hdr_s *eth_hdr = (struct eth_hdr_s *)dev->d_buf;
    if(eth_hdr->type != HTONS(ETHTYPE_IP6))
    {
        return 0;
    }
    if(dev->d_len <= 44 + dev->d_llhdrlen)
    {
        return 1;
    }
#endif
    printf("payload_size %d pbuf len %d",p->tot_len,p->len);

    spd_entry* relevant_sp = NULL;
    db_set_netif* db = NULL;
    ipsec_ipv6_header* hdr = (ipsec_ipv6_header*)(p->payload);
    db = ipsec_get_dbs(0);

    //int retcode = IPSEC_STATUS_NOT_INITIALIZED, ofs = 0, len = 0;
    //db_set_netif* db = NULL;
    //spd_entry* relevant_sp = NULL;
    //struct iob_s *iob = NULL;
    //ipsec_ipv6_header *ipv6_hdr = NULL,*new_ipv6_hdr = NULL;
    uint8_t *ipv6_data = NULL;
    uint16_t ip_len = 0;
    //ip6_addr_t dest= {0};

    if(db == NULL){
        /*don't need ipsec*/
        return 0 ;
    }
    /*check it have spd*/
    //relevant_sp = ipsec_spd_lookup_only_srcdst(hdr, &(db->outbound_spd));
    relevant_sp = ipsec_spd_lookup(hdr, &(db->outbound_spd));
    if (relevant_sp == NULL ) {
        /*don't need ipsec*/
        return 0 ;
    }
    if(relevant_sp->sa == NULL){
        printf("[%s %d] error sa is NULL\n",__func__,__LINE__);
        return 1;
    }

#ifdef IPSEC_TRACE_PACKET_DATA_DEBUG
    print_iob_data(dev);
#endif

    /* copy data */
    ipv6_data = (uint8_t *)malloc(p->tot_len + IPSEC_ESP_MAX_LEN);
    if(ipv6_data == NULL){
        printf("[%s %d]malloc fail\n",__func__,__LINE__);
        return -1;
    }
    ip_len = copy_pbuf_to_buf((void *)ipv6_data + IPSEC_ESP_HEAD_LEN, p, 0, p->tot_len);
    if(ip_len != p->tot_len){
        printf("[%s %d]copy data fail\n",__func__,__LINE__);
        free(ipv6_data);
        return -1;
    }
    hdr = (ipsec_ipv6_header*)(ipv6_data + IPSEC_ESP_HEAD_LEN);
    //hdr->v_DS_ECN_FL |= 0x00008008;
    ipsec_status status = IPSEC_STATUS_NOT_INITIALIZED;
    __u16 space_overhead = 0;
    ip6_addr_t src = {0},dest = {0};
    //unsigned char eth_had_data[ETH_HAD_OFFSET] = {0};
    int ofs = 0;
    int len = 0;

    memcpy(&dest, hdr->dest, sizeof(ip6_addr_t));
    memcpy(&src, hdr->src, sizeof(ip6_addr_t));

    printf("payload_size %d",p->tot_len);

    /*add check sum*/
    if(hdr->next_heard == 0x11){
        lte_out_hw_checksum( (uint8_t * )hdr, p->tot_len);
    }

    switch(relevant_sp->policy) {
    case POLICY_APPLY:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_APPLY, ("POLICY_APPLY: processing IPsec packet")) ;

        IPSEC_DEBUG_TRACE(0,"payload_size %d",p->tot_len);
        trace_in_data("ipsecdev_output_ip6_ipfrag in_data : ",hdr,p->tot_len);

        status = (ipsec_status)ipsec_output_ipv6((__u8*)hdr, p->tot_len, &ofs, &len, src, dest, relevant_sp, IPSEC_HEAD_TAIL_SPACE);
        IPSEC_DEBUG_TRACE(0,"payload_offset %d payload_size %d ",ofs, len);
        trace_out_data("ipsecdev_output_ip6_ipfrag out_data : ",((__u8*)hdr + ofs), len);
        if(ofs != -IPSEC_ESP_HEAD_LEN )printf("[%s %d]\n",__func__,__LINE__);

        /* todo: check length of output after ipsec is applied and remove unneeded space */
        if (status == IPSEC_STATUS_SUCCESS) {
            /* remove unused space (likely to occur in ESP mode due to variable padding.)
            ipsec_output_impl should guarantee that any extra space is at the FRONT of p->payload */
            ip_len = copy_buf_to_pbuf(p, (void *)hdr + ofs, 0, len);
            if(ip_len != len)
            {
                printf("[%s %d]copy data fail\n",__func__,__LINE__);
                free(ipv6_data);
                return -1;
            }
            /* The data has been copied to the iob */
            /*set first iob*/
            p->tot_len = len;
            free(ipv6_data);
            ipv6_data = NULL;
            IPSEC_LOG_MSG("ipsec_output", ("fwd IPsec packet to HW mapped device") );
            return 0;
        } else {
            IPSEC_LOG_ERR("ipsec_output", status, ("error on ipsec_output() processing"));
            free(ipv6_data);
            //memmove(((char *)hdr + space_overhead), hdr,dev->d_len - dev->d_llhdrlen);
            return 1;
        }
        return 0;
    case POLICY_DISCARD:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_DISCARD, ("POLICY_DISCARD: dropping packet")) ;
        break;
    case POLICY_BYPASS:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_BYPASS, ("POLICY_BYPASS: forwarding packet to ip_output")) ;
        break;
    default:
        IPSEC_LOG_ERR("ipsecdev_output", IPSEC_STATUS_FAILURE, ("POLICY_DIRCARD: dropping packet")) ;
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_FAILURE, ("unknown Security Policy: dropping packet")) ;
    }
}

#else /* LWIP_SUPPORT */

#include <nuttx/net/netdev.h>
#include "string.h"
#include "hal_trace.h"
#include "stdio.h"
int ipsecdev_input_ip6(__u8 *pack, int packsize, int *ofs, int *len)
{
    if(pack== NULL || packsize == 0)
    {
        return 1;
    }
    /*check d_len input don't need*/
    // if (dev->d_len >= MAX_NETDEV_PKTSIZE - dev->llhdrlen - IPSEC_ESP_MAX_LEN) {
    //     IPSEC_LOG_ERR("ipsecdev_input",
    //                   IPSEC_STATUS_DATA_SIZE_ERROR,
    //                   ("can not handle chained pbuf - (packet must be < %d bytes )",
    //                   MAX_NETDEV_PKTSIZE - dev->llhdrlen - IPSEC_ESP_MAX_LEN));
    //     /* in case of error, free pbuf and return ERR_OK as lwIP does */
    //     return 1 ;
    // }
    int retcode = IPSEC_STATUS_NOT_INITIALIZED;
    db_set_netif* db = NULL;
    sad_entry       *sa = NULL;
    __u32           spi=0 ;
    //spd_entry* spd;

    /*get sad and spd table, only one netif so is 0*/
    db = ipsec_get_dbs(0);
    if(db == NULL){
        IPSEC_DEBUG_TRACE(0,"[%s %d ESP don't init]",__func__,__LINE__);
        return 0 ;
    }

    ip6_addr_t dest;
    ipsec_ipv6_header* hdr = (ipsec_ipv6_header*)pack;
    /*check is esp packet*/
    if(hdr->next_heard != 50)
    {
        return 0 ;
    }
    __u16 ip_len = packsize;
    IPSEC_DEBUG_TRACE(0,"payload_size %d ",ip_len);

    memcpy(dest, hdr->dest, sizeof(ip6_addr_t));
    ipsec_ipv6_ESP_header * esp_hearder = (ipsec_ipv6_ESP_header *)(hdr + 1);
    spi = esp_hearder->spi;
    sa = ipsec_sad_lookup(dest, IPSEC_PROTO_ESP, spi, &db->inbound_sad) ;
    if(sa == NULL) {
        return 0;
    }

    //trace_in_data("ipsec_device_input in_data : ",hdr,ip_len);
    /* subject to IPSec processing? */
    retcode = ipsec_input_ipv6((__u8 *)hdr, ip_len, ofs, len, dest, db);
    if (retcode == IPSEC_STATUS_SUCCESS && ofs != 0 && len != 0) {
        /*because ipsec pack have padding data and lwip need next_header,
          so ipsec_input_ipv6 don't overwrite padding date and next_header.
          but,padding date and next_header Uncounted length */
        IPSEC_DEBUG_TRACE(0,"payload_size %d ofs %d ", *len, *ofs);
        //trace_out_data("ipsec_device_input out_data : ",((unsigned char *)pack + *ofs ),*len);
        IPSEC_LOG_MSG("ipsecdev_input", ("fwd decapsulated IPsec packet"));

    } else {
        IPSEC_LOG_ERR("ipsecdev_input",
                      retcode,
                      ("error on ipsec_input() processing (retcode = %d)",
                      retcode));
        return 1;
    }
    /* usually return ERR_OK as lwIP does */
    return 0;
}

int ipsecdev_output_ip6(struct net_driver_s *dev, int * offset)
{
    if(dev == NULL || dev->d_buf == NULL ){
        return 1;
    }
    #if 0
    FAR struct eth_hdr_s *eth_hdr = (struct eth_hdr_s *)dev->d_buf;
    if(eth_hdr->type != HTONS(ETHTYPE_IP6))
    {
        return 0;
    }
    if(dev->d_len <= 44 + dev->d_llhdrlen)
    {
        return 1;
    }
    #endif
    if((((FAR struct ipv6_hdr_s *)dev->d_buf)->vtc & IP_VERSION_MASK) != IPv6_VERSION){
        return 0;
    }
    /*check d_len*/
//    if (dev->d_len > MAX_NETDEV_PKTSIZE + CONFIG_NET_GUARDSIZE) {
//        IPSEC_LOG_ERR("ipsecdev_input",
//                   IPSEC_STATUS_DATA_SIZE_ERROR,
//                   ("can not handle chained pbuf - (packet must be < %d bytes )",
//                   MAX_NETDEV_PKTSIZE - dev->d_llhdrlen - IPSEC_ESP_MAX_LEN));
//        /* in case of error, free pbuf and return ERR_OK as lwIP does */
//        return 1 ;
//    }
    spd_entry* relevant_sp = NULL;
    db_set_netif* db = NULL;
    ipsec_ipv6_header* hdr = (ipsec_ipv6_header*)dev->d_buf;
    db = ipsec_get_dbs(0);
    if(db == NULL){
        /*don't need ipsec*/
        return 0 ;
    }
    /*check it have spd*/
    //relevant_sp = ipsec_spd_lookup_only_srcdst(hdr, &(db->outbound_spd));
    relevant_sp = ipsec_spd_lookup(hdr, &(db->outbound_spd));
    if (relevant_sp == NULL ) {
        /*don't need ipsec*/
        return 0 ;
    }
    if(relevant_sp->sa == NULL){
        printf("[%s %d] error sa is NULL\n",__func__,__LINE__);
        return 1;
    }

    ipsec_status status = IPSEC_STATUS_NOT_INITIALIZED;
    __u16 space_overhead = 0;
    ip6_addr_t src = {0},dest = {0};
    //unsigned char eth_had_data[ETH_HAD_OFFSET] = {0};
    int ofs = 0;
    int len = 0;

    switch(relevant_sp->policy) {
    case POLICY_APPLY:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_APPLY, ("POLICY_APPLY: processing IPsec packet")) ;

        /* add space to pbuf for AH/ESP overhead */
        if(relevant_sp->sa != NULL){
            space_overhead += 8;/*esp header len*/
            if(relevant_sp->sa->enc_alg != 0)
                space_overhead += IPSEC_ESP_IV_SIZE;
            //if(relevant_sp->sa->authkey != 0)
                //space_overhead += IPSEC_AUTH_ICV;
        }

        IPSEC_DEBUG_TRACE(0,"payload_size %d dev->d_llhdrlen %d",dev->d_len,dev->d_llhdrlen);
        //trace_in_data("ipsec_device_output in_data : ",hdr,dev->d_len);
        //memcpy(eth_had_data, dev->d_buf, dev->d_llhdrlen);
        memcpy(dest, hdr->dest, sizeof(ip6_addr_t));
        memcpy(src, hdr->src, sizeof(ip6_addr_t));
        /*move ip header*/
        //memmove(((char *)hdr + space_overhead), hdr,dev->d_len - dev->d_llhdrlen);
        //memmove(((char *)hdr - space_overhead), hdr, 40);/*40 is ip6 header len*/
        //hdr = (ipsec_ipv6_header*)((char *)hdr + space_overhead);

        status = (ipsec_status)ipsec_output_ipv6((__u8*)hdr, dev->d_len, &ofs, &len, src, dest, relevant_sp, IPSEC_HEAD_TAIL_SPACE);
        IPSEC_DEBUG_TRACE(0,"payload_offset %d payload_size %d ",ofs, len);
        //memcpy(((__u8*)dev->d_buf + dev->d_llhdrlen), hdr + ofs, ETH_HAD_OFFSET);
        //trace_out_data("ipsec_device_output out_data : ",((__u8*)dev->d_buf + ofs), len);

        /* todo: check length of output after ipsec is applied and remove unneeded space */
        if (status == IPSEC_STATUS_SUCCESS) {
            /* remove unused space (likely to occur in ESP mode due to variable padding.)
            ipsec_output_impl should guarantee that any extra space is at the FRONT of p->payload */
            *offset = ofs;
            //dev->d_buf = dev->d_buf + ofs;
            dev->d_len = len;
            IPSEC_LOG_MSG("ipsec_output", ("fwd IPsec packet to HW mapped device") );
        } else {
            IPSEC_LOG_ERR("ipsec_output", status, ("error on ipsec_output() processing"));
            //memmove(((char *)hdr + space_overhead), hdr,dev->d_len - dev->d_llhdrlen);
            return 1;
        }
        return 0;
    case POLICY_DISCARD:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_DISCARD, ("POLICY_DISCARD: dropping packet")) ;
        break;
    case POLICY_BYPASS:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_BYPASS, ("POLICY_BYPASS: forwarding packet to ip_output")) ;
        break;
    default:
        IPSEC_LOG_ERR("ipsecdev_output", IPSEC_STATUS_FAILURE, ("POLICY_DIRCARD: dropping packet")) ;
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_FAILURE, ("unknown Security Policy: dropping packet")) ;
    }

    IPSEC_LOG_ERR(-1, "ipsecdev_output", ("return = %d", 1) );
    return 1;
}


void print_iob_data(struct net_driver_s *dev)
{
    printf("[%s %d]iob->io_pktlen %d\n",__func__,__LINE__,dev->d_iob->io_pktlen);
    printf("data: \n");
    int i=0,len=0;
    //uint32_t * test_data = (uint32_t *)(dev->d_iob->io_data+dev->d_iob->io_offset);
    struct iob_s *iob_test = dev->d_iob;
    do
    {
        printf("io_pktlen %d   io_len %d   io_offset %d\n",iob_test->io_pktlen,iob_test->io_len,iob_test->io_offset);
        uint8_t * test_data = (uint8_t *)(iob_test->io_data+iob_test->io_offset);
        for(i=0;i<iob_test->io_len;i++,test_data++)
        {
            printf("%02X ",*test_data);
        }
        printf("\n");
        iob_test = iob_test->io_flink;
    }while(iob_test != NULL);

}


static uint32_t copy_iob_to_buf(void *buf, struct iob_s *iob, uint32_t offset, uint32_t len);
static int copy_buf_to_iob(struct iob_s *iob, void *buf, uint32_t offset, uint32_t len);
int ipsecdev_input_ip6_ipfrag(struct net_driver_s *dev)
{
    if(dev == NULL || dev->d_iob == NULL || dev->d_buf == NULL){
        return -1;
    }
    int retcode = IPSEC_STATUS_NOT_INITIALIZED, ofs = 0, len = 0;
    db_set_netif* db = NULL;
    spd_entry* relevant_sp = NULL;
    struct iob_s *iob = NULL;
    ipsec_ipv6_header *ipv6_hdr = NULL,*new_ipv6_hdr = NULL;
    uint8_t *ipv6_data = NULL;
    uint16_t ip_len = 0;
    ip6_addr_t dest= {0};
#ifdef IPSEC_TRACE_PACKET_DATA_DEBUG
    print_iob_data(dev);
#endif
    db = ipsec_get_dbs(0);
    if(db == NULL){
        /*don't need ipsec*/
        return 0 ;
    }
    /*check it have spd*/
    if(dev->d_iob->io_len < IPSEC_MIN_IPv6HDR_SIZE + sizeof(ipsec_ipv6_ESP_header) + IPSEC_TCPUDP_PORTLEN){
        printf("[%s %d]d_iob->io_len error\n",__func__,__LINE__);
        return -1;
    }
    else{
        ipv6_hdr = (ipsec_ipv6_header *)(dev->d_iob->io_data + dev->d_iob->io_offset);
    }
    IPSEC_DEBUG_TRACE(0,"[%s %d]\n",__func__,__LINE__);
    relevant_sp = ipsec_spd_lookup(ipv6_hdr, &(db->inbound_spd));
    if (relevant_sp == NULL ) {
        /*don't need ipsec*/
        return 0 ;
    }
    if(relevant_sp->sa == NULL){
        IPSEC_DEBUG_TRACE(0,"[%s %d] error sa is NULL\n",__func__,__LINE__);
        return -1;
    }
    /* copy data */
    ipv6_data = (uint8_t *)malloc(dev->d_iob->io_pktlen);
    if(ipv6_data == NULL){
        printf("[%s %d]malloc fail\n",__func__,__LINE__);
        return -1;
    }
    ip_len = copy_iob_to_buf((void *)ipv6_data, dev->d_iob, 0, dev->d_iob->io_pktlen);
    if(ip_len != dev->d_iob->io_pktlen){
        printf("[%s %d]copy data fail\n",__func__,__LINE__);
        free(ipv6_data);
        return -1;
    }
    
    memcpy(dest, ipv6_hdr->dest, sizeof(ip6_addr_t));
    retcode = ipsec_input_ipv6((__u8 *)ipv6_data, ip_len, &ofs, &len, dest, db);
    IPSEC_DEBUG_TRACE(0,"[%s %d]len %d ofs %d ",__func__,__LINE__,len, ofs);
    if(retcode != IPSEC_STATUS_SUCCESS || ofs == 0 || len == 0)
    {
        IPSEC_LOG_ERR("ipsecdev_input_ip6_ipfrag",
                      retcode,
                      ("error on ipsec_input() processing (retcode = %d)",
                      retcode));
        free(ipv6_data);
        return -1;
    }
    /* now, ipv6_data is ip pack,copy data to iob */
    ip_len = copy_buf_to_iob(dev->d_iob, (void *)ipv6_data + ofs, ofs, len);
    if(ip_len != len)
    {
        printf("[%s %d]copy data fail\n",__func__,__LINE__);
        free(ipv6_data);
        return -1;
    }

    /* first iob port */
    dev->d_iob->io_len -= ofs;
    dev->d_iob->io_offset += ofs;
    dev->d_iob->io_pktlen = len;

    /*end port*/
    for(iob = dev->d_iob; iob->io_flink != NULL; iob = iob->io_flink)
        len -= iob->io_len;
    iob->io_len = len;

    /*dev->d_buf parameter, udp_chksum will use*/
    ipv6_hdr = (ipsec_ipv6_header *)dev->d_buf;
    new_ipv6_hdr =(ipsec_ipv6_header *) (ipv6_data + ofs);
    ipv6_hdr->next_heard = new_ipv6_hdr->next_heard;
    ipv6_hdr->payload_length = new_ipv6_hdr->payload_length;
    dev->d_len = dev->d_iob->io_pktlen;
#ifdef IPSEC_TRACE_PACKET_DATA_DEBUG
    print_iob_data(dev);
#endif
    free(ipv6_data);
    ipv6_data = NULL;
    return 0;
}

int ipsecdev_output_ip6_ipfrag(struct net_driver_s *dev, uint16_t *hdrtype,  uint16_t *mtu)
{
    if(dev == NULL || dev->d_iob == NULL ){
        return 1;
    }
#if 0
    FAR struct eth_hdr_s *eth_hdr = (struct eth_hdr_s *)dev->d_buf;
    if(eth_hdr->type != HTONS(ETHTYPE_IP6))
    {
        return 0;
    }
    if(dev->d_len <= 44 + dev->d_llhdrlen)
    {
        return 1;
    }
#endif
    if((((FAR struct ipv6_hdr_s *)(dev->d_iob->io_data + dev->d_iob->io_offset))->vtc & IP_VERSION_MASK) != IPv6_VERSION){
        return 0;
    }

    spd_entry* relevant_sp = NULL;
    db_set_netif* db = NULL;
    ipsec_ipv6_header* hdr = (ipsec_ipv6_header*)(dev->d_iob->io_data + dev->d_iob->io_offset);
    db = ipsec_get_dbs(0);
    
    //int retcode = IPSEC_STATUS_NOT_INITIALIZED, ofs = 0, len = 0;
    //db_set_netif* db = NULL;
    //spd_entry* relevant_sp = NULL;
    //struct iob_s *iob = NULL;
    //ipsec_ipv6_header *ipv6_hdr = NULL,*new_ipv6_hdr = NULL;
    uint8_t *ipv6_data = NULL;
    uint16_t ip_len = 0;
    //ip6_addr_t dest= {0};

    
    if(db == NULL){
        /*don't need ipsec*/
        return 0 ;
    }
    /*check it have spd*/
    //relevant_sp = ipsec_spd_lookup_only_srcdst(hdr, &(db->outbound_spd));
    relevant_sp = ipsec_spd_lookup(hdr, &(db->outbound_spd));
    if (relevant_sp == NULL ) {
        /*don't need ipsec*/
        return 0 ;
    }
    if(relevant_sp->sa == NULL){
        printf("[%s %d] error sa is NULL\n",__func__,__LINE__);
        return 1;
    }

#ifdef IPSEC_TRACE_PACKET_DATA_DEBUG
    print_iob_data(dev);
#endif

    /* copy data */
    ipv6_data = (uint8_t *)malloc(dev->d_iob->io_pktlen + IPSEC_ESP_MAX_LEN);
    if(ipv6_data == NULL){
        printf("[%s %d]malloc fail\n",__func__,__LINE__);
        return -1;
    }
    ip_len = copy_iob_to_buf((void *)ipv6_data + IPSEC_ESP_HEAD_LEN, dev->d_iob, 0, dev->d_iob->io_pktlen);
    if(ip_len != dev->d_iob->io_pktlen){
        printf("[%s %d]copy data fail\n",__func__,__LINE__);
        free(ipv6_data);
        return -1;
    }
    hdr = (ipsec_ipv6_header*)(ipv6_data + IPSEC_ESP_HEAD_LEN);
    //hdr->v_DS_ECN_FL |= 0x00008008;
    ipsec_status status = IPSEC_STATUS_NOT_INITIALIZED;
    __u16 space_overhead = 0;
    ip6_addr_t src = {0},dest = {0};
    //unsigned char eth_had_data[ETH_HAD_OFFSET] = {0};
    int ofs = 0;
    int len = 0;

    switch(relevant_sp->policy) {
    case POLICY_APPLY:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_APPLY, ("POLICY_APPLY: processing IPsec packet")) ;

        IPSEC_DEBUG_TRACE(0,"payload_size %d",dev->d_iob->io_pktlen);
        trace_in_data("ipsecdev_output_ip6_ipfrag in_data : ",hdr,dev->d_iob->io_pktlen);
        memcpy(dest, hdr->dest, sizeof(ip6_addr_t));
        memcpy(src, hdr->src, sizeof(ip6_addr_t));

        status = (ipsec_status)ipsec_output_ipv6((__u8*)hdr, dev->d_iob->io_pktlen, &ofs, &len, src, dest, relevant_sp, IPSEC_HEAD_TAIL_SPACE);
        IPSEC_DEBUG_TRACE(0,"payload_offset %d payload_size %d ",ofs, len);
        trace_out_data("ipsecdev_output_ip6_ipfrag out_data : ",((__u8*)hdr + ofs), len);
        if(ofs != -IPSEC_ESP_HEAD_LEN )printf("[%s %d]\n",__func__,__LINE__);

        /* todo: check length of output after ipsec is applied and remove unneeded space */
        if (status == IPSEC_STATUS_SUCCESS) {
            /* remove unused space (likely to occur in ESP mode due to variable padding.)
            ipsec_output_impl should guarantee that any extra space is at the FRONT of p->payload */
            ip_len = copy_buf_to_iob(dev->d_iob, (void *)hdr + ofs, 0, len);
            if(ip_len != len)
            {
                printf("[%s %d]copy data fail\n",__func__,__LINE__);
                free(ipv6_data);
                return -1;
            }
            /* The data has been copied to the iob */
            /*set first iob*/
            dev->d_iob->io_pktlen = len;
            free(ipv6_data);
            ipv6_data = NULL;
            if(hdrtype)
                *hdrtype  = 0x32;
            else
                TRACE(0,"[%s %d],ERROR: hdrtype is NULL\n",__func__,__LINE__);
            if(mtu)
                *mtu      = 1280;
            else
                TRACE(0,"[%s %d]ERROR: mtu is NULL\n",__func__,__LINE__);
            IPSEC_LOG_MSG("ipsec_output", ("fwd IPsec packet to HW mapped device") );
        } else {
            IPSEC_LOG_ERR("ipsec_output", status, ("error on ipsec_output() processing"));
            //memmove(((char *)hdr + space_overhead), hdr,dev->d_len - dev->d_llhdrlen);
            return 1;
        }
        return 0;
    case POLICY_DISCARD:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_DISCARD, ("POLICY_DISCARD: dropping packet")) ;
        break;
    case POLICY_BYPASS:
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_BYPASS, ("POLICY_BYPASS: forwarding packet to ip_output")) ;
        break;
    default:
        IPSEC_LOG_ERR("ipsecdev_output", IPSEC_STATUS_FAILURE, ("POLICY_DIRCARD: dropping packet")) ;
        IPSEC_LOG_AUD("ipsecdev_output", IPSEC_AUDIT_FAILURE, ("unknown Security Policy: dropping packet")) ;
    }
}


static uint32_t copy_iob_to_buf(void *buf, struct iob_s *iob, uint32_t offset, uint32_t len)
{
    if(buf == NULL || iob == NULL || len <= 0){
        return -1;
    }

    /* Skip to the I/O buffer containing the data offset */
    while (iob != NULL && offset > iob->io_len){
        offset -= iob->io_len;
        iob     = iob->io_flink;
    }

    uint32_t temp_len = 0,copy_len = 0;
    while (iob != NULL && len > 0){
        if(len < iob->io_len - offset)
            temp_len = len;
        else
            temp_len = iob->io_len - offset;
        memcpy(buf + copy_len, iob->io_data + iob->io_offset + offset, temp_len);
        iob       = iob->io_flink;
        len      -= temp_len;
        copy_len += temp_len;
        offset = 0;
    }

    return copy_len;
}

static int copy_buf_to_iob(struct iob_s *iob, void *buf, uint32_t offset, uint32_t len)
{
    if(buf == NULL || iob == NULL || len <= 0){
        return -1;
    }

    /* Skip to the I/O buffer containing the data offset */
    while (iob != NULL && offset > iob->io_len){
        offset -= iob->io_len;
        iob     = iob->io_flink;
    }

    uint32_t temp_len = 0,copy_len = 0;
    struct iob_s *temp_iob = iob;
    while (temp_iob != NULL && len > 0){
        if(len < temp_iob->io_len - offset)
            temp_len = len;
        else
            temp_len = temp_iob->io_len - offset;

        memmove(temp_iob->io_data + temp_iob->io_offset + offset, buf + copy_len, temp_len);
        temp_iob  = temp_iob->io_flink;
        len      -= temp_len;
        copy_len += temp_len;
        offset = 0;
    }
    if(len <= 0 && temp_iob != NULL ){
        /*need free end iob*/
        while(iob->io_flink != temp_iob)
            iob = iob->io_flink;
        iob_free_chain(temp_iob);
        iob->io_flink = NULL;
    }
    if(len > 0 && temp_iob == NULL ){
        if(len > CONFIG_IOB_BUFSIZE)printf("[%s %d] len > 256 too long \n",__func__,__LINE__);
        while(iob->io_flink != NULL)
            iob = iob->io_flink;
        
        temp_len = CONFIG_IOB_BUFSIZE - iob->io_offset - iob->io_len;
        if(temp_len > 0)
        {
            if(len < temp_len)
                temp_len = len;
            memmove(iob->io_data + iob->io_offset + iob->io_len, buf + copy_len, temp_len);
            len      -= temp_len;
            copy_len += temp_len;
            iob->io_len += temp_len;
        }

        if(len > 0)
        {
            /*alloc iob*/
            iob->io_flink = iob_tryalloc(false);
            if(iob->io_flink == NULL){
                printf("[%s %d]alloc iob fail\n",__func__,__LINE__);
                return -1;
            }
            /* set iob */
            temp_iob = iob->io_flink;
            memmove(temp_iob->io_data + temp_iob->io_offset, buf + copy_len, len);
            temp_iob->io_len = len;
            copy_len += len;
        }
    }
    return copy_len;

}

#endif  /* !LWIP_SUPPORT */

