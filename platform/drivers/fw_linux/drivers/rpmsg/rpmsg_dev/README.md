RPMSG USE API
===========================
```
# rpmsg_dev.c
```
* main C file for rpmsg user API

```
struct rpmsg_device * rpmsg_get_dev(int rproc_id, int vdev_id)
```
* user can get rpmsg device which can be used to creat
endpoints
* example :
```
# struct rpmsg_device *dev = rpmsg_get_dev(0, 0);

# rpmsg_create_ept(&ept, dev,
					RPMSG_SERVICE_NAME,
					RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,
					rpmsg_endpoint_cb, 
					rpmsg_service_unbind);

```
### How to use the rpmsg endpoints APIs
* Just to creat a rpmsg endpoints as above to use 
`rpmsg_create_ept()` detail as below :
```
int rpmsg_create_ept(struct rpmsg_endpoint *ept, 
						struct rpmsg_device *rdev,
						const char *name, 
						uint32_t src, 
						uint32_t dest,
						rpmsg_ept_cb cb, 
						rpmsg_ns_unbind_cb unbind_cb)
```

* **`ept`** : 需要创建的端点。
* **`rpdev`** : 使用的RPMSG设备。
* **`name`** ：需要创建的通道/命名服务器名称，对于和little kernel通信来说，BTH可以使用任意名称来创建通道，对于linux来说，需要和用户空间内定义的`struct rpmsg_endpoint_info ept_info = {***}`保持一致 。
* **`src`** : endpoint的本地地址, 和little kernel建议使用`RPMSG_ADDR_ANY`, linux下需要和`struct rpmsg_endpoint_info ept_info = {***}`定义的一致。
* **`dest`** : endpoint的目的地址, 和little kernel通信建议使用`RPMSG_ADDR_ANY`，当linux作master时需要和`struct rpmsg_endpoint_info ept_info = {***}`定义保持一致。
* **`cb`** ：定义endpoint接收callback函数，用来处理endpoint收到的数据，参考代码中`rpmsg_endpoint_cb()`。
* **`unbind_cb`** ：endpoint注销callback函数，可以用来处理断开事件。

```
static int rpmsg_endpoint_cb(struct rpmsg_endpoint 
								*ept, void *data, 
								size_t len,
								uint32_t src, void 
								*priv)
```
## Little kernel
Just like BTH

## Linux

* detail reference the buildroot code, the main struct as below :
```
struct rpmsg_endpoint_info {
	char name[32];
	__u32 src;
	__u32 dst;
};
```
### How to creat a endpoint in user space for linux
***example***
```
* struct rpmsg_endpoint_info ept_info = {"rpmsg-char-demo-channel", 1, 24};

* fd = open("/dev/rpmsg_ctrl0",O_RDWR);

* ioctl(fd,RPMSG_CREATE_EPT_IOCTL,&ept_info);

* int fd_ept = open("/dev/rpmsg0", O_RDWR);

* write(fd_ept, &data, sizeof(data));

* read(fd_ept,&data,sizeof(data));
```