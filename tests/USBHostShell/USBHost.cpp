
/*
Copyright (c) 2010 Peter Barrett

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
*/

#include "hal_trace.h"
#include "USBHost.h"
#include "hal_usbhost.h"
#include "string.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
class Endpoint;
static Endpoint *chan_ep_map[32];
static void ep_transfer_callback(uint8_t chan, uint8_t *buf, uint32_t len, enum HAL_USBHOST_XFER_ERR_T error);
static void usb_port_handler(enum HAL_USBHOST_PORT_EVENT_T evt);
#ifdef USB_SLEEP_TEST
static void usb_plug_handler(enum HAL_USBHOST_PLUG_STATUS_T status);
#endif

//	Config (default uses x bytes)
#define MAX_DEVICES 8				// Max number of devices
#define MAX_ENDPOINTS_TOTAL 16		// Max number of endpoints total
#define MAX_ENDPOINTS_PER_DEVICE 8	// Max number of endpoints for any one device

#define  USBLOG 1
#if USBLOG
#define  LOG(n, s, ...)     TRACE(n, s, ##__VA_ARGS__)
#else
#define  LOG(n, s, ...)     do {} while(0)
#endif

// USB host structures

#define USB_RAM_SIZE 16*1024	// AHB SRAM block 1 TODO MACHINE DEPENDENT
#define USB_RAM_BASE 0x2007C000

#define TOKEN_SETUP 0
#define TOKEN_IN  1
#define TOKEN_OUT 2

//	Status flags from hub
#define PORT_CONNECTION 0
#define PORT_ENABLE  1
#define PORT_SUSPEND  2
#define PORT_OVER_CURRENT 3
#define PORT_RESET 4
#define PORT_POWER 8
#define PORT_LOW_SPEED 9

#define C_PORT_CONNECTION 16
#define C_PORT_ENABLE 17
#define C_PORT_SUSPEND 18
#define C_PORT_OVER_CURRENT 19
#define C_PORT_RESET 20

typedef struct {
	u8 bm_request_type;
	u8 b_request;
	u16 w_value;
	u16 w_index;
	u16 w_length;
} Setup;

unsigned int usb_dma_in_buffer[64 * 4 /4];
unsigned int usb_dma_len;

//	Hub stuff is kept private just to keep api simple
int SetPortFeature(int device, int feature, int index);
int ClearPortFeature(int device, int feature, int index);
int SetPortPower(int device, int port);
int SetPortReset(int device, int port);
int GetPortStatus(int device, int port, u32* status);

//===================================================================
//===================================================================
//	Hardware defines

//	HcControl
#define PeriodicListEnable	0x00000004
#define	IsochronousEnable	0x00000008
#define	ControlListEnable	0x00000010
#define	BulkListEnable		0x00000020
#define	OperationalMask		0x00000080
#define	HostControllerFunctionalState	0x000000C0

//	HcCommandStatus
#define HostControllerReset	0x00000001
#define ControlListFilled	0x00000002
#define BulkListFilled		0x00000004

//	HcInterruptStatus Register
#define	WritebackDoneHead		0x00000002
#define	StartofFrame			0x00000004
#define ResumeDetected			0x00000008
#define UnrecoverableError		0x00000010
#define FrameNumberOverflow		0x00000020
#define RootHubStatusChange		0x00000040
#define OwnershipChange			0x00000080
#define MasterInterruptEnable	0x80000000

//	HcRhStatus
#define SetGlobalPower			0x00010000
#define DeviceRemoteWakeupEnable	0x00008000

//	HcRhPortStatus (hub 0, port 1)
#define CurrentConnectStatus	0x00000001
#define	PortEnableStatus		0x00000002
#define PortSuspendStatus		0x00000004
#define PortOverCurrentIndicator	0x00000008
#define PortResetStatus			0x00000010

#define PortPowerStatus			0x00000100
#define LowspeedDevice			0x00000200
#define HighspeedDevice			0x00000400

#define ConnectStatusChange	(CurrentConnectStatus << 16)
#define PortResetStatusChange	(PortResetStatus << 16)


#define  TD_ROUNDING		(u32)0x00040000
#define  TD_SETUP			(u32)0x00000000
#define  TD_IN				(u32)0x00100000
#define  TD_OUT				(u32)0x00080000
#define  TD_DELAY_INT(x)	(u32)((x) << 21)
#define  TD_TOGGLE_0		(u32)0x02000000
#define  TD_TOGGLE_1		(u32)0x03000000
#define  TD_CC				(u32)0xF0000000

//	HostController EndPoint Descriptor
typedef struct {
	volatile u32	Control;
	volatile u32	TailTd;
	volatile u32	HeadTd;
	volatile u32	Next;
} HCED;

// HostController Transfer Descriptor
typedef struct {
	volatile u32	Control;
	volatile u32	CurrBufPtr;
	volatile u32	Next;
	volatile u32	BufEnd;
} HCTD;

// Host Controller Communication Area
typedef struct {
	volatile u32	InterruptTable[32];
	volatile u16	FrameNumber;
	volatile u16	FrameNumberPad;
	volatile u32	DoneHead;
	volatile u8		Reserved[120];
} HCCA;

//====================================================================================
//====================================================================================

class HostController;
class Endpoint;
class Device;

//	  must be 3*16 bytes long
class Endpoint
{
public:
    uint8_t chan;
    uint8_t chan_ctrl_in;
    uint32_t dma_buf[4096 /4];
    uint32_t dma_len;
    bool first_xfer;

	HCED	EndpointDescriptor;    // Pointer to EndpointDescriptor == Pointer to Endpoint
	HCTD	TDHead;

	enum State
	{
		Free,
		NotQueued,
		Idle,
		SetupQueued,
		DataQueued,
		StatusQueued,
		CallbackPending
	};

	volatile u8 CurrentState;
	u8		Flags;			// 0x80 In, 0x03 mask endpoint type

	u16		Length;
	u8*		Data;
	USBCallback Callback;	 // Must be a multiple of 16 bytes long
	void*  UserData;

    Endpoint(void)
    {
        Init();
    }

    void Init(void)
    {
        chan = HAL_USBHOST_CHAN_NONE;
        chan_ctrl_in = HAL_USBHOST_CHAN_NONE;
        first_xfer = true;
    }

	int Address()
	{
		int ep = (EndpointDescriptor.Control >> 7) & 0xF;
		if (ep)
			ep |= Flags & 0x80;
		return ep;
	}

	int Device()
	{
		return EndpointDescriptor.Control & 0x7F;
	}

	int Status()
	{
		return (TDHead.Control >> 28) & 0xF;
	}

