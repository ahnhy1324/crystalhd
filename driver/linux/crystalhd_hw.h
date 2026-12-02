/***************************************************************************
 * Copyright (c) 2005-2009, Broadcom Corporation.
 *
 *  Name: crystalhd_hw . h
 *
 *  Description:
 *		BCM70012 Linux driver hardware layer.
 *
 *  HISTORY:
 *
 **********************************************************************
 * This file is part of the crystalhd device driver.
 *
 * This driver is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 2 of the License.
 *
 * This driver is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this driver.  If not, see <http://www.gnu.org/licenses/>.
 **********************************************************************/

#ifndef _CRYSTALHD_HW_H_
#define _CRYSTALHD_HW_H_

#include <linux/device.h>
#include <linux/mutex.h>
#include <linux/semaphore.h>
#include "crystalhd_fw_if.h"
#include "crystalhd_misc.h"
#include "DriverFwShare.h"
#include "FleaDefs.h"

/* HW constants..*/
#define DMA_ENGINE_CNT		2
#define MAX_PIB_Q_DEPTH		64
#define MIN_PIB_Q_DEPTH		2
#define WR_POINTER_OFF		4
#define MAX_VALID_POLL_CNT	1000
#define CRYSTALHD_DMA_DESC_MAX_XFER_BYTES	(0x7fffffU * 4U)

#define TX_WRAP_THRESHOLD 128 * 1024

#define	NUMBER_OF_TRANSFERS_TX_SIDE				1
#define NUMBER_OF_TRANSFERS_RX_SIDE				2

struct BC_DRV_PIC_INFO {
	struct C011_PIB			DecoPIB;
	struct BC_DRV_PIC_INFO		*Flink;
};

union desc_low_addr_reg {
	struct {
#ifdef	__LITTLE_ENDIAN_BITFIELD
		uint32_t	list_valid:1;
		uint32_t	reserved:4;
		uint32_t	low_addr:27;
#else
		uint32_t	low_addr:27;
		uint32_t	reserved:4;
		uint32_t	list_valid:1;
#endif
	};

	uint32_t	whole_reg;

};

struct dma_descriptor {	/* 8 32-bit values */
#ifdef	__LITTLE_ENDIAN_BITFIELD
	/* 0th u32 */
	uint32_t sdram_buff_addr:28;	/* bits 0-27:  SDRAM Address */
	uint32_t res0:4;		/* bits 28-31: Reserved */

	/* 1st u32 */
	uint32_t buff_addr_low;		/* 1 buffer address low */
	uint32_t buff_addr_high;	/* 2 buffer address high */

	/* 3rd u32 */
	uint32_t res2:2;		/* 0-1 - Reserved */
	uint32_t xfer_size:23;		/* 2-24 = Xfer size in words */
	uint32_t res3:6;		/* 25-30 reserved */
	uint32_t intr_enable:1;		/* 31 - Interrupt After this desc */

	/* 4th u32 */
	uint32_t endian_xlat_align:2;	/* 0-1 Endian Translation */
	uint32_t next_desc_cont:1;	/* 2 - Next desc is in contig memory */
	uint32_t res4:25;		/* 3 - 27 Reserved bits */
	uint32_t fill_bytes:2;		/* 28-29 Bits Fill Bytes */
	uint32_t dma_dir:1;		/* 30 bit DMA Direction */
	uint32_t last_rec_indicator:1;	/* 31 bit Last Record Indicator */

	/* 5th u32 */
	uint32_t next_desc_addr_low;	/* 32-bits Next Desc Addr lower */

	/* 6th u32 */
	uint32_t next_desc_addr_high;	/* 32-bits Next Desc Addr Higher */

	/* 7th u32 */
	uint32_t res8;			/* Last 32bits reserved */
#else
	/* 0th u32 */
	uint32_t res0:4;		/* bits 28-31: Reserved */
	uint32_t sdram_buff_addr:28;	/* bits 0-27:  SDRAM Address */

	/* 1st u32 */
	uint32_t buff_addr_low;		/* 1 buffer address low */
	uint32_t buff_addr_high;	/* 2 buffer address high */

	/* 3rd u32 */
	uint32_t intr_enable:1;		/* 31 - Interrupt After this desc */
	uint32_t res3:6;		/* 25-30 reserved */
	uint32_t xfer_size:23;		/* 2-24 = Xfer size in words */
	uint32_t res2:2;		/* 0-1 - Reserved */

	/* 4th u32 */
	uint32_t last_rec_indicator:1;	/* 31 bit Last Record Indicator */
	uint32_t dma_dir:1;		/* 30 bit DMA Direction */
	uint32_t fill_bytes:2;		/* 28-29 Bits Fill Bytes */
	uint32_t res4:25;		/* 3 - 27 Reserved bits */
	uint32_t next_desc_cont:1;	/* 2 - Next desc is in contig memory */
	uint32_t endian_xlat_align:2;	/* 0-1 Endian Translation */

	/* 5th u32 */
	uint32_t next_desc_addr_low;	/* 32-bits Next Desc Addr lower */

	/* 6th u32 */
	uint32_t next_desc_addr_high;	/* 32-bits Next Desc Addr Higher */

	/* 7th u32 */
	uint32_t res8;			/* Last 32bits reserved */
#endif
};

/*
 * We will allocate the memory in 4K pages
 * the linked list will be a list of 32 byte descriptors.
 * The  virtual address will determine what should be freed.
 */
