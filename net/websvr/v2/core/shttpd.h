/*
 * Copyright (c) 2004-2008 Sergey Lyubka <valenok@gmail.com>
 * All rights reserved
 *
 * "THE BEER-WARE LICENSE" (Revision 42):
 * Sergey Lyubka wrote this file.  As long as you retain this notice you
 * can do whatever you want with this stuff. If we meet some day, and you think
 * this stuff is worth it, you can buy me a beer in return.
 *
 * $Id: shttpd.h,v 1.18 2008/08/23 08:34:50 drozd Exp $
 */

#ifndef SHTTPD_HEADER_INCLUDED
#define	SHTTPD_HEADER_INCLUDED

#include <stdarg.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ubuf {
	char *buf;		/* Buffer pointer		*/
	int	len;		/* Size of a buffer		*/
	int	num_bytes;	/* Bytes processed by callback	*/
};

/*
 * This structure is passed to the user callback function
 */
struct shttpd_arg {
	void		*priv;		/* Private! Do not touch!	*/
	void		*state;		/* User state			*/
	void		*user_data;	/* Data from register_uri()	*/
	struct ubuf	in;		/* Input is here, POST data	*/
	struct ubuf	out;		/* Output goes here		*/

	unsigned int	flags;
#define	SHTTPD_END_OF_OUTPUT	1	/* No more data do send		*/
#define	SHTTPD_CONNECTION_ERROR	2	/* Server closed the connection	*/
#define	SHTTPD_MORE_POST_DATA	4	/* arg->in has incomplete data	*/
#define	SHTTPD_POST_BUFFER_FULL	8	/* arg->in has max data		*/
#define	SHTTPD_SSI_EVAL_TRUE	16	/* SSI eval callback must set it*/
#define	SHTTPD_SUSPEND		32	/* User wants to suspend output	*/
};
typedef struct shttpd_arg shttp_arg_t;

typedef void (*shttpd_callback_t)(struct shttpd_arg *);

struct shttpd_ctx;

struct shttpd_ctx *shttpd_open(int argc, char *argv[]);
void shttpd_close(struct shttpd_ctx *);
int shttpd_opt_modify(struct shttpd_ctx *, const char *opt, const char *val);
void shttpd_poll(struct shttpd_ctx *, int milliseconds);
void shttpd_register_uri(struct shttpd_ctx *ctx, const char *uri, shttpd_callback_t callback, void *data);
void shttpd_show_register_uri_list(struct shttpd_ctx *ctx);

const char *shttpd_version(void);
int shttpd_get_var(const char *var, const char *buf, int buf_len, char *value, int value_len);
int shttpd_get_header_var(const char *var, const char *buf, int buf_len, char *value, int value_len);
const char *shttpd_get_header(struct shttpd_arg *, const char *header_name);
const char *shttpd_get_env(struct shttpd_arg *, const char *name);
void shttpd_get_http_version(struct shttpd_arg *, unsigned long *major, unsigned long *minor);
int shttpd_printf(struct shttpd_arg *, const char *fmt, ...);
int shttpd_vprintf(struct shttpd_arg *arg, const char *fmt, va_list ap);
void shttpd_handle_error(struct shttpd_ctx *ctx, int status, shttpd_callback_t func, void *const data);
void shttpd_error_release(struct shttpd_ctx *ctx);		
void shttpd_register_ssi_func(struct shttpd_ctx *ctx, const char *name, shttpd_callback_t func, void *const user_data);
void shttpd_wakeup(const void *priv);
int add_listeners_to_set(struct shttpd_ctx *, fd_set *, fd_set *, int *max_fd);
int  shttpd_socketpair(int sp[2]);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* SHTTPD_HEADER_INCLUDED */