	u32 Enqueue(u32 head)
	{
		if (CurrentState == NotQueued)
		{
			EndpointDescriptor.Next = head;
			head = (u32)&EndpointDescriptor;
			CurrentState = Idle;
		}
		return head;
	}
};

class Device
{
public:
	u8	_endpointMap[MAX_ENDPOINTS_PER_DEVICE*2];
	u8	Hub;
	u8	Port;
	u8	Addr;
	u8	Pad;

	//	Only if this device is a hub
	u8	HubPortCount;	// nonzero if this is a hub
	u8	HubInterruptData;
	u8	HubMap;
	u8	HubMask;

	int Flags;		// 1 = Disconnected

	Setup	SetupBuffer;

	// Allocate endpoint zero
	int Init(DeviceDescriptor* d, int hub, int port, int addr, int lowSpeed)
	{
		Hub = hub;
		Port = port;
		Addr = addr;
		Flags = lowSpeed;
		memset(_endpointMap,0xFF,sizeof(_endpointMap));
		return 0;
	}

	int SetEndpointIndex(int ep, int endpointIndex)
	{
		for (int i = 0; i < MAX_ENDPOINTS_PER_DEVICE*2; i += 2)
		{
			if (_endpointMap[i] == 0xFF)	// Add endpoint to map
			{
				_endpointMap[i] = ep;
				_endpointMap[i+1] = endpointIndex;
				return 0;
			}
		}
		return ERR_ENDPOINT_NONE_LEFT;
	}

	int GetEndpointIndex(int ep)
	{
		for (int i = 0; i < MAX_ENDPOINTS_PER_DEVICE*2; i += 2)
		{
			if (_endpointMap[i] == ep)
				return _endpointMap[i+1];
			if (_endpointMap[i] == 0xFF)
				break;
		}
		return -1;
	}
};

class HostController
{
public:
	HCCA		CommunicationArea;
	Endpoint	Endpoints[MAX_ENDPOINTS_TOTAL];    // Multiple of 16

	Endpoint	EndpointZero;						// For device enumeration
	HCTD		_commonTail;
	Setup		_setupZero;

	Device	Devices[MAX_DEVICES];
	u32	_frameNumber;			// 32 bit ms counter

	u8	_callbacksPending;		//	Endpoints with callbacks are pending, set from ISR via ProcessDoneQueue
	u8	_rootHubStatusChange;	//	Root hub status has changed, set from ISR
	enum HAL_USBHOST_PORT_EVENT_T _rootHubEvent;
	u8	_unused0;
	u8	_unused1;

	u8	_connectPending;	//	Reset has initiated a connect
	u32	_connectCountdown;	//	Number of ms left after port is enabled before we can connect
	u32	_disconnCountdown;	//	Number of ms left after reset in case of no events, so that we can disconnect
	u8	_connectHub;		//	Will connect on this hub
	u8	_connectPort;		//	... and this port

#define SKIP_CLEANUP_HW_CHAN                (1 << 0)
#define SKIP_CLEANUP_CLOSE                  (1 << 1)
#define SKIP_CLEANUP_FILE_SYSTEM            (1 << 2)
    u8  _skipCleanupBitmap;

#ifdef USB_SLEEP_TEST
    u8  _plugStatusChange;
    enum HAL_USBHOST_PLUG_STATUS_T _plugStatus;
    u32 _sleepCountDown;
    u32 _wakeupCountDown;
    u32 _fsTestCountDown;
#endif

	u8	SRAM[0];			// Start of free SRAM

	void Loop()
	{
		u32 elapsed = hal_sys_timer_get() - _frameNumber;	// extend to 32 bits
		_frameNumber += elapsed;

		// Do callbacks, if any
		while (_callbacksPending)
		{
			for (int i = 0; i < MAX_ENDPOINTS_TOTAL; i++)
			{
				Endpoint* endpoint = Endpoints + i;
				if (endpoint->CurrentState == Endpoint::CallbackPending)
				{
					_callbacksPending--;
					endpoint->CurrentState = Endpoint::Idle;
					endpoint->Callback(endpoint->Device(),endpoint->Address(),endpoint->Status(),endpoint->Data,endpoint->Length,endpoint->UserData);
				}
			}
		}

#ifdef USB_SLEEP_TEST
        if (_plugStatusChange)
        {
            _plugStatusChange = 0;

            _sleepCountDown = 0;
            _wakeupCountDown = 0;
            _fsTestCountDown = 0;

            LOG(1, "*** Receive plug event: %d", _plugStatus);
            if (_plugStatus == HAL_USBHOST_PLUG_IN) {
                LOG(0, "--- This is plugin event");
                hal_usbhost_open(usb_port_handler, NULL);
            } else if (_plugStatus == HAL_USBHOST_PLUG_OUT) {
                LOG(0, "--- This is plugout event");
#ifdef USB_WAKEUP_OPEN
                hal_usbhost_open(usb_port_handler, NULL);
#else
                hal_usbhost_wakeup();
#endif
            }
            // Disconnect if no port events in 500 ms
            _disconnCountdown = MS_TO_TICKS(500);
        }

        if (_sleepCountDown)
        {
			if (elapsed >= _sleepCountDown)
			{
                LOG(0, "--- Timeout to sleep usb");
				_sleepCountDown = 0;
#ifdef USB_WAKEUP_OPEN
                hal_usbhost_close();
                hal_usbhost_detect(HAL_USBHOST_PLUG_OUT, usb_plug_handler);
#else
                hal_usbhost_sleep();
#endif
                _wakeupCountDown = MS_TO_TICKS(4000);
			} else
				_sleepCountDown -= elapsed;
        }

        if (_wakeupCountDown)
        {
			if (elapsed >= _wakeupCountDown)
			{
                LOG(0, "--- Timeout to wakeup usb");
                _wakeupCountDown = 0;
#ifdef USB_WAKEUP_OPEN
                hal_usbhost_detect(HAL_USBHOST_PLUG_OUT, NULL);
                hal_usbhost_open(usb_port_handler, NULL);
                // Disconnect if no port events in 500 ms
                _disconnCountdown = MS_TO_TICKS(500);
#else
                hal_usbhost_wakeup();
#ifdef USB_WAKEUP_RESET
                hal_usbhost_port_reset(20);
#endif
#endif
                _fsTestCountDown = MS_TO_TICKS(2000);
			} else
				_wakeupCountDown -= elapsed;
        }

        if (_fsTestCountDown)
        {
			if (elapsed >= _fsTestCountDown)
			{
                LOG(0, "--- Timeout to fs test");
                _fsTestCountDown = 0;
                extern void DumpFS(int depth, int count);
                DumpFS(0, 0);
                _sleepCountDown = MS_TO_TICKS(2000);
			} else
				_fsTestCountDown -= elapsed;
        }
#endif // USB_SLEEP_TEST

		//	Deal with changes on the root hub
		if (_rootHubStatusChange)
		{
			_rootHubStatusChange = 0;

            _connectCountdown = 0;
            _disconnCountdown = 0;
#ifdef USB_SLEEP_TEST
            _sleepCountDown = 0;
            _wakeupCountDown = 0;
            _fsTestCountDown = 0;
#endif

			HubStatusChange(0, 1, _rootHubEvent);
		}

		//	Disconnect after reset timeout
		if (_disconnCountdown)
		{
			if (elapsed >= _disconnCountdown)
			{
                LOG(1,"Timeout to disconnect");
				_disconnCountdown = 0;

#ifdef USB_SLEEP_TEST
                _fsTestCountDown = 0;
#endif

				Disconnect(0, 1);
			} else
				_disconnCountdown -= elapsed;
		}

		//	Connect after reset timeout
		if (_connectCountdown)
		{
			if (elapsed >= _connectCountdown)
			{
                LOG(0, "Timeout to connect");
				_connectCountdown = 0;
				Connect(_connectHub,_connectPort & 0x7F,_connectPort & 0x80);
			} else
				_connectCountdown -= elapsed;
		}
	}