struct dma_desc_mem {
	struct dma_descriptor		*pdma_desc_start;	/* 32-bytes for dma descriptor. should be first element */
	dma_addr_t		phy_addr;		/* physical address of each DMA desc */
	uint32_t		sz;
	struct dma_desc_mem	*Next;			/* points to Next Descriptor in chain */

};

/* DMA descriptor input independent of the frontend which owns the buffer. */
struct crystalhd_dma_desc_source {
	struct scatterlist	*sgl;
	uint32_t		dma_nents;
	bool			dir_tx;
	dma_addr_t		fill_addr;
	uint32_t		fill_size;
};

enum list_sts {
	sts_free		= 0,

	/* RX-Y Bits 0:7 */
	rx_waiting_y_intr	= 0x00000001,
	rx_y_error		= 0x00000004,

	/* RX-UV Bits 8:16 */
	rx_waiting_uv_intr	= 0x0000100,
	rx_uv_error		= 0x0000400,

	rx_sts_waiting		= (rx_waiting_y_intr|rx_waiting_uv_intr),
	rx_sts_error		= (rx_y_error|rx_uv_error),

	rx_y_mask		= 0x000000FF,
	rx_uv_mask		= 0x0000FF00,

};


enum INTERRUPT_STATUS {
	NO_INTERRUPT					= 0x0000,
	FPGA_RX_L0_DMA_DONE				= 0x0001, /*DONT CHANGE VALUES...SOME BITWIZE OPERATIONS WILL FAIL*/
	FPGA_RX_L1_DMA_DONE				= 0x0002, /*DONT CHANGE VALUES...SOME BITWIZE OPERATIONS WILL FAIL*/
	FPGA_TX_L0_DMA_DONE				= 0x0004, /*DONT CHANGE VALUES...SOME BITWIZE OPERATIONS WILL FAIL*/
	FPGA_TX_L1_DMA_DONE				= 0x0008, /*DONT CHANGE VALUES...SOME BITWIZE OPERATIONS WILL FAIL*/
	DECO_PIB_INTR					= 0x0010, /*DONT CHANGE VALUES...SOME BITWIZE OPERATIONS WILL FAIL*/
	DECO_FMT_CHANGE					= 0x0020,
	DECO_MBOX_RESP					= 0x0040,
	DECO_RESUME_FRM_INTER_PAUSE		= 0x0080, /*Not Handled in DPC Need to Fire Rx cmds on resume from Pause*/
};

enum ERROR_STATUS {
	NO_ERROR			=0,
	RX_Y_DMA_ERR_L0		=0x0001,/*DONT CHANGE VALUES...SOME BITWIZE OPERATIONS WILL FAIL*/
	RX_UV_DMA_ERR_L0	=0x0002,/*DONT CHANGE VALUES...SOME BITWIZE OPERATIONS WILL FAIL*/
	RX_Y_DMA_ERR_L1		=0x0004,/*DONT CHANGE VALUES...SOME BITWIZE OPERATIONS WILL FAIL*/
	RX_UV_DMA_ERR_L1	=0x0008,/*DONT CHANGE VALUES...SOME BITWIZE OPERATIONS WILL FAIL*/
	TX_DMA_ERR_L0		=0x0010,/*DONT CHANGE VALUES...SOME BITWIZE OPERATIONS WILL FAIL*/
	TX_DMA_ERR_L1		=0x0020,/*DONT CHANGE VALUES...SOME BITWIZE OPERATIONS WILL FAIL*/
	FW_CMD_ERROR		=0x0040,
	DROP_REPEATED		=0x0080,
	DROP_FLEA_FMTCH		=0x0100,/*We do not want to deliver the flea dummy frame*/
	DROP_DATA_ERROR		=0x0200,/*We were not able to get the PIB correctly so drop the frame. */
	DROP_SIZE_ERROR		=0x0400,/*We were not able to get the size properly from hardware. */
	FORCE_CANCEL		=0x8000
};

enum LIST_STATUS {
	ListStsFree=0,				/* Initial state and state the buffer is moved to Ready Buffer list. */
	RxListWaitingForYIntr=1,	/* When the Y Descriptor is posted. */
	RxListWaitingForUVIntr=2,	/* When the UV descriptor is posted. */
	TxListWaitingForIntr =4,
};

struct RX_DMA_LIST {
	enum LIST_STATUS		ListSts;
	/*LIST_ENTRY		ActiveList; */
	uint32_t			ActiveListLen;
	uint32_t			ListLockInd;					/* To Be Filled up During Init */
	uint32_t			ulDiscCount;					/* Discontinuity On this list */
	uint32_t			RxYFirstDescLADDRReg;			/* First Desc Low Addr Y	*/
	uint32_t			RxYFirstDescUADDRReg;			/* First Desc UPPER Addr Y	*/
	uint32_t			RxYCurDescLADDRReg;				/* Current Desc Low Addr Y	*/
	uint32_t			RxYCurDescUADDRReg;				/* First Desc Low Addr Y	*/
	uint32_t			RxYCurByteCntRemReg;			/* Cur Byte Cnt Rem Y		*/

	uint32_t			RxUVFirstDescLADDRReg;			/* First Desc Low Addr UV		*/
	uint32_t			RxUVFirstDescUADDRReg;			/* First Desc UPPER Addr UV		*/
	uint32_t			RxUVCurDescLADDRReg;			/* Current Desc Low Addr UV		*/
	uint32_t			RxUVCurDescUADDRReg;			/* Current Desc UPPER Addr UV	*/
	uint32_t			RxUVCurByteCntRemReg;			/* Cur Byte Cnt Rem UV			*/
};

