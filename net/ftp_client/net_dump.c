#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ftp_client.h"
#include "net_dump.h"
#include "hal_trace.h"


net_dump_handle_t net_dump_init(void)
{
	return ftp_client_init();
}

int net_dump_connect(net_dump_handle_t net_dump_handle,char *server_addr,int port)
{
	return ftp_connect_server(net_dump_handle,server_addr,port);
}

int net_dump_login(net_dump_handle_t net_dump_handle,char *username,char*password)
{
	return ftp_login(net_dump_handle,username,password);
}

int net_notice_server_get_file(net_dump_handle_t net_dump_handle, char *get_file_name)
{
	return ftp_client_notice_get_file(net_dump_handle, get_file_name);
}

int net_dump_notice_server(net_dump_handle_t net_dump_handle,char *dump_file_name)
{
	return ftp_client_notice(net_dump_handle, dump_file_name);
}

int net_get_data(net_dump_handle_t net_dump_handle,char *get_data_buffer,int get_len)
{
	return fet_client_get_data(net_dump_handle,get_data_buffer,get_len);
}

int net_dump_data(net_dump_handle_t net_dump_handle,char *dump_data,int dump_len)
{
	return ftp_client_dumpdata(net_dump_handle,dump_data,dump_len);
}

int net_get_dump_size(net_dump_handle_t net_dump_handle,char *file_name)
{
	return ftp_client_get_size(net_dump_handle,file_name);
}

void net_dump_disconnect(net_dump_handle_t net_dump_handle)
{
	ftp_disconnect(net_dump_handle);
}

void net_dump_free(net_dump_handle_t net_dump_handle)
{
	ftp_client_free(net_dump_handle);
}