	//	HubInterrupt - bitmap in dev->HubInterruptData
	void HubInterrupt(int device)
	{
		Device* dev = &Devices[device-1];
		for (int i = 0; i < dev->HubPortCount; i++)
		{
			int port = i+1;
			if (dev->HubInterruptData & (1 << port))
			{
				u32 status = 0;
				GetPortStatus(device,port,&status);
				if (status >> 16)
				{
					if (_connectPending && (status & ConnectStatusChange))
						continue;	// Don't connect again until previous device has been added and addressed

					HubStatusChange(device,port,status);
					if (status & ConnectStatusChange)
						ClearPortFeature(device,C_PORT_CONNECTION,port);
					if (status & PortResetStatusChange)
						ClearPortFeature(device,C_PORT_RESET,port);
				}
			}
		}
	}

	static void HubInterruptCallback(int device, int endpoint, int status, u8* data, int len, void* userData)
	{
		HostController* controller = (HostController*)userData;
		if (status == 0)
			controller->HubInterrupt(device);
		USBInterruptTransfer(device,endpoint,data,1,HubInterruptCallback,userData);
	}

	int InitHub(int device)
	{
		u8 buf[16];
        int r= USBControlTransfer(device,DEVICE_TO_HOST | REQUEST_TYPE_CLASS | RECIPIENT_DEVICE,GET_DESCRIPTOR,(DESCRIPTOR_TYPE_HUB << 8),0,buf,sizeof(buf), 0, 0);
		if (r < 0)
			return ERR_HUB_INIT_FAILED;

		//	turn on power on the hubs ports
		Device* dev = &Devices[device-1];
		int ports = buf[2];
		dev->HubPortCount = ports;
		for (int i = 0; i < ports; i++)
			SetPortPower(device,i+1);

		// Enable hub change interrupts
		return USBInterruptTransfer(device,0x81,&dev->HubInterruptData,1,HubInterruptCallback,this);
	}

	int AddEndpoint(int device, int ep, int attributes, int maxPacketSize, int interval)
	{
		LOG(5, "AddEndpoint D:%02X A:%02X T:%02X P:%04X I:%02X\n",device,ep,attributes,maxPacketSize,interval);
		Device* dev = &Devices[device-1];
		Endpoint* endpoint = AllocateEndpoint(device,ep,attributes,maxPacketSize);
		if (!endpoint)
			return ERR_ENDPOINT_NONE_LEFT;
		dev->SetEndpointIndex(ep,endpoint - Endpoints);
		endpoint->EndpointDescriptor.Control |= dev->Flags; // Map in slow speed

        endpoint->chan = HAL_USBHOST_CHAN_NONE;
        endpoint->chan_ctrl_in = HAL_USBHOST_CHAN_NONE;

        enum HAL_USBHOST_EP_TYPE_T ep_type = (enum HAL_USBHOST_EP_TYPE_T)attributes;
        struct HAL_USBHOST_CHAN_TYPE_T chan_type;

        int ret = hal_usbhost_get_chan(&endpoint->chan);
        if (ret) {
			ASSERT(false, "Failed to get chan for ep-%d: %d", ep, ret);
        }

        memset(&chan_type, 0, sizeof(chan_type));
        chan_type.dev_addr = device;
        chan_type.ep_in = (ep & 0x80) ? 1 : 0;
        chan_type.ep_num = (ep & 0x7F);
        chan_type.ep_type = ep_type;
        chan_type.mps = maxPacketSize;
        ret = hal_usbhost_init_chan(endpoint->chan, &chan_type);
        if (ret) {
			ASSERT(false, "Failed to init chan %d for ep0: %d", EndpointZero.chan, ret);
        }

        if (ep_type == HAL_USBHOST_EP_CTRL) {
            ret = hal_usbhost_get_chan(&endpoint->chan_ctrl_in);
            if (ret) {
                ASSERT(false, "Failed to get ctrl in chan for ep-%d: %d", ep, ret);
            }
            chan_type.ep_in = 1;
            ret = hal_usbhost_init_chan(endpoint->chan_ctrl_in, &chan_type);
            if (ret) {
                ASSERT(false, "Failed to init ctrl in chan %d for ep0: %d", EndpointZero.chan_ctrl_in, ret);
            }
            chan_ep_map[endpoint->chan_ctrl_in] = endpoint;
        }

        chan_ep_map[endpoint->chan] = endpoint;

		return 0;  // TODO ed->bInterval
	}

	int AddEndpoint(int device, EndpointDescriptor* ed)
	{
		return AddEndpoint(device,ed->bEndpointAddress,ed->bmAttributes,ed->wMaxPacketSize,ed->bInterval);
	}

	//	  allocate a endpoint
	Endpoint* AllocateEndpoint(int device, int endpointAddress, int type, int maxPacketSize)
	{
		for (int i = 0; i < MAX_ENDPOINTS_TOTAL; i++)
		{
			Endpoint* ep = &Endpoints[i];
			if (ep->CurrentState == 0)
			{
				//LOG(3, "Allocated endpoint %d to %02X:%02X\n",i,device,endpointAddress);
				ep->Flags = (endpointAddress & 0x80) | (type & 3);
				ep->CurrentState = Endpoint::NotQueued;
				ep->EndpointDescriptor.Control = (maxPacketSize << 16) | ((endpointAddress & 0x7F) << 7) | device;
				return ep;
			}
		}
		return 0;
	}