struct tx_dma_pkt {
	struct dma_desc_mem		desc_mem;
	hw_comp_callback	call_back;
	const struct crystalhd_tx_buffer *buffer;
	/* Extra synchronous backing lease transferred after an unsafe cancel. */
	const struct crystalhd_tx_buffer *retained_buffer;
	void			*cb_context;
	uint32_t		list_tag;

};

/* Kernel-only Flea PIB snapshot. valid includes timestamp zero; the timestamp
 * keeps firmware units. eos_trailer records the trailer bit independently of
 * picture_flags and is not by itself proof that decoder drain completed.
 * Format-change packets, rejected pictures and Link leave this invalid.
 * Geometry is observed firmware data, not a validated native image layout.
 */
/* Format notifications are not pictures and must never consume a picture
 * token. This is a bounded PIB observation, qualified separately by a caller.
 */
struct crystalhd_rx_format_metadata {
	uint64_t firmware_timestamp;
	bool valid;
};

struct crystalhd_rx_metadata {
	uint64_t	firmware_timestamp;
	uint32_t	picture_number; /* Parsed repeat-filter value, including EOS sentinel. */
	uint32_t	picture_flags;
	uint32_t	picture_width;
	uint32_t	picture_height;
	uint32_t	row_width;
	uint32_t	pib_line;
#ifdef CRYSTALHD_ENABLE_FW_RESEARCH
	uint32_t	session_number;
#endif
	uint32_t	first_pixel_word; /* Saved bytes, unavailable for trailer EOS. */
	bool		valid;
	bool		eos_trailer;
};

struct crystalhd_rx_dma_pkt {
	struct dma_desc_mem			desc_mem;
	struct crystalhd_rx_buffer	*buffer;
	void			*cookie;
	uint64_t			capture_epoch;
	uint32_t			pkt_tag;
	uint32_t			flags;
	uint32_t			y_done_sz;
	uint32_t			uv_done_sz;
	BC_PIC_INFO_BLOCK		pib;
	struct crystalhd_rx_metadata	metadata;
	struct crystalhd_rx_format_metadata format_metadata;
	dma_addr_t			uv_phy_addr;
#ifdef CRYSTALHD_ENABLE_FW_RESEARCH
	uint64_t			receipt_run_id;
	uint32_t			receipt_index_plus_one;
	uint32_t			receipt_y_descriptor_count;
	uint32_t			receipt_uv_descriptor_count;
#endif
	struct  crystalhd_rx_dma_pkt	*next;
};

/* Process-context RX completion. The core never dereferences cookie. */
struct crystalhd_rx_completion {
	struct crystalhd_rx_buffer	*buffer;
	void			*cookie;
	struct C011_PIB		pib;
	struct crystalhd_rx_metadata metadata;
	struct crystalhd_rx_format_metadata format_metadata;
	uint64_t		capture_epoch;
	uint32_t		flags;
	uint32_t		y_done_sz;
	uint32_t		uv_done_sz;
};

/* Visible packed image extent, excluding padding lines and firmware metadata. */
struct crystalhd_rx_image {
	uint32_t	width;
	uint32_t	height;
	uint32_t	stride_bytes;
	uint32_t	payload_bytes;
};

/* Opt in to native progressive Flea YUYV pixels, replacing the legacy marker
 * with its saved first word. Caller exclusively owns the CPU-synchronized
 * completion and keeps its buffer/ops/cookie alive throughout this call.
 * No hardware access, release, requeue or device sync occurs. Every return
 * retains ownership; success is byte-idempotent, and a partial write failure
 * can be retried. Only success publishes image; legacy consumers must not
 * receive a completion after this helper is called.
 * NO_DATA denotes format/EOS, not completed drain; NOT_IMPL denotes an
 * unsupported snapshot/format/source; IO_ERROR denotes invalid picture data;
 * INV_ARG denotes invalid identity/geometry/extents. Write errors propagate.
 */
BC_STATUS crystalhd_rx_finish_yuyv(struct crystalhd_rx_completion *result,
				   struct crystalhd_rx_image *image);

struct crystalhd_hw_stats{
	uint32_t	rx_errors;
	uint32_t	tx_errors;
	uint32_t	freeq_count;
	uint32_t	rdyq_count;
	uint32_t	num_interrupts;
	uint32_t	dev_interrupts;
	uint32_t	cin_busy;
	uint32_t	pause_cnt;
	uint32_t	rx_success;
};

enum DECO_STATE {
	DECO_OPERATIONAL				= 0,			/* We start with this state.ST_FW_DWNLD,ST_CAPTURE,STOP_CAPTURE */
	DECO_INTER_PAUSED				= 1,			/* Driver Issued Pause To Decoder */
	DECO_INTER_PAUSE_IN_PROGRESS	= 2,			/* Pause CMD is pending with F/W  */
	DECO_INTER_RESUME_IN_PROGRESS	= 3,			/* Resume CMD is pending with F/W */
	DECO_STOPPED_BY_APP				= 4				/* After STOP Video I do not want to Throttle Decoder.So Special State */
};

/* */
/* These events can be used to notify the hardware layer */
/* to set up it adapter in proper state...or for anyother */
/* purpose for that matter. */
/* We will use this for intermediae events as defined below */

