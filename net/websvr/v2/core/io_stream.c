#include "io_stream.h"
#include "conn.h"
#include "debug.h"

extern time_t	_shttpd_current_time;

#undef assert
#define assert(a)

void stream_read_data(struct stream *stream) {

	CHECK_RET_RETURN_NULL(!stream->io_class, "stream->io_class == NULL");

	int len = io_space_len(&stream->io); // io可以存放数据大小
	CHECK_RET_RETURN_NULL(len <= 0, "io_space_len");

	/* Do not read more that needed */
	if (stream->content_len > 0 && stream->io.total + len > stream->content_len) {
		len = stream->content_len - stream->io.total;
	}
	/* Read from underlying channel */
	int n = stream->io_class->io_read(stream, io_space(&stream->io), len);
	if (n > 0) { 
        io_inc_head(&stream->io, n); 
    }
	else if (n == -1 && (ERRNO == EINTR || ERRNO == EWOULDBLOCK)) {
		n = n;	/* Ignore EINTR and EAGAIN */
	}
	else if (!(stream->flags & FLAG_DONT_CLOSE)) {
		stream_stop(stream);
	}

	dprt("stream_read_data (%d %s): read %d/%d/%lu bytes (errno %d)",
	    stream->conn->rem.chan.sock,
	    stream->io_class ? stream->io_class->name : "(null)",
	    n, len, (unsigned long) stream->io.total, ERRNO);

	/*
	 * Close the local stream if everything was read
	 * XXX We do not close the remote stream though! It may be
	 * a POST data completed transfer, we do not want the socket
	 * to be closed.
	 */
	if (stream->content_len > 0 && stream == &stream->conn->loc) {
		assert(stream->io.total <= stream->content_len);
		if (stream->io.total == stream->content_len) { stream_stop(stream); }
	}
	stream->conn->expire_time = _shttpd_current_time + EXPIRE_TIME;
}

void stream_write_data(struct stream *from, struct stream *to) {
	int	n, len;
	len = io_data_len(&from->io);
	assert(len > 0);
	/* TODO: should be assert on CAN_WRITE flag */
	n = to->io_class->io_write(to, io_data(&from->io), len);
	to->conn->expire_time = _shttpd_current_time + EXPIRE_TIME;
	DBG(("stream_write_data (%d %s): written %d/%d bytes (errno %d)",
		 to->conn->rem.chan.sock, to->io_class ? to->io_class->name : "(null)", n, len, ERRNO));
	if (n > 0) { 
        io_inc_tail(&from->io, n); 
    }
	else if (n == -1 && (ERRNO == EINTR || ERRNO == EWOULDBLOCK)) {
		n = n;	/* Ignore EINTR and EAGAIN */
	}
	else if (!(to->flags & FLAG_DONT_CLOSE)) {
		stream_stop(to);
	}
}

void stream_stop(struct stream *stream)
{
	if (stream->io_class != NULL && stream->io_class->io_close != NULL){
		stream->io_class->io_close(stream);
    }

	stream->io_class= NULL;
	stream->flags |= FLAG_CLOSED;
	stream->flags &= ~(FLAG_R | FLAG_W | FLAG_ALWAYS_READY);

	DBG(("socket:%d %s stopped. %lu of content data, %d now in a buffer",
	    stream->conn->rem.chan.sock, 
	    stream->io_class ? stream->io_class->name : "(null)",
	    (unsigned long) stream->io.total, (int) io_data_len(&stream->io)));
}