	Endpoint* GetEndpoint(int device, int ep)
	{
		if (device == 0)
		{
			//LOG(0,"WARNING: USING DEVICE 0\n");
			return &EndpointZero;
		}
		if (device > MAX_DEVICES)
			return 0;
		int i = Devices[device-1].GetEndpointIndex(ep);
		if (i == -1)
			return 0;
		return Endpoints + i;
	}

	int Transfer(Endpoint* endpoint, int token, u8* data, int len, int state)
	{
		//LOG(4, "Transfer %02X T:%d Len:%d S:%d\n",endpoint->Address(),token,len,state);
		uint32_t mps = endpoint->EndpointDescriptor.Control >> 16;
        struct HAL_USBHOST_XFER_T xfer;
        memset(&xfer, 0, sizeof(xfer));
        if (token == TOKEN_IN) {
            if (len == 0) {
                endpoint->dma_len = mps;
            } else {
                endpoint->dma_len = (len + mps - 1) / mps * mps;
            }
        } else {
            endpoint->dma_len = len;
        }
        if (endpoint->dma_len > sizeof(endpoint->dma_buf)) {
            ASSERT(false, "Transfer: dma buffer too small: expect %d", endpoint->dma_len);
        }
        if (token != TOKEN_IN && len > 0) {
            memcpy(endpoint->dma_buf, data, len);
        }
        xfer.buf = (unsigned char*)endpoint->dma_buf;
        xfer.multi_cnt = 0;
        if (endpoint->Address() == 0) {
            xfer.pid = (token == TOKEN_SETUP) ? HAL_USBHOST_PID_SETUP : HAL_USBHOST_PID_DATA1;
        } else {
            if (endpoint->first_xfer) {
                endpoint->first_xfer = false;
                xfer.pid = HAL_USBHOST_PID_DATA0;
            } else {
                xfer.pid = HAL_USBHOST_PID_AUTO;
            }
        }
        xfer.size = endpoint->dma_len;
        xfer.handler = ep_transfer_callback;
        xfer.timeout_ms = 1000;
        endpoint->CurrentState = state;
        int ret;
        ret = hal_usbhost_start_xfer(endpoint->chan, &xfer);
        //ASSERT(ret == 0, "Failed to start xfer for ep-%d", (endpoint->Address() & 0x7F));
        if (ret != 0) {
            LOG(0, "%s:Failed to start xfer for ep-%d, ret[%d]", __func__, (endpoint->Address() & 0x7F), ret);
        }
#if 0
		int toggle = 0;
		if (endpoint->Address() == 0)
			toggle = (token == TOKEN_SETUP) ? TD_TOGGLE_0 : TD_TOGGLE_1;

		if (token != TOKEN_SETUP)
			token = (token == TOKEN_IN ? TD_IN : TD_OUT);

		HCTD* head = &endpoint->TDHead;
		HCTD* tail = &_commonTail;

		head->Control = TD_ROUNDING | token | TD_DELAY_INT(0) | toggle | TD_CC;
		head->CurrBufPtr = (u32)data;
		head->BufEnd = (u32)(data + len - 1);
		head->Next = (u32)tail;

		HCED* ed = &endpoint->EndpointDescriptor;
		ed->HeadTd = (u32)head | (ed->HeadTd & 0x00000002);    // carry toggle
		ed->TailTd = (u32)tail;

		//HCTD* td = head;
		//LOG(5, "%04X TD %08X %08X %08X Next:%08X\n",CommunicationArea.FrameNumber,td->Control,td->CurrBufPtr,td->BufEnd,td->Next);
		//LOG(4, "%04X ED %08X %08X %08X\n",CommunicationArea.FrameNumber,ed->Control,ed->HeadTd,ed->TailTd);

		switch (endpoint->Flags & 3)
		{
			case ENDPOINT_CONTROL:
				LPC_USB->HcControlHeadED = endpoint->Enqueue(LPC_USB->HcControlHeadED);    // May change state NotQueued->Idle
				endpoint->CurrentState = state;											   // Get in before an int
				LPC_USB->HcCommandStatus = LPC_USB->HcCommandStatus | ControlListFilled;
				LPC_USB->HcControl = LPC_USB->HcControl | ControlListEnable;
				break;

			case ENDPOINT_BULK:
				LPC_USB->HcBulkHeadED = endpoint->Enqueue(LPC_USB->HcBulkHeadED);
				endpoint->CurrentState = state;
				LPC_USB->HcCommandStatus = LPC_USB->HcCommandStatus | BulkListFilled;
				LPC_USB->HcControl = LPC_USB->HcControl | BulkListEnable;
				break;

			case ENDPOINT_INTERRUPT:
				CommunicationArea.InterruptTable[0] = endpoint->Enqueue(CommunicationArea.InterruptTable[0]);
				endpoint->CurrentState = state;
				LPC_USB->HcControl |= PeriodicListEnable;
				break;
		}
#endif
		return ret;
	}

	//	Remove an endpoint from an active queue
	bool Remove(HCED* ed, volatile HCED** queue)
	{
		if (*queue == 0)
			return false;
		if (*queue == (volatile HCED*)ed)
		{
			*queue = (volatile HCED*)ed->Next;	// At head of queue
			return true;
		}

		volatile HCED* head = *queue;
		while (head)
		{
			if (head->Next == (u32)ed)
			{
				head->Next = ed->Next;
				return true;
			}
			head = (volatile HCED*)head->Next;
		}
		return false;
	}

	void Release(Endpoint* endpoint)
	{
        if ((_skipCleanupBitmap & SKIP_CLEANUP_HW_CHAN) == 0) {
            if (endpoint->chan != HAL_USBHOST_CHAN_NONE) {
                hal_usbhost_halt_chan(endpoint->chan);
                hal_usbhost_free_chan(endpoint->chan);
                chan_ep_map[endpoint->chan] = NULL;
                endpoint->chan = HAL_USBHOST_CHAN_NONE;
            }
            if (endpoint->chan_ctrl_in != HAL_USBHOST_CHAN_NONE) {
                hal_usbhost_halt_chan(endpoint->chan_ctrl_in);
                hal_usbhost_free_chan(endpoint->chan_ctrl_in);
                chan_ep_map[endpoint->chan_ctrl_in] = NULL;
                endpoint->chan_ctrl_in = HAL_USBHOST_CHAN_NONE;
            }

    		if (endpoint->CurrentState == Endpoint::NotQueued)
    		{
    			// Never event used it, nothing to do
    		}
    		else
    		{
#if 0
    			HCED* ed = (HCED*)endpoint;
    			ed->Control |= 0x4000;	// SKIP
    			switch (endpoint->Flags & 0x03)
    			{
    				case ENDPOINT_CONTROL:
    					Remove(ed,(volatile HCED**)&LPC_USB->HcControlHeadED);
    					break;
    				case ENDPOINT_BULK:
    					Remove(ed,(volatile HCED**)&LPC_USB->HcBulkHeadED);
    					break;
    				case ENDPOINT_INTERRUPT:
    					for (int i = 0; i < 32; i++)
    						Remove(ed,(volatile HCED**)&CommunicationArea.InterruptTable[i]);
    					break;
    			}
#endif
    			DelayMS(1);
    				;	// Wait for next frame
    		}
        } // (_skipCleanupBitmap & SKIP_CLEANUP_HW_CHAN) == 0

		//	In theory, the endpoint is now dead.
		//	TODO: Will Callbacks ever be pending? BUGBUG
		//memset(endpoint,0,sizeof(Endpoint));
		memset((void *)endpoint,0,sizeof(Endpoint));
        endpoint->Init();
	}

	//	  Pop the last TD from the list
	HCTD* Reverse(HCTD* current)
	{
		HCTD *result = NULL,*temp;
		while (current)
		{
			temp = (HCTD*)current->Next;
			current->Next = (u32)result;
			result = current;
			current = temp;
		}
		return result;
	}

	//	  Called from interrupt...
	//	  Control endpoints use a state machine to progress through the transfers
	void ProcessDoneQueue(Endpoint* endpoint, int status /*u32 tdList*/)
	{
		//HCTD* list = Reverse((HCTD*)tdList);
		//while (list)
		{
			//Endpoint* endpoint = (Endpoint*)(list-1);
			//list = (HCTD*)list->Next;
			int ep = endpoint->Address();
			bool in = endpoint->Flags & 0x80;
			//int status = (endpoint->TDHead.Control >> 28) & 0xF;

			//LOG(2, "ProcessDoneQueue %02X %08X\n",ep,endpoint->TDHead.Control);

			if (status != 0)
			{
				LOG(2, "[Error]: ProcessDoneQueue status %02X %d\n",ep,status);
				endpoint->CurrentState = Endpoint::Idle;
			} else {
				switch (endpoint->CurrentState)
				{
					case Endpoint::SetupQueued:
						if (endpoint->Length == 0)
							Transfer(endpoint,in ? TOKEN_OUT : TOKEN_IN,0,0,Endpoint::StatusQueued);	// Skip Data Phase
						else
							Transfer(endpoint,in ? TOKEN_IN : TOKEN_OUT,endpoint->Data,endpoint->Length, Endpoint::DataQueued);    // Setup is done, now Data
						break;

					case Endpoint::DataQueued:
						if (endpoint->TDHead.CurrBufPtr)
							endpoint->Length = endpoint->TDHead.CurrBufPtr - (u32)endpoint->Data;

						if (ep == 0)
							Transfer(endpoint,in ? TOKEN_OUT : TOKEN_IN,0,0,Endpoint::StatusQueued);	// Data is done, now Status, Control only
						else
							endpoint->CurrentState = Endpoint::Idle;
						break;

					case Endpoint::StatusQueued:	// Transaction is done
						endpoint->CurrentState = Endpoint::Idle;
						break;
				}
			}

			//	  Complete, flag if we need a callback
			if (endpoint->Callback && endpoint->CurrentState == Endpoint::Idle)
			{
				endpoint->CurrentState = Endpoint::CallbackPending;
				_callbacksPending++;
			}
		}
	}

	//	Hack to reset devices that don't want to connect
	int AddDevice(int hub, int port, bool isLowSpeed)
	{
		int device = AddDeviceCore(hub,port,isLowSpeed);
        if (device < 0)
		{
			LOG(0, "========RETRY ADD DEVICE========\n");	// This will go for ever.. TODO power cycle root?
            Disconnect(hub,port);	// Could not read descriptor at assigned address, reset this port and try again
            ResetPort(hub,port);	// Cheap bluetooth dongles often need this on a hotplug
            return -1;
        }
		return device;
	}

	int AddDeviceCore(int hub, int port, bool isLowSpeed)
	{
		int lowSpeed = isLowSpeed ? 0x2000 : 0;
		DeviceDescriptor desc;
        int ret;

        ret = hal_usbhost_get_chan(&EndpointZero.chan);
        if (ret) {
            ASSERT(false, "Failed to get chan for ep0: %d", ret);
        }
        ret = hal_usbhost_get_chan(&EndpointZero.chan_ctrl_in);
        if (ret) {
            ASSERT(false, "Failed to get ctrl in chan for ep0: %d", ret);
        }
        chan_ep_map[EndpointZero.chan] = &EndpointZero;
        chan_ep_map[EndpointZero.chan_ctrl_in] = &EndpointZero;

        struct HAL_USBHOST_CHAN_TYPE_T chan_type;
        memset(&chan_type, 0, sizeof(chan_type));
        chan_type.ep_in = 0;
        chan_type.ep_num = 0;
        chan_type.ep_type = HAL_USBHOST_EP_CTRL;
        chan_type.mps = 8;
        ret = hal_usbhost_init_chan(EndpointZero.chan, &chan_type);
        if (ret) {
            ASSERT(false, "Failed to init chan %d for ep0: %d", EndpointZero.chan, ret);
        }
        chan_type.ep_in = 1;
        ret = hal_usbhost_init_chan(EndpointZero.chan_ctrl_in, &chan_type);
        if (ret) {
            ASSERT(false, "Failed to init ctrl in chan %d for ep0: %d", EndpointZero.chan_ctrl_in, ret);
        }

        ret = hal_usbhost_update_chan_mps(EndpointZero.chan, 8);
        ASSERT(ret == 0, "usbhost update mps failed: %d", ret);
        ret = hal_usbhost_update_chan_mps(EndpointZero.chan_ctrl_in, 8);
        ASSERT(ret == 0, "usbhost ctrl in update mps failed: %d", ret);

		EndpointZero.EndpointDescriptor.Control = (8 << 16) | lowSpeed;			   // MaxPacketSize == 8
		int r = GetDescriptor(0,DESCRIPTOR_TYPE_DEVICE,0,(u8*)&desc,8);
		if (r < 0)
		{
			LOG(0, "FAILED TO LOAD DESCRIPTOR FOR DEVICE 0\n");
			return r;
		}

		EndpointZero.EndpointDescriptor.Control = (desc.bMaxPacketSize << 16) | lowSpeed;	 // Actual MaxPacketSize

        ret = hal_usbhost_update_chan_mps(EndpointZero.chan, desc.bMaxPacketSize);
        ASSERT(ret == 0, "usbhost update mps failed: %d", ret);
        ret = hal_usbhost_update_chan_mps(EndpointZero.chan_ctrl_in, desc.bMaxPacketSize);
        ASSERT(ret == 0, "usbhost ctrl in update mps failed: %d", ret);

		r = GetDescriptor(0,DESCRIPTOR_TYPE_DEVICE,0,(u8*)&desc,sizeof(desc));
		if (r < 0)
			return r;

		LOG(3, "\nClass %02X found %04X:%04X\n\n",desc.bDeviceClass,desc.idVendor,desc.idProduct);

		//	  Now assign the device an address, move off EndpointZero
		int device = 0;
		for (int i = 0; i < MAX_DEVICES; i++)
		{
			if (Devices[i].Port == 0)
			{
				device = i+1;
				break;
			}
		}
		if (!device)
			return ERR_DEVICE_NONE_LEFT;

		r = SetAddress(0,device);
		if (r)
			return r;

		DelayMS(2);

		// Now at a nonzero address, create control endpoint
		Device* dev = &Devices[device-1];
		dev->Init(&desc,hub,port,device,lowSpeed);
		AddEndpoint(device,0,ENDPOINT_CONTROL,desc.bMaxPacketSize,0);
		_connectPending = 0;

        ret = hal_usbhost_update_chan_dev_addr(EndpointZero.chan, device);
        ASSERT(ret == 0, "usbhost update dev addr failed: %d", ret);
        ret = hal_usbhost_update_chan_dev_addr(EndpointZero.chan_ctrl_in, device);
        ASSERT(ret == 0, "usbhost ctrl in update dev addr failed: %d", ret);

		//	Verify this all works
		r = GetDescriptor(device,DESCRIPTOR_TYPE_DEVICE,0,(u8*)&desc,sizeof(desc));
		if (r < 0)
			return r;

		//	Set to interface 0 by default
		//	Calls LoadDevice if interface is found
		r = SetConfigurationAndInterface(device,1,0,&desc);

		if (desc.bDeviceClass == CLASS_HUB)
			InitHub(device);			// Handle hubs in this code

		return device;
	}