enum BRCM_EVENT {
	BC_EVENT_ADAPTER_INIT_FAILED	=0,
	BC_EVENT_ADAPTER_INIT_SUCCESS	=1,
	BC_EVENT_FW_DNLD_STARTED		=2,
	BC_EVENT_FW_DNLD_ERR			=3,
	BC_EVENT_FW_DNLD_DONE			=4,
	BC_EVENT_SYS_SHUT_DOWN			=5,
	BC_EVENT_START_CAPTURE			=6,
	BC_EVENT_START_CAPTURE_IMMI		=7,
	BC_EVENT_STOP_CAPTURE			=8,		/* Stop Capturing the Rx buffers Stop the DMA engines UnMapBuffers Discard Free and Ready list */
	BC_EVENT_DO_CLEANUP				=9,		/* Total Cleanup Rx And Tx side */
	BC_DISCARD_RX_BUFFERS			=10		/* Move all the Ready buffers to free list. Stop RX DMA. Post Rx Side buffers. */
};

struct crystalhd_hw; /* forward declaration for the types */
#ifdef CRYSTALHD_ENABLE_FW_RESEARCH
struct crystalhd_fw_command_observer;
#endif

/*typedef void*		(*HW_VERIFY_DEVICE)(struct crystalhd_adp*); */
/*typedef bool		(*HW_INIT_DEVICE_RESOURCES)(struct crystalhd_adp*); */
/*typedef bool		(*HW_CLEAN_DEVICE_RESOURCES)(struct crystalhd_adp*); */
typedef bool		(*HW_START_DEVICE)(struct crystalhd_hw*);
typedef bool		(*HW_STOP_DEVICE)(struct crystalhd_hw*);
/* typedef bool	(*HW_XLAT_AND_FIRE_SGL)(struct crystalhd_adp*,PVOID,PSCATTER_GATHER_LIST,uint32_t); */
/* typedef bool	(*HW_RX_XLAT_SGL)(struct crystalhd_adp*,crystalhd_dio_req *ioreq); */
typedef bool		(*HW_FIND_AND_CLEAR_INTR)(struct crystalhd_adp*,struct crystalhd_hw*);
typedef uint32_t	(*HW_READ_DEVICE_REG)(struct crystalhd_adp*,uint32_t);
typedef void		(*HW_WRITE_DEVICE_REG)(struct crystalhd_adp*,uint32_t,uint32_t);
typedef uint32_t	(*HW_READ_FPGA_REG)(struct crystalhd_adp*,uint32_t);
typedef void		(*HW_WRITE_FPGA_REG)(struct crystalhd_adp*,uint32_t,uint32_t);
typedef BC_STATUS	(*HW_READ_DEV_MEM)(struct crystalhd_hw*,uint32_t,uint32_t,uint32_t*);
typedef BC_STATUS	(*HW_WRITE_DEV_MEM)(struct crystalhd_hw*,uint32_t,uint32_t,const uint32_t*);
/* typedef bool		(*HW_INIT_DRAM)(struct crystalhd_adp*); */
/* typedef bool		(*HW_DISABLE_INTR)(struct crystalhd_adp*); */
/* typedef bool		(*HW_ENABLE_INTR)(struct crystalhd_adp*); */
typedef BC_STATUS	(*HW_POST_RX_SIDE_BUFF)(struct crystalhd_hw*,struct crystalhd_rx_dma_pkt*);
typedef bool		(*HW_CHECK_INPUT_FIFO)(struct crystalhd_hw*, uint32_t, uint32_t*,bool,uint8_t*);
typedef BC_STATUS	(*HW_PREPARE_TX_DMA)(struct crystalhd_hw*, uint32_t);
typedef void		(*HW_START_TX_DMA)(struct crystalhd_hw*, uint8_t, addr_64);
typedef BC_STATUS	(*HW_STOP_TX_DMA)(struct crystalhd_hw*);
/* typedef bool		(*HW_EVENT_NOTIFICATION)(struct crystalhd_adp*,BRCM_EVENT); */
/* typedef bool		(*HW_RX_POST_INTR_PROCESSING)(struct crystalhd_adp*,uint32_t,uint32_t); */
typedef void		(*HW_GET_DONE_SIZE)(struct crystalhd_hw *hw, uint32_t, uint32_t*, uint32_t*);
/* typedef bool		(*HW_ADD_DRP_TO_FREE_LIST)(struct crystalhd_adp*,crystalhd_dio_req *ioreq); */
typedef struct crystalhd_dio_req*	(*HW_FETCH_DONE_BUFFERS)(struct crystalhd_adp*,bool);
/* typedef bool		(*HW_ADD_ROLLBACK_RXBUF)(struct crystalhd_adp*,crystalhd_dio_req *ioreq); */
typedef bool		(*HW_PEEK_NEXT_DECODED_RXBUF)(struct crystalhd_hw*,uint64_t*,uint32_t*,uint32_t);
typedef BC_STATUS	(*HW_FW_PASSTHRU_CMD)(struct crystalhd_hw*,PBC_FW_CMD);
/* typedef bool		(*HW_CANCEL_FW_CMDS)(struct crystalhd_adp*,OS_CANCEL_CALLBACK); */
/* typedef void*	(*HW_GET_FW_DONE_OS_CMD)(struct crystalhd_adp*); */
/* typedef PBC_DRV_PIC_INFO	(*SEARCH_FOR_PIB)(struct crystalhd_adp*,bool,uint32_t); */
/* typedef bool		(*HW_DO_DRAM_PWR_MGMT)(struct crystalhd_adp*); */
typedef BC_STATUS	(*HW_FW_DOWNLOAD)(struct crystalhd_hw*,const uint8_t*,uint32_t);
typedef BC_STATUS	(*HW_ISSUE_DECO_PAUSE)(struct crystalhd_hw*, bool);
typedef void		(*HW_STOP_DMA_ENGINES)(struct crystalhd_hw*);
/*
typedef BOOLEAN		(*FIRE_RX_REQ_TO_HW)	(PHW_EXTENSION,PRX_DMA_LIST);
typedef BOOLEAN		(*PIC_POST_PROC)	(PHW_EXTENSION,PRX_DMA_LIST,PULONG);
typedef BOOLEAN		(*HW_ISSUE_DECO_PAUSE)	(PHW_EXTENSION,BOOLEAN,BOOLEAN);
typedef BOOLEAN		(*FIRE_TX_CMD_TO_HW)	(PCONTEXT_FOR_POST_TX);
*/
typedef void		(*NOTIFY_FLL_CHANGE)(struct crystalhd_hw*,bool);
typedef bool		(*HW_EVENT_NOTIFICATION)(struct crystalhd_hw*, enum BRCM_EVENT);

