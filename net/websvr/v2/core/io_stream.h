#ifndef _IO_STREAM_H_
#define _IO_STREAM_H_

#include "common.h"
#include "io.h"
#include "defs.h"

union channel {
	int		sock;		/* Connected socket		*/
	int		fd;		/* Regular static file		*/
#ifdef WEBSVR_FILE_SYS_SUPPORT
	struct {
		DIR	*dirp;
		char *path;
	} dir;				/* Opened directory		*/
#endif
	struct {
		void *state;	/* For keeping state		*/
		union variant func;	/* User callback function	*/
		void *data;	/* User defined parameters	*/
	} emb;				/* Embedded, user callback	*/
};

/*
 * Data exchange stream. It is backed by some communication channel:
 * opened file, socket, etc. The 'read' and 'write' methods are
 * determined by a communication channel.
 */
struct stream {
	struct conn				*conn;
	union channel			chan;		/* Descriptor		*/
	struct io				io;		/* IO buffer		*/
	const struct io_class	*io_class;	/* IO class		*/
	int						headers_len;
	big_int_t				content_len;
	unsigned int			flags;
#define	FLAG_HEADERS_PARSED	1
#define	FLAG_SSL_ACCEPTED	2
#define	FLAG_R			4		/* Can read in general	*/
#define	FLAG_W			8		/* Can write in general	*/
#define	FLAG_CLOSED		16
#define	FLAG_DONT_CLOSE		32
#define	FLAG_ALWAYS_READY	64		/* File, dir, user_func	*/
#define	FLAG_SUSPEND		128
};
typedef struct stream stream_t;

void stream_read_data(struct stream *stream);
void stream_write_data(struct stream *from, struct stream *to);
void stream_stop(struct stream *stream);

#ifdef WEBSVR_VFILE_SUPPORT
int io_vfile_get_st(struct conn *c, char* name);
#endif
void io_file_get_st(struct conn *c, struct stat *stp);
void io_dir_get_dir(struct conn *c);
int io_dir_put_dir(const char *path);

struct registered_uri *io_emb_is_registered_uri(struct llhead* list_head, const char *uri);
registered_uri_t* io_emb_uri_create(const char *uri, shttpd_callback_t callback, void *data);
void io_emb_uri_release(registered_uri_t* ruri);
void io_emb_setup(struct conn *c, union variant func, void *data);
void io_emb_show_registered_list(struct llhead* list_head);

#endif // _IO_STREAM_H_