	// Walk descriptors and create endpoints for a given device
	// TODO configuration !=1, alternate settings etc.
	int SetConfigurationAndInterface(int device, int configuration, int interfaceNumber, DeviceDescriptor* desc)
	{
		u8 buffer[255];
		int err = GetDescriptor(device,DESCRIPTOR_TYPE_CONFIGURATION,0,buffer,sizeof(buffer));
		if (err < 0)
			return err;

		err = SetConfiguration(device,configuration);
		if (err < 0)
			return err;

		//	Add the endpoints for this interface
		int len = buffer[2] | (buffer[3] << 8);
		u8* d = buffer;
		u8* end = d + len;
		InterfaceDescriptor* found = 0;
		while (d < end)
		{
			if (d[1] == DESCRIPTOR_TYPE_INTERFACE)
			{
				InterfaceDescriptor* id = (InterfaceDescriptor*)d;
				if (id->bInterfaceNumber == interfaceNumber)
				{
					found = id;
					d += d[0];
					while (d < end && d[1] != DESCRIPTOR_TYPE_INTERFACE)
					{
						switch (d[1])
						{
							case DESCRIPTOR_TYPE_ENDPOINT:
								AddEndpoint(device,(EndpointDescriptor*)d);
								break;
							default:
								LOG(2, "Skipping descriptor %02X (%d bytes)\n",d[1],d[0]);
						}
						d += d[0];
					}
				}
			}
			d += d[0];
		}

		if (!found)
			return ERR_INTERFACE_NOT_FOUND;
		OnLoadDevice(device,desc,found, end);
#ifdef USB_SLEEP_TEST
        _sleepCountDown = MS_TO_TICKS(2000);
#endif
		return 0;
	}

	void Init()
	{
		LOG(1, "USB INIT (Controller is %d bytes)\n",sizeof(*this));
#ifdef CHIP_BEST2001
#else
        memset((void *)this,0,sizeof(HostController));
		//hal_sysfreq_req(HAL_SYSFREQ_USER_USB, HAL_CMU_FREQ_52M);
#endif
        //DelayMS(40);
        EndpointZero.Init();
		EndpointZero.CurrentState = Endpoint::NotQueued;
		HWInit(&CommunicationArea);
        _frameNumber = hal_sys_timer_get();
        DelayMS(40);
	}

	void ResetPort(int hub, int port)
	{
        LOG(1,"ResetPort (1/2) Hub:%d Port:%d\n",hub,port);
#ifdef SIMU
        hal_usbhost_port_reset(1);
#else
        hal_usbhost_port_reset(20);
#endif

#ifdef SIMU
        hal_sys_timer_delay(MS_TO_TICKS(1));
#else
        hal_sys_timer_delay(MS_TO_TICKS(100));
#endif

        LOG(1,"ResetPort (2/2) Hub:%d Port:%d\n",hub,port);
        _rootHubStatusChange = 0;
#ifdef SIMU
        hal_usbhost_port_reset(1);
#else
        hal_usbhost_port_reset(20);
#endif

#if 0
		LOG(2,"ResetPort Hub:%d Port:%d\n",hub,port);
		_connectPending++;			// Only reset/add 1 device at a time
		if (hub == 0)
			LPC_USB->HcRhPortStatus1 = PortResetStatus;	// Reset Root Hub, port 1
		else
			SetPortReset(hub,port);	// or reset other hub
#endif
	}

	void Disconnect(int hub, int port)
	{
		LOG(2, "Disconnect Hub:%d Port:%d\n",hub,port);	// Mark a device for destruction
		for (int i = 0; i < MAX_DEVICES; i++)
		{
			Device* dev = Devices + i;
			if (dev->Port == port && dev->Hub == hub)
			{
                LOG(1, "Found disconnect device:%d\n",i+1);    // Mark a device for destruction

				//	Disconnect everything that is attached to this device if it is a hub
				for (int p = 0; p < dev->HubPortCount; p++)
					Disconnect(i+1,p+1);

				if ((_skipCleanupBitmap & SKIP_CLEANUP_FILE_SYSTEM) == 0) {
					OnUnloadDevice(i+1);
				}

				//	Now release endpoints
				for (int j = 1; j < MAX_ENDPOINTS_PER_DEVICE*2; j += 2)
				{
					u8 endpointIndex = dev->_endpointMap[j];
					if (endpointIndex != 0xFF)
						Release(Endpoints + endpointIndex);
				}
				dev->Port = 0;	// Device is now free
				dev->Flags = 0;

				break;
			}
		}

        if (hub == 0) {
            LOG(0, "Disconnect: release ep0\n");
            Release(&EndpointZero);
            EndpointZero.CurrentState = Endpoint::NotQueued;
#ifdef USB_SLEEP_TEST
            if ((_skipCleanupBitmap & SKIP_CLEANUP_CLOSE) == 0) {
                hal_usbhost_close();
                hal_usbhost_detect(HAL_USBHOST_PLUG_IN, usb_plug_handler);
            }
#endif
        }
	}

	// called after reset
	void Connect(int hub, int port, bool lowspeed)
	{
		LOG(3, "Connect Hub:%d Port:%d %s\n",hub,port,lowspeed ? "slow" : "full");
		AddDevice(hub,port,lowspeed);
	}

    void ReconnectCleanup(int hub, int port)
    {
        LOG(4, "%s: hub=%d port=%d ep0-chan=%d", __FUNCTION__, hub, port, EndpointZero.chan);

        if (hub != 0 || EndpointZero.chan == HAL_USBHOST_CHAN_NONE) {
            return;
        }

        _skipCleanupBitmap = SKIP_CLEANUP_FILE_SYSTEM;
#if defined(USB_WAKEUP_OPEN)
        _skipCleanupBitmap |= SKIP_CLEANUP_HW_CHAN | SKIP_CLEANUP_CLOSE;
#endif
#if defined(USB_WAKEUP_RESET)
        _skipCleanupBitmap |= SKIP_CLEANUP_CLOSE;
#endif
        Disconnect(hub, port);
        _skipCleanupBitmap = 0;
    }

	// Called from interrupt
	void HubStatusChange(int hub, int port, u32 status)
	{
		LOG(3, "HubStatusChange Hub:%d Port:%d %08x\n",hub,port,(uint32_t)status);

		if (_rootHubEvent == HAL_USBHOST_PORT_CONN) {
			ResetPort(hub,port);			// Reset to initiate connect (state machine?)
            // Disconnect if no port events in 500 ms
			_disconnCountdown = MS_TO_TICKS(500);
		} else if (_rootHubEvent == HAL_USBHOST_PORT_DISCONN) {
            Disconnect(hub,port);
		} else if (_rootHubEvent == HAL_USBHOST_PORT_EN_LS ||
		        _rootHubEvent == HAL_USBHOST_PORT_EN_FS ||
		        _rootHubEvent == HAL_USBHOST_PORT_EN_HS) {
			if (_rootHubEvent == HAL_USBHOST_PORT_EN_LS) {
				port |= 0x80;
			}
			_connectHub = hub;
			_connectPort = port;

            ReconnectCleanup(hub, port);

			_connectCountdown = MS_TO_TICKS(200);		// Schedule a connection in 200ms
		}
	}

	#define HOST_CLK_EN		(1<<0)
	#define PORTSEL_CLK_EN	(1<<3)
	#define AHB_CLK_EN		(1<<4)
	#define CLOCK_MASK		(HOST_CLK_EN | PORTSEL_CLK_EN | AHB_CLK_EN)

	#define  FRAMEINTERVAL		(12000-1)	// 1ms
	#define  DEFAULT_FMINTERVAL	((((6 * (FRAMEINTERVAL - 210)) / 7) << 16) | FRAMEINTERVAL)

	void DelayMS(int ms)
	{
		hal_sys_timer_delay(MS_TO_TICKS(ms));
	}

	static void HWInit(HCCA* cca)
	{
#ifdef USB_SLEEP_TEST
        hal_usbhost_detect(HAL_USBHOST_PLUG_IN, usb_plug_handler);
#else
        hal_usbhost_open(usb_port_handler, NULL);
#endif
	}
};

//====================================================================================
//====================================================================================
//	  Host controller instance and Interrupt handler

static HostController _controller;

static void ep_transfer_callback(uint8_t chan, uint8_t *buf, uint32_t len, enum HAL_USBHOST_XFER_ERR_T error)
{
    Endpoint *endpoint = chan_ep_map[chan];
    if (endpoint == NULL) {
        return;
    }
    if (endpoint->CurrentState == Endpoint::DataQueued && (endpoint->Flags & 0x80)
            && error == HAL_USBHOST_XFER_ERR_NONE) {
        ASSERT(len <= endpoint->Length, "Data in buffer too small: expect=%d, cur=%d", len, endpoint->Length);
        memcpy(endpoint->Data, endpoint->dma_buf, len);
    }
    _controller.ProcessDoneQueue(endpoint, error);
}

static void usb_port_handler(enum HAL_USBHOST_PORT_EVENT_T evt)
{
    _controller._rootHubEvent = evt;
    _controller._rootHubStatusChange++; //  Just flag the controller, will be processed in USBLoop
}

#ifdef USB_SLEEP_TEST
static void usb_plug_handler(enum HAL_USBHOST_PLUG_STATUS_T status)
{
    _controller._plugStatus = status;
    _controller._plugStatusChange++;
}
#endif

#if 0
void USB_IRQHandler (void)
{
	u32 int_status = LPC_USB->HcInterruptStatus;

	if (int_status & RootHubStatusChange)	//	Root hub status change
		_controller._rootHubStatusChange++;	//	Just flag the controller, will be processed in USBLoop

	u32 head = 0;
	if (int_status & WritebackDoneHead)
	{
		head = _controller.CommunicationArea.DoneHead;		// Writeback Done
		_controller.CommunicationArea.DoneHead = 0;
	}
	LPC_USB->HcInterruptStatus = int_status;

	if (head)
	   _controller.ProcessDoneQueue(head);	 // TODO - low bit can be set BUGBUG
}
#endif

//====================================================================================
//====================================================================================
//	  API Methods

void USBInit()
{
	return _controller.Init();
}

void USBLoop()
{
	return _controller.Loop();
}

u8* USBGetBuffer(u32* len)
{
	*len = USB_RAM_SIZE - sizeof(HostController);
	return _controller.SRAM;
}

static Setup* GetSetup(int device)
{
	if (device == 0)
		return &_controller._setupZero;

	if (device < 1 || device > MAX_DEVICES)
		return 0;
	return &_controller.Devices[device-1].SetupBuffer;
}

//	Loop until IO on endpoint is complete
static int WaitIODone(Endpoint* endpoint)
{
	if (endpoint->CurrentState == Endpoint::NotQueued)
		return 0;
	while (endpoint->CurrentState != Endpoint::Idle && endpoint->CurrentState != Endpoint::Free) {
		USBLoop();	// May generate callbacks, mount or unmount devices etc
	}
	if (endpoint->CurrentState == Endpoint::Free) {
		return ERR_DEVICE_NONE_LEFT;
	}
	int status = endpoint->Status();
	if (status == 0)
		return endpoint->Length;
	return -status;
}