struct crystalhd_hw {
	struct tx_dma_pkt		tx_pkt_pool[DMA_ENGINE_CNT];
	spinlock_t		lock;

	uint32_t		tx_ioq_tag_seed;
	uint32_t		tx_list_post_index;

	struct crystalhd_rx_dma_pkt	*rx_pkt_pool_head;
	struct crystalhd_rx_dma_pkt	*rx_fallback_head;
	uint32_t		rx_pkt_tag_seed;

	bool			dev_started;
	/* Fatal stop; only terminal DMA proof permits teardown. */
	bool			dma_fault;
	struct crystalhd_adp	*adp;

	struct mutex		fwcmd_trans_mutex;
	struct mutex		fwcmd_mutex;
	wait_queue_head_t	fwcmd_event;
	bool			fwcmd_pending;
	/* Command-layer pre/postprocessing ownership, protected by hw->lock. */
	bool			fwcmd_trans_active;
	/* Low-level reply/postprocess ownership outlives the mailbox interrupt. */
	bool			fwcmd_active;
	bool			fwcmd_poisoned;
	int			fwcmd_evt_sts;
#ifdef CRYSTALHD_ENABLE_FW_RESEARCH
	/* Stack-owned only by the exclusive research ioctl and protected by
	 * hw->lock.  The firmware-command mutexes keep the owner alive until the
	 * synchronous low-level command returns.
	 */
	struct crystalhd_fw_command_observer *fwcmd_observer;
#endif

	uint32_t		pib_del_Q_addr;
	uint32_t		pib_rel_Q_addr;
	uint32_t		channelNum;

	struct crystalhd_dioq		*tx_freeq;
	struct crystalhd_dioq		*tx_actq;

	/* Rx DMA Engine Specific Locks */
	spinlock_t		rx_lock;
	uint32_t		rx_list_post_index;
	enum list_sts		rx_list_sts[DMA_ENGINE_CNT];
	struct crystalhd_dioq	*rx_rdyq;
	struct crystalhd_dioq	*rx_freeq;
	struct crystalhd_dioq	*rx_actq;
	uint64_t		rx_cancel_epoch;
	uint32_t		stop_pending;

	uint32_t		hw_pause_issued;

	uint32_t		fwcmdPostAddr;
	uint32_t		fwcmdPostMbox;
	uint32_t		fwcmdRespMbox;

	/* HW counters.. */
	struct crystalhd_hw_stats	stats;

	/* Picture Information Block Management Variables */
	uint32_t	PICWidth;	/* Pic Width Recieved On Format Change for link/With WidthField On Flea*/
	uint32_t	PICHeight;	/* Pic Height Recieved on format change[Link and Flea]/Not Used in Flea*/
	uint32_t	LastPicNo;	/* For Repeated Frame Detection */
	uint32_t	LastTwoPicNo;	/* For Repeated Frame Detection on Interlace clip*/
	uint32_t	LastSessNum;	/* For Session Change Detection */

	struct semaphore fetch_sem; /* semaphore between fetch and probe of the next picture information, since both will be in process context */

	uint32_t	RxCaptureState; /* 0 if capture is not enabled, 1 if capture is enabled, 2 if stop rxdma is pending */

	/* BCM70015 mods */
	uint32_t	PicQSts;		/* This is the bitmap given by PiCQSts Interrupt*/
	uint32_t	TxBuffInfoAddr;		/* Address of the TX Fifo in DRAM*/
	uint32_t	FleaRxPicDelAddr;	/* Memory address where the pictures are fired*/
	uint32_t	FleaFLLUpdateAddr;	/* Memory Address where FLL is updated*/
	uint32_t	FleaBmpIntrCnt;
	uint32_t	RxSeqNum;
	uint32_t	DrvEosDetected;
	uint32_t	DrvCancelEosFlag;

	uint32_t	SkipDropBadFrames;
	uint32_t	TemperatureRegVal;
	TX_INPUT_BUFFER_INFO	TxFwInputBuffInfo;

	enum DECO_STATE			DecoderSt;				/* Weather the decoder is paused or not*/
	uint32_t			PauseThreshold;
	uint32_t			ResumeThreshold;

	uint32_t				RxListPointer;					/* Treat the Rx List As Circular List */
	enum LIST_STATUS				TxList0Sts;
	enum LIST_STATUS				TxList1Sts;

	uint32_t			FleaEnablePWM;
	uint32_t			FleaWaitFirstPlaybackNotify;
	enum FLEA_POWER_STATES	FleaPowerState;
	/* Serializes runtime transitions and cleanup heartbeat access. */
	bool			FleaPowerTransition;
	bool			FleaPowerRecheck;
	/* An acknowledged decoder STOP keeps capture teardown clocked. */
	bool			FleaDecoderStopped;
	/* Actual TX preparation owners, distinct from passive FIFO queries. */
	uint32_t		FleaTxActive;
	/* Awake IRQ work owns firmware notifications after list retirement. */
	uint32_t		FleaIrqActive;
	/* External raw reads retain admission until their last MMIO access. */
	uint32_t		FleaRawActive;
	/* Nested cleanup holds exclude runtime PM, not other cleanup callers. */
	uint32_t		FleaCleanupActive;
#ifdef CRYSTALHD_ENABLE_PM_RESEARCH
	u64 FleaResearchSession;
	u64 FleaResearchContext;
#endif
	struct crystalhd_flea_power_snapshot FleaPowerSaved;
	uint32_t			EmptyCnt;
	bool				SingleThreadAppFIFOEmpty;
	bool				PwrDwnTxIntr; /* Got an TX FIFO status interrupt when in power down state */
	bool				PwrDwnPiQIntr; /* Got a Picture Q interrupt when in power down state */
	uint32_t			OLWatchDogTimer;
	uint32_t			ILWatchDogTimer;
	uint32_t			FwCmdCnt;
	bool				WakeUpDecodeDone; /* Used to indicate that the HW is awake to RX is running so we can actively manage power */

	uint64_t			TickCntDecodePU; /* Time when we first powered up to decode */
	uint64_t			TickSpentInPD; /* Total amount of time spent in PD */
	uint64_t			TickStartInPD; /* Tick count when we start in PD */
	uint32_t			PDRatio; /* % of time spent in power down. Goal is to keep this close to 50 */
	uint32_t			DefaultPauseThreshold; /* default threshold to set when we start power management */

/*	uint32_t			FreeListLen; */
/*	uint32_t			ReadyListLen; */

/* */
/*	Counters needed for monitoring purposes. */
/*	These counters are per session and will be reset to zero in */
/*  start capture. */
/* */
	uint32_t					DrvPauseCnt;					 /* Number of Times the driver has issued pause.*/
#if 0
	uint32_t					DrvServiceIntrCnt;				 /* Number of interrutps the driver serviced. */
	uint32_t					DrvIgnIntrCnt;					 /* Number of Interrupts Driver Ignored.NOT OUR INTR. */
	uint32_t					DrvTotalFrmDropped;				 /* Number of frames dropped by the driver.*/
#endif
	uint32_t					DrvTotalFrmCaptured;			 /* Numner of Good Frames Captured*/
#if 0
	uint32_t					DrvTotalHWErrs;					 /* Total HW Errors.*/
	uint32_t					DrvTotalPIBFlushCnt;			 /* Number of Times the driver flushed PIB Queues.*/
	uint32_t					DrvMissedPIBCnt;				 /* Number of Frames for which the PIB was not found.*/
	uint64_t					TickCntOnPause; */
	uint32_t					TotalTimeInPause;				/* In Milliseconds */
	uint32_t					RepeatedFramesCnt; */
#endif

/*	HW_VERIFY_DEVICE			pfnVerifyDevice; */
/*	HW_INIT_DEVICE_RESOURCES		pfnInitDevResources; */
/*	HW_CLEAN_DEVICE_RESOURCES		pfnCleanDevResources; */
	HW_START_DEVICE				pfnStartDevice;
	HW_STOP_DEVICE				pfnStopDevice;
/*	HW_XLAT_AND_FIRE_SGL			pfnTxXlatAndFireSGL; */
/*	HW_RX_XLAT_SGL				pfnRxXlatSgl; */
	HW_FIND_AND_CLEAR_INTR		pfnFindAndClearIntr;
	HW_READ_DEVICE_REG			pfnReadDevRegister;
	HW_WRITE_DEVICE_REG			pfnWriteDevRegister;
	HW_READ_FPGA_REG			pfnReadFPGARegister;
	HW_WRITE_FPGA_REG			pfnWriteFPGARegister;
	HW_READ_DEV_MEM				pfnDevDRAMRead;
	HW_WRITE_DEV_MEM			pfnDevDRAMWrite;
/*	HW_INIT_DRAM				pfnInitDRAM; */
/*	HW_DISABLE_INTR				pfnDisableIntr; */
/*	HW_ENABLE_INTR				pfnEnableIntr; */
	HW_POST_RX_SIDE_BUFF			pfnPostRxSideBuff;
	HW_CHECK_INPUT_FIFO			pfnCheckInputFIFO;
	HW_PREPARE_TX_DMA			pfnPrepareTxDMA;
	HW_START_TX_DMA				pfnStartTxDMA;
	HW_STOP_TX_DMA				pfnStopTxDMA;
	HW_GET_DONE_SIZE			pfnHWGetDoneSize;
/*	HW_EVENT_NOTIFICATION			pfnNotifyHardware; */
/*	HW_ADD_DRP_TO_FREE_LIST			pfnAddRxDRPToFreeList; */
/*	HW_FETCH_DONE_BUFFERS			pfnFetchReadyRxDRP; */
/*	HW_ADD_ROLLBACK_RXBUF			pfnRollBackRxBuf; */
	HW_PEEK_NEXT_DECODED_RXBUF		pfnPeekNextDeodedFr;
	HW_FW_PASSTHRU_CMD			pfnDoFirmwareCmd;
/*	HW_GET_FW_DONE_OS_CMD			pfnGetFWDoneCmdOsCntxt; */
/*	HW_CANCEL_FW_CMDS			pfnCancelFWCmds; */
/*	SEARCH_FOR_PIB				pfnSearchPIB; */
/*	HW_DO_DRAM_PWR_MGMT			pfnDRAMPwrMgmt; */
	HW_FW_DOWNLOAD				pfnFWDwnld;
	HW_ISSUE_DECO_PAUSE			pfnIssuePause;
	HW_STOP_DMA_ENGINES			pfnStopRXDMAEngines;
/*	FIRE_RX_REQ_TO_HW			pfnFireRx; */
/*	PIC_POST_PROC				pfnPostProcessPicture; */
/*	FIRE_TX_CMD_TO_HW			pfnFireTx; */
	NOTIFY_FLL_CHANGE			pfnNotifyFLLChange;
	HW_EVENT_NOTIFICATION		pfnNotifyHardware;
};

struct crystalhd_rx_dma_pkt *crystalhd_hw_alloc_rx_pkt(struct crystalhd_hw *hw);
void crystalhd_hw_free_rx_pkt(struct crystalhd_hw *hw, struct crystalhd_rx_dma_pkt *pkt);
void crystalhd_hw_retain_rx_pkt(struct crystalhd_hw *hw,
				struct crystalhd_rx_dma_pkt *pkt);
struct crystalhd_rx_dma_pkt *
crystalhd_hw_fetch_free_rx_pkt(struct crystalhd_hw *hw);
uint32_t crystalhd_hw_count_free_rx_pkts(struct crystalhd_hw *hw);
/* Caller must hold hw->lock; does not acquire a queue lock. */
uint32_t crystalhd_hw_count_free_rx_pkts_locked(struct crystalhd_hw *hw);
void crystalhd_tx_desc_rel_call_back(void *context, void *data);
void crystalhd_rx_pkt_rel_call_back(void *context, void *data);
void crystalhd_hw_delete_ioqs(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_create_ioqs(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_open(struct crystalhd_hw *hw, struct crystalhd_adp *adp);
BC_STATUS crystalhd_hw_close(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_fw_cmd_enter(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_fw_cmd_recovery_enter(struct crystalhd_hw *hw);
void crystalhd_hw_fw_cmd_leave(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_fw_cmd_begin(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_fw_cmd_wait(struct crystalhd_hw *hw);
/* Caller holds hw->lock and fwcmd_mutex; its mailbox post has not occurred. */
void crystalhd_hw_fw_cmd_abort_unposted_locked(struct crystalhd_hw *hw);
void crystalhd_hw_fw_cmd_end(struct crystalhd_hw *hw);
void crystalhd_hw_fw_cmd_complete(struct crystalhd_hw *hw);
/* Caller must hold fwcmd_trans_mutex. */
void crystalhd_hw_fw_cmd_reset_locked(struct crystalhd_hw *hw);
void crystalhd_hw_fw_cmd_reset(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_setup_dma_rings(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_free_dma_rings(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_tx_req_complete(struct crystalhd_hw *hw, uint32_t list_id, BC_STATUS cs);
BC_STATUS crystalhd_hw_fill_desc(const struct crystalhd_dma_desc_source *source,
				struct dma_descriptor *desc,
				dma_addr_t desc_paddr_base,
				uint32_t sg_cnt, uint32_t sg_st_ix,
				uint32_t sg_st_off, uint32_t xfr_sz,
				struct device *dev, uint32_t destDRAMaddr);
BC_STATUS crystalhd_xlat_dma_to_desc(
					const struct crystalhd_dma_desc_source *source,
					uint32_t capacity, uint32_t uv_offset,
					uint32_t uv_sg_ix, uint32_t uv_sg_off,
					struct dma_desc_mem *pdesc_mem,
					uint32_t *uv_desc_index,
					struct device *dev,
					uint32_t destDRAMaddr);
BC_STATUS crystalhd_xlat_tx_buffer_to_dma_desc(
					const struct crystalhd_tx_buffer *buffer,
					struct dma_desc_mem *pdesc_mem,
					uint32_t *uv_desc_index,
					struct device *dev,
					uint32_t destDRAMaddr);
BC_STATUS crystalhd_xlat_rx_buffer_to_dma_desc(
					struct crystalhd_rx_buffer *buffer,
					struct dma_desc_mem *pdesc_mem,
					uint32_t *uv_desc_index,
					struct device *dev);
/* RX error ISRs detach while holding rx_lock, then complete after releasing
 * it so the retry may acquire rx_lock again.
 */
struct crystalhd_rx_dma_pkt *crystalhd_rx_pkt_detach(struct crystalhd_hw *hw,
					uint32_t list_index,
					BC_STATUS comp_sts);
BC_STATUS crystalhd_rx_pkt_complete(struct crystalhd_hw *hw,
				    struct crystalhd_rx_dma_pkt *rx_pkt,
				    uint32_t list_index,
				    BC_STATUS comp_sts);
BC_STATUS crystalhd_rx_pkt_done(struct crystalhd_hw *hw,
				uint32_t list_index,
				BC_STATUS comp_sts);
BC_STATUS crystalhd_hw_post_tx(struct crystalhd_hw *hw,
				const struct crystalhd_tx_buffer *buffer,
				hw_comp_callback call_back, void *cb_context,
				uint32_t *list_id, uint8_t data_flags);
/* Process callers serialize post and cancel for the shared two-list engine.
 * The legacy ioctl path holds adp->tx_lock; session-exclusive stop paths hold
 * adp->user_lock for write. The list_id returned by post identifies an IRQ
 * completion only and never limits engine-wide cancellation.
 */
BC_STATUS crystalhd_hw_cancel_all_tx(struct crystalhd_hw *hw);
/* Only after a fatal engine stop and IRQ synchronization, transfer exactly
 * this synchronous caller's extra lease and sever its stack waiter. Caller
 * excludes submissions; false means no matching packet retains the buffer.
 */
bool crystalhd_hw_retain_tx_buffer(struct crystalhd_hw *hw,
				   const struct crystalhd_tx_buffer *buffer,
				   void *completion_context);
/* Pure process-context cleanup after DMA/IRQ quiescence and operation
 * exclusion. Detach every TX identity before putting retained leases; no
 * borrowed completion callback is invoked. Must precede DIO pool teardown.
 */
void crystalhd_hw_retire_tx_quiesced(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_add_cap_buffer(struct crystalhd_hw *hw,
				      struct crystalhd_rx_buffer *buffer,
				      bool en_post);
BC_STATUS crystalhd_hw_repost_cap_buffer(struct crystalhd_hw *hw,
					 struct crystalhd_rx_dma_pkt *pkt);
BC_STATUS crystalhd_hw_get_cap_buffer(struct crystalhd_hw *hw,
				      struct crystalhd_rx_completion *result,
				      uint64_t expected_epoch);
BC_STATUS crystalhd_hw_try_get_cap_buffer(struct crystalhd_hw *hw,
					  struct crystalhd_rx_completion *result,
					  uint64_t expected_epoch);
BC_STATUS crystalhd_hw_start_capture(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_stop_capture(struct crystalhd_hw *hw, bool unmap);
/* Caller holds fetch_sem and a session lifetime lease (reader is sufficient),
 * with IRQ delivery drained. No parallel process caller may mutate RX state;
 * TX under the same session reader does not change RX inventory.
 * Positive fixed-inventory proof that no RX registration remains owned.
 * This is not a terminal fence for TX, PCI teardown or arbitrary faults.
 */
bool crystalhd_hw_rx_idle(struct crystalhd_hw *hw);
/* Process callers must hold fetch_sem before calling the locked variant. */
BC_STATUS crystalhd_hw_stop_capture_locked(struct crystalhd_hw *hw, bool unmap);
/* Process-context ownership retirement only: caller has stopped and drained
 * DMA, synchronized/disabled IRQs, and excluded all submissions and dequeues.
 * Caller retains hw/adp lifetime and does not hold fetch_sem. All RX packets
 * detach before callbacks, which run without capture locks but may still be
 * inside a device/session barrier. Callbacks must not reenter or wait on that
 * barrier. Rings/queues remain allocated; no hardware/IRQ callback runs here.
 */
void crystalhd_hw_retire_rx_quiesced(struct crystalhd_hw *hw);
bool crystalhd_hw_ack_fault_interrupt(struct crystalhd_hw *hw);
void crystalhd_hw_dma_fatal_stop(struct crystalhd_hw *hw);
void crystalhd_hw_publish_fault(struct crystalhd_hw *hw);
BC_STATUS crystalhd_flea_cleanup_begin(struct crystalhd_hw *hw, bool *held);
void crystalhd_flea_cleanup_end(struct crystalhd_hw *hw, bool held);
BC_STATUS crystalhd_flea_raw_enter(struct crystalhd_hw *hw, bool write,
				 bool *owned);
void crystalhd_flea_raw_leave(struct crystalhd_hw *hw, bool owned);
BC_STATUS crystalhd_hw_suspend(struct crystalhd_hw *hw);
BC_STATUS crystalhd_hw_resume(struct crystalhd_hw *hw);
void crystalhd_hw_stats(struct crystalhd_hw *hw, struct crystalhd_hw_stats *stats);

#define GET_Y0_ERR_MSK (MISC1_Y_RX_ERROR_STATUS_RX_L0_OVERRUN_ERROR_MASK |		\
						MISC1_Y_RX_ERROR_STATUS_RX_L0_UNDERRUN_ERROR_MASK |		\
						MISC1_Y_RX_ERROR_STATUS_RX_L0_DESC_TX_ABORT_ERRORS_MASK |	\
						MISC1_Y_RX_ERROR_STATUS_RX_L0_FIFO_FULL_ERRORS_MASK)

#define GET_UV0_ERR_MSK (MISC1_UV_RX_ERROR_STATUS_RX_L0_OVERRUN_ERROR_MASK |		\
						MISC1_UV_RX_ERROR_STATUS_RX_L0_UNDERRUN_ERROR_MASK |		\
						MISC1_UV_RX_ERROR_STATUS_RX_L0_DESC_TX_ABORT_ERRORS_MASK |	\
						MISC1_UV_RX_ERROR_STATUS_RX_L0_FIFO_FULL_ERRORS_MASK)

#define GET_Y1_ERR_MSK (MISC1_Y_RX_ERROR_STATUS_RX_L1_OVERRUN_ERROR_MASK |		\
						MISC1_Y_RX_ERROR_STATUS_RX_L1_UNDERRUN_ERROR_MASK |		\
						MISC1_Y_RX_ERROR_STATUS_RX_L1_DESC_TX_ABORT_ERRORS_MASK |	\
						MISC1_Y_RX_ERROR_STATUS_RX_L1_FIFO_FULL_ERRORS_MASK)

#define GET_UV1_ERR_MSK	(MISC1_UV_RX_ERROR_STATUS_RX_L1_OVERRUN_ERROR_MASK |		\
						MISC1_UV_RX_ERROR_STATUS_RX_L1_UNDERRUN_ERROR_MASK |		\
						MISC1_UV_RX_ERROR_STATUS_RX_L1_DESC_TX_ABORT_ERRORS_MASK |	\
						MISC1_UV_RX_ERROR_STATUS_RX_L1_FIFO_FULL_ERRORS_MASK)

#endif