int USBTransfer(int device, int ep, u8 flags, u8* data, int length, USBCallback callback, void* userData)
{
	int ret;
	Endpoint* endpoint = _controller.GetEndpoint(device,ep);
	if (!endpoint) {
        LOG(2, "USBTransfer: endpoint not found: device=%d ep=0x%02x", device, ep);
		return ERR_ENDPOINT_NOT_FOUND;
	}

    //LOG(4,"USBTransfer: device=%d, ep=0x%02x, flags=0x%02x, length=%d", device, ep, flags, length);

	ret = WaitIODone(endpoint);
	if (ret < 0) {
		return ret;
	}
	endpoint->Flags = flags;
	endpoint->Data = data;
	endpoint->Length = length;
	endpoint->Callback = callback;
	endpoint->UserData = userData;
	if (ep == 0) {
		ret = _controller.Transfer(endpoint,TOKEN_SETUP,(u8*)GetSetup(device),8,Endpoint::SetupQueued);
	} else {
		ret = _controller.Transfer(endpoint,flags & 0x80 ? TOKEN_IN : TOKEN_OUT,data,length,Endpoint::DataQueued);
	}
	if (ret) {
		LOG(0, "===>USBTransfer: transfer err, ret:%d", ret);
		return IO_PENDING;
	}
	if (callback) {
		return IO_PENDING;
	}
	return WaitIODone(endpoint);
}

int USBControlTransfer(int device, int request_type, int request, int value, int index, u8* data, int length, USBCallback callback, void * userData)
{
    struct HAL_USBHOST_SETUP_XFER_T usbhost_setup;
	Setup* setup = GetSetup(device);
	if (!setup)
		return ERR_DEVICE_NOT_FOUND;

	// Async control calls may overwrite setup buffer of previous call, so we need to wait before setting up next call
	WaitIODone(_controller.GetEndpoint(device,0));

	setup->bm_request_type = request_type;
	setup->b_request = request;
	setup->w_value = value;
	setup->w_index = index;
	setup->w_length = length;
	//return USBTransfer(device,0,request_type & DEVICE_TO_HOST,data,length,callback,userData);

    if (sizeof(*setup) != sizeof(usbhost_setup.setup_pkt)) {
        ASSERT(false, "USBControlTransfer: usb_dma_out_buffer too small");
    }

    if ((unsigned int)length > sizeof(usb_dma_in_buffer)) {
        ASSERT(false, "USBControlTransfer: usb_dma_in_buffer too small: length=%d", length);
    }

    usbhost_setup.chan_out = _controller.GetEndpoint(device,0)->chan;
    usbhost_setup.chan_in = _controller.GetEndpoint(device,0)->chan_ctrl_in;
    memcpy(&usbhost_setup.setup_pkt, setup, sizeof(*setup));
    usbhost_setup.data_buf = (uint8_t *)usb_dma_in_buffer;
    usbhost_setup.buf_len = sizeof(usb_dma_in_buffer);
    usbhost_setup.next_stage = data ? HAL_USBHOST_SETUP_DATA_IN : HAL_USBHOST_SETUP_STATUS_IN;
    usbhost_setup.handler = NULL;

    int ret;
    uint32_t recv_len;
    ret = hal_usbhost_start_setup_xfer(&usbhost_setup, &recv_len);
    //ASSERT(ret == 0, "Failed to start setup xfer: %d", ret);
    if (ret) {
        LOG(1, "Failed to start setup xfer: %d", ret);
        return ERR_DEVICE_NOT_FOUND;
    }
    ASSERT((uint32_t)length >= recv_len, "Setup xfer recv too many data: length=%d, recv_len=%d", length, recv_len);
    if (recv_len > 0) {
        memcpy(data, usb_dma_in_buffer, recv_len);
    }
    return 0;
}

int  USBInterruptTransfer(int device, int ep, u8* data, int length, USBCallback callback, void* userData)
{
	return USBTransfer(device,ep,(ep & 0x80) | ENDPOINT_INTERRUPT,data,length,callback,userData);
}

int  USBBulkTransfer(int device, int ep, u8* data, int length, USBCallback callback, void* userData)
{
	return USBTransfer(device,ep,(ep & 0x80) | ENDPOINT_BULK,data,length,callback,userData);
}

int GetDescriptor(int device, int descType,int descIndex, u8* data, int length)
{
    return USBControlTransfer(device,DEVICE_TO_HOST | RECIPIENT_DEVICE, GET_DESCRIPTOR,(descType << 8)|(descIndex), 0, data, length, 0, 0);
}

int GetString(int device, int index, char* dst, int length)
{
    u8 buffer[255];
    int le = GetDescriptor(device,DESCRIPTOR_TYPE_STRING,index,buffer,sizeof(buffer));
    if (le < 0)
		return le;
	if (length < 1)
		return -1;
	length <<= 1;
	if (le > length)
		le = length;
    for (int j = 2; j < le; j += 2)
        *dst++ = buffer[j];
    *dst = 0;
	return (le>>1)-1;
}

int SetAddress(int device, int new_addr)
{
	return USBControlTransfer(device,HOST_TO_DEVICE | RECIPIENT_DEVICE, SET_ADDRESS, new_addr, 0, 0, 0, 0, 0);
}

int SetConfiguration(int device, int configNum)
{
	return USBControlTransfer(device,HOST_TO_DEVICE | RECIPIENT_DEVICE, SET_CONFIGURATION, configNum, 0, 0, 0, 0, 0);
}

int SetInterface(int device, int ifNum, int altNum)
{
	return USBControlTransfer(device,HOST_TO_DEVICE | RECIPIENT_INTERFACE, SET_INTERFACE, altNum, ifNum, 0, 0, 0, 0);
}

//	HUB stuff
int SetPortFeature(int device, int feature, int index)
{
    return USBControlTransfer(device,HOST_TO_DEVICE | REQUEST_TYPE_CLASS | RECIPIENT_OTHER,SET_FEATURE,feature,index,0,0, 0, 0);
}

int ClearPortFeature(int device, int feature, int index)
{
    return USBControlTransfer(device,HOST_TO_DEVICE | REQUEST_TYPE_CLASS | RECIPIENT_OTHER,CLEAR_FEATURE,feature,index,0,0, 0, 0);
}

int SetPortPower(int device, int port)
{
    int r = SetPortFeature(device,PORT_POWER,port);
    _controller.DelayMS(20);	// 80ms to turn on a hubs power... DESCRIPTOR? todo
    return r;
}

int SetPortReset(int device, int port)
{
    return SetPortFeature(device,PORT_RESET,port);
}

int GetPortStatus(int device, int port, u32* status)
{
    return USBControlTransfer(device,DEVICE_TO_HOST | REQUEST_TYPE_CLASS | RECIPIENT_OTHER,GET_STATUS,0,port,(u8*)status,4, 0, 0);
}
