/**
 * @file prototype.h
 * @author askn (K.Sato) multix.jp
 * @brief UPDI4AVR-USB is a program writer for the AVR series, which are UPDI/TPI
 *        type devices that connect via USB 2.0 Full-Speed. It also has VCP-UART
 *        transfer function. It only works when installed on the AVR-DU series.
 *        Recognized by standard drivers for Windows/macos/Linux and AVRDUDE>=7.2.
 * @version 1.35.50+
 * @date 2026-08-18
 * @copyright Copyright (c) 2026 askn37 at github.com
 * @link Product Potal : https://askn37.github.io/
 *         MIT License : https://askn37.github.io/LICENSE.html
 */

#pragma once
#ifndef F_CPU
  #define F_CPU 20000000L
#endif
#undef CONSOLE_BAUD
#define CONSOLE_BAUD 500000L
#include <avr/io.h>
#include <stddef.h>
#include <setjmp.h>
#include <api/memspace.h>
#include "configuration.h"

/*** MacroAPI completion ***/

#define pinLogicPull(PIN) openDrainWriteMacro(PIN, LOW)
#define pinLogicOpen(PIN) openDrainWriteMacro(PIN, HIGH)

#ifndef pinBitmask    /* Compliant with SDK@0.4.6+ */
  #define pinBitmask(PIN) (1 << (PIN & 7))
#endif

#ifdef PORTA_EVGENCTRLA
  #ifndef EVSYS_CHANNEL_PORTX_EVGEN0
    #define EVSYS_CHANNEL_PORTX_EVGEN0(PIN) (((PIN & 0xE0) >> 4) | 0x40)
  #endif
  #ifndef EVSYS_CHANNEL_PORTX_EVGEN1
    #define EVSYS_CHANNEL_PORTX_EVGEN1(PIN) (((PIN & 0xE0) >> 4) | 0x41)
  #endif
#endif

/*** LED Timer configuration ***/
#define TM_VCPBL ((F_CPU / 1024) / 16 - 1)
#define HVC_CLK  2000000L

/*** Debug UART macro symbol ***/
#undef Serial
#define DFLUSH()
#define D0PRINTF(FMT, ...)
#define D1PRINTF(FMT, ...)
#define D2PRINTF(FMT, ...)
#define D3PRINTF(FMT, ...)
#define D0PRINTHEX(P, ...)
#define D1PRINTHEX(P, ...)
#define D2PRINTHEX(P, ...)
#define D3PRINTHEX(P, ...)
#if defined(DEBUG)
  #include <peripheral.h> /* from Micro_API : import Serial (Debug) */
  #define Serial Serial1C /* PIN_PD6:TxD, PIN_PD7:RxD */
  #undef  DFLUSH
  #define DFLUSH() Serial.flush()
  #undef  DPRINTF
  #define DPRINTF(FMT, ...) Serial.printf(F(FMT), ##__VA_ARGS__)
  #undef  DPRINTHEX
  #define DPRINTHEX(P, ...) Serial.printHex((P), ##__VA_ARGS__).ln()
  #if (DEBUG >= 1)
    #undef D1PRINTF
    #define D1PRINTF DPRINTF
    #undef  D1PRINTHEX
    #define D1PRINTHEX DPRINTHEX
  #endif
  #if (DEBUG >= 2)
    #undef  D2PRINTF
    #define D2PRINTF DPRINTF
    #undef  D2PRINTHEX
    #define D2PRINTHEX DPRINTHEX
  #endif
  #if (DEBUG >= 3)
    #undef  D3PRINTF
    #define D3PRINTF DPRINTF
    #undef  D3PRINTHEX
    #define D3PRINTHEX DPRINTHEX
  #endif
#endif

#define PACKED __attribute__((__packed__))
#define USED   __attribute__((__used__))
#define WEAK   __attribute__((__weak__))
#define RODATA __attribute__((__progmem__))
#define NOINIT __attribute__((section(".noinit")))

#define USB_EP_SIZE_gc(x)  ((x <= 8 ) ? USB_BUFSIZE_DEFAULT_BUF8_gc :\
                            (x <= 16) ? USB_BUFSIZE_DEFAULT_BUF16_gc:\
                            (x <= 32) ? USB_BUFSIZE_DEFAULT_BUF32_gc:\
                                        USB_BUFSIZE_DEFAULT_BUF64_gc)
#define USB_EP_ID_SWAP(x) __builtin_avr_swap(x)
#define USB_EP(EPFIFO) (*(USB_EP_t *)(((uint16_t)&EP_TABLE.EP) + (EPFIFO)))
#define USB_EP_STATUS_CLR(EPFIFO) _SFR_MEM8(&USB0_STATUS0_OUTCLR + ((EPFIFO) >> 2))
#define USB_EP_STATUS_SET(EPFIFO) _SFR_MEM8(&USB0_STATUS0_OUTSET + ((EPFIFO) >> 2))
#define USB_EP_CTRL_CLR(EPFIFO) _SFR_MEM8(&USB0_STATUS0_OUTCLR + ((EPFIFO) >> 2))
#define USB_EP_CTRL_SET(EPFIFO) _SFR_MEM8(&USB0_STATUS0_OUTSET + ((EPFIFO) >> 2))

#define USB_ENDPOINTS_MAX 4

/* For Windows, powers of 2 from 1 to 32 are recommended. */
#define USB_CCI_INTERVAL 16

/* VCP-TxD buffering delay time. */
#define VCP_BULK_DELAY 32

/* The maximum value for these is 255. */
#define VCP_TXD_BUFFSIZE 64
#define VCP_RXD_BUFFSIZE 64
#define VCP_INT_BUFFSIZE 16

#define DAP_BUFFSIZE 64
#define DAP_COUNT 9
#define EDBG_BUFFSIZE (DAP_BUFFSIZE - 4)

/* The delay time for notifying the SerialState. */
/* This must be greater than USB_CCI_INTERVAL. */
/* VCP_BULK_DELAY cancels each other out. */
#define SERIALSTATE_DELAY 8

/* In the internal representation of an endpoint number, */
/* the high and low nibbles are reversed from the representation on the USB device. */
#define USB_EP_REQ  (0x00)
#define USB_EP_RES  (0x08)
#define USB_EP_DPI  (0x18)  /* #0 DAP IN  */
#define USB_EP_DPO  (0x20)  /* #0 DAP OUT */
#define USB_EP_CCI  (0x28)  /* #1 CCI Communications-Control IN */
#define USB_EP_CDO  (0x30)  /* #2 CDO Communications-Data OUT */
#define USB_EP_CDI  (0x38)  /* #2 CDI Communications-Data IN */

#define EP_REQ  USB_EP(USB_EP_REQ)
#define EP_RES  USB_EP(USB_EP_RES)
#define EP_DPI  USB_EP(USB_EP_DPI)
#define EP_DPO  USB_EP(USB_EP_DPO)
#define EP_CCI  USB_EP(USB_EP_CCI)
#define EP_CDI  USB_EP(USB_EP_CDI)
#define EP_CDO  USB_EP(USB_EP_CDO)

/* The last received data and state of UPDI are stored in the GP Register. */
#define RXSTAT GPR_GPR0
#define RXDATA GPR_GPR1

#define GPCONF GPR_GPR2
  #define GPCONF_USB_gm   (0x1F)
  #define GPCONF_SW0_gm   (0xC0)
  #define GPCONF_USB_bp   0         /* USB interface is active */
  #define GPCONF_USB_bm   (1 << 0)
  #define GPCONF_VCP_bp   1         /* VCP enabled */
  #define GPCONF_VCP_bm   (1 << 1)
  #define GPCONF_DBL_bp   2         /* VCP-RxD double buffer selection */
  #define GPCONF_DBL_bm   (1 << 2)
  #define GPCONF_BRK_bp   3         /* VCP-TxD BREAK transmission */
  #define GPCONF_BRK_bm   (1 << 3)
  #define GPCONF_OPN_bp   4         /* VCP-RxD open */
  #define GPCONF_OPN_bm   (1 << 4)
  #define GPCONF_HLD_bp   6         /* SW0 holding */
  #define GPCONF_HLD_bm   (1 << 6)
  #define GPCONF_FAL_bp   7         /* SW0 push event */
  #define GPCONF_FAL_bm   (1 << 7)

#define PGCONF GPR_GPR3
  #define PGCONF_PGIA_bp  0         /* PGM Interface Active */
  #define PGCONF_PGIA_bm  (1 << 0)
  #define PGCONF_PROG_bp  1         /* Programmable (memory access unlocked) */
  #define PGCONF_PROG_bm  (1 << 1)
  #define PGCONF_ERSE_bp  2         /* Chip erase completed */
  #define PGCONF_ERSE_bm  (1 << 2)
  #define PGCONF_XDIR_bp  3         /* PDI_DATA direction */
  #define PGCONF_XDIR_bm  (1 << 3)
  #define PGCONF_HVEN_bp  4         /* HV control in TPI */
  #define PGCONF_HVEN_bm  (1 << 4)
  #define PGCONF_PGIF_bp  7         /* PGM Interface Failed */
  #define PGCONF_PGIF_bm  (1 << 7)

/*
 * Global struct
 */

typedef struct {
  uint32_t dwDTERate;
  uint8_t  bCharFormat;       /* 0,2 */
  uint8_t  bParityType;       /* 0,1,2 */
  uint8_t  bDataBits;         /* 5,6,7,8,16(9) */
} PACKED LineEncoding_t;

typedef struct {
  union {
    uint8_t bValue;
    struct {
      bool  bStateDTR : 1;    /* DTR -> DSR or CD */
      bool  bStateRTS : 1;    /* RTS -> CTS       */
    };
  };
} PACKED LineState_t;

typedef struct {              /* DTE <-> DCE      */
  union {
    uint8_t bValue;
    struct {
      bool bRxCarrier  : 1;   /* DCD <- CD        */
      bool bTxCarrier  : 1;   /* DSR <- DTR       */
      bool bBreak      : 1;   /* not used         */
      bool bRingSignal : 1;   /*  RI <- RI        */
      bool bFraming    : 1;   /* Frame Error   */
      bool bParity     : 1;   /* Parity Error  */
      bool bOverRun    : 1;   /* Overrun Error */
      bool reserve     : 1;
    };
  };
  uint8_t  reserved;
} PACKED SerialState_t;

typedef struct {
  union {
    uint8_t rawData[540];
    struct {
      uint8_t  token;             /* offset 0 */
      uint8_t  reserve1;
      uint16_t sequence;
      uint8_t  scope;
      uint8_t  cmd;
      union {
        uint8_t data[534];
        struct {  /* SCOPE=GEN,CMD=1,2:CMD3_GET,SET_PARAMETER */
          uint8_t  reserve2;
          uint8_t  section;
          uint8_t  index;
          uint8_t  length;
          union {
            uint16_t wValue;
            uint8_t  setData[255]; /* SET_PARAMETER */
          };
        };
        struct {  /* SCOPE=UPDI,CMD=21,23:CMD3_READ,WRITE_MEMORY */
          uint8_t  reserve3;
          uint8_t  bMType;
          uint32_t dwAddr;
          uint32_t dwLength;
          uint8_t  reserve4;
          uint8_t  memData[513];  /* WRITE_MEMORY */
        };
        struct {  /* CMD3_ERASE_MEMORY */
          uint8_t  reserve5;
          uint8_t  bEType;
          uint32_t dwPageAddr;
        };
        union {   /* SCOPE=TPI */
          struct {  /* XPRG_SET_PARAM */
            uint8_t  bType;
            uint8_t  bValue;
          };
          struct {  /* XPRG_CMD_READ_MEM */
            uint8_t  bMType;
            uint32_t dwAddr;
            uint16_t wLength;
          } read;
          struct {  /* XPRG_CMD_WRITE_MEM */
            uint8_t  bMType;
            uint8_t  bPmode;
            uint32_t dwAddr;
            uint16_t wLength;
            uint8_t  memData[64 + 8]; /* ATTiny40=64, Other=16 */
          } write;
        } tpi;
        union {   /* SCOPE=ISP */
          uint32_t dwValue;
          uint16_t wValue;
        } isp;
      };
    } out;
    struct {
      uint8_t  reserve6;          /* offset -1 */
      uint8_t  token;             /* offset 0  */
      uint16_t sequence;
      uint8_t  scope;
      union {
        struct {
          union {
            uint16_t res;
            struct {
              uint8_t cmd;
              uint8_t res;
            } tpi;
          };
          union {
            uint8_t  data[513];   /* READ_MEMORY */
            uint8_t  bStatus;
            uint16_t wValue;
            uint32_t dwValue;
          };
        };  /* other ISP */
        struct {
          uint8_t cmd;
          uint8_t res;
          uint8_t data[533];
        } isp;
        struct {
          uint8_t cmd;
          union {
            uint8_t data[534];
            uint16_t wValue;
          };
        } stk500v2;
      };
    } in;
  };
} PACKED JTAG_Packet_t;

typedef struct {
  union {
    uint16_t  wRequestType;
    struct {
      uint8_t bmRequestType;
      uint8_t bRequest;
    };
  };
  uint16_t wValue;
  uint16_t wIndex;
  uint16_t wLength;
} PACKED Setup_Packet_t;

typedef struct {
  Setup_Packet_t req_data;
  union {
    uint8_t res_data[VCP_TXD_BUFFSIZE + VCP_TXD_BUFFSIZE + VCP_RXD_BUFFSIZE + DAP_BUFFSIZE+ VCP_INT_BUFFSIZE];
    LineEncoding_t res_encoding;
    struct {
      union {
        uint8_t cci_data[VCP_INT_BUFFSIZE];
        struct {
          Setup_Packet_t cci_header;
          uint16_t cci_wValue;
        };
      };
      uint8_t dap_data[DAP_BUFFSIZE];     /* DAP IN/OUT */
      uint8_t cdo_data[VCP_RXD_BUFFSIZE];
      uint8_t cdi_data[VCP_TXD_BUFFSIZE + VCP_TXD_BUFFSIZE];  /* Double buffer */
    };
  };
} PACKED EP_DATA_t;

typedef struct {
  register8_t   FIFO[USB_ENDPOINTS_MAX * 2];  /* FIFO Index Table */
  USB_EP_PAIR_t EP[USB_ENDPOINTS_MAX];        /* USB Device Controller EP */
  _WORDREGISTER(FRAMENUM);                    /* FRAMENUM count */
} PACKED EP_TABLE_t;

/* Mega device descriptor */
typedef struct {
  uint16_t flash_page_size;     // in bytes
  uint32_t flash_size;          // in bytes
  uint32_t dummy1;              // always 0
  uint32_t boot_address;        // maximal (BOOTSZ = 3) bootloader address, in 16-bit words
  uint16_t sram_offset;         // pointing behind IO registers
  uint16_t eeprom_size;
  uint8_t  eeprom_page_size;
  uint8_t  ocd_revision;        // see XML; basically: all other megaAVR devices:  3
  uint8_t  always_one;          // always = 1
  uint8_t  allow_full_page_bitstream; // old AVRs, see XML
  uint16_t dummy2;              // always 0
  uint8_t  idr_address;         // IDR, aka. OCDR
  uint8_t  eearh_address;       // EEPROM access
  uint8_t  eearl_address;
  uint8_t  eecr_address;
  uint8_t  eedr_address;
  uint8_t  spmcr_address;
  uint8_t  osccal_address;
} PACKED Mega_Device_Desc_t;

/* Xmega device descriptor */
typedef struct {
  uint32_t nvm_app_offset;      // NVM offset for application flash
  uint32_t nvm_boot_offset;     // NVM offset for boot flash
  uint32_t nvm_eeprom_offset;   // NVM offset for EEPROM
  uint32_t nvm_fuse_offset;     // NVM offset for fuses
  uint32_t nvm_lock_offset;     // NVM offset for lock bits
  uint32_t nvm_user_sig_offset; // NVM offset for user signature row
  uint32_t nvm_prod_sig_offset; // NVM offset for production sign. row
  uint32_t nvm_data_offset;     // NVM offset for data memory (SRAM + IO)
  uint32_t app_size;            // size of application flash
  uint16_t boot_size;           // size of boot flash
  uint16_t flash_page_size;     // flash page size
  uint16_t eeprom_size;         // size of EEPROM
  uint8_t  eeprom_page_size;    // EEPROM page size
  uint16_t nvm_base_addr;       // IO space base address of NVM controller
  uint16_t mcu_base_addr;       // IO space base address of MCU control
} PACKED Xmega_Device_Desc_t;

/* UPDI device descriptor */
typedef struct {
  uint16_t prog_base;
  uint8_t  flash_page_size;
  uint8_t  eeprom_page_size;
  uint16_t nvm_base_addr;
  uint16_t ocd_base_addr;
  // Configuration below, except for "Extended memory support", is only used by kits with
  // embedded debuggers (XPlained, Curiosity, ...).
  uint16_t default_min_div1_voltage;  // Default minimum voltage for 32M => 4.5V -> 4500
  uint16_t default_min_div2_voltage;  // Default minimum voltage for 16M => 2.7V -> 2700
  uint16_t default_min_div4_voltage;  // Default minimum voltage for 8M  => 2.2V -> 2200
  uint16_t default_min_div8_voltage;  // Default minimum voltage for 4M  => 1.5V -> 1500
  uint16_t pdi_pad_fmax;              // 750
  uint32_t flash_bytes;               // Flash size in bytes
  uint16_t eeprom_bytes;              // EEPROM size in bytes
  uint16_t user_sig_bytes;            // UserSignture size in bytes
  uint8_t  fuses_bytes;               // Fuses size in bytes
  uint8_t  syscfg_offset;             // Offset of SYSCFG0 within FUSE space
  uint8_t  syscfg_write_mask_and;     // AND mask to apply to SYSCFG0 when writing
  uint8_t  syscfg_write_mask_or;      // OR mask to apply to SYSCFG0 when writing
  uint8_t  syscfg_erase_mask_and;     // AND mask to apply to SYSCFG0 after erase
  uint8_t  syscfg_erase_mask_or;      // OR mask to apply to SYSCFG0 after erase
  uint16_t eeprom_base;               // Base address for EEPROM memory
  uint16_t user_sig_base;             // Base address for UserSignature memory
  uint16_t signature_base;            // Base address for Signature memory
  uint16_t fuses_base;                // Base address for Fuses memory
  uint16_t lockbits_base;             // Base address for Lockbits memory
  uint16_t device_id;                 // Two last bytes of the device ID
  // Extended memory support. Needed for flash >= 64kb
  uint8_t  prog_base_msb;             // Extends prog_base, used in 24-bit mode
  uint8_t  flash_page_size_msb;       // Extends flash_page_size, used in 24-bit mode
  uint8_t  address_mode;              // 0x00 = 16-bit mode, 0x01 = 24-bit mode
  uint8_t  hvupdi_variant;            // Indicates the target UPDI HV implementation
} PACKED UPDI_Device_Desc_t;

typedef struct {
  union {
    Mega_Device_Desc_t  Mega;
    Xmega_Device_Desc_t Xmega;
    UPDI_Device_Desc_t  UPDI;
  };
} PACKED Device_Desc_t;

typedef struct {
  size_t (*prog_init)(void);
  size_t (*read_memory)(void);
  size_t (*erase_memory)(void);
  size_t (*write_memory)(void);
} PACKED Command_Table_t;

/*
 * Global workspace
 */

extern "C" {
  namespace /* NAMELESS */ {

    /* SYSTEM */
    extern jmp_buf TIMEOUT_CONTEXT;
    extern uint8_t _led_mode;

    /* USB */
    extern EP_TABLE_t EP_TABLE;
    extern EP_DATA_t EP_MEM;
    extern Device_Desc_t Device_Descriptor;

    /* Vertual Communication Port */
    #if defined(CONFIG_VCP_9BIT_SUPPORT)
    extern void (*usart_receiver)(void);
    extern void (*usart_transmitter)(void);
    #endif
    extern LineEncoding_t _set_line_encoding;
    extern LineState_t _set_line_state;

    /* JTAG packet payload */
    extern JTAG_Packet_t packet;
    extern size_t  _packet_offset;
    extern size_t  _packet_length;
    extern uint8_t _packet_fragment;
    extern uint8_t _packet_endfrag;

    /* JTAG parameter */
    extern uint32_t _before_page; /* before flash page section */
    extern uint16_t _vtarget;     /* LSB = 1V / 1000 */
    extern uint16_t _xclk;        /* LSB = 1KHz */
    extern uint16_t _xclk_bak;    /* LSB = 1KHz */
    extern uint8_t _jtag_vpow;    /* 1:VPOW_ON */
    extern uint8_t _jtag_hvctrl;  /* 1:ENABLE */
    extern uint8_t _jtag_unlock;  /* 1:ENABLE */
    extern uint8_t _jtag_arch;    /* 5:ARCH */
    extern uint8_t _jtag_sess;    /* ?:SESSION */
    extern uint8_t _jtag_conn;    /* 8:CONN_UPDI */

    /* UPDI parameter */
    extern Command_Table_t Command_Table;
    extern uint8_t _sib[32];

    /* TPI parameter */
    extern uint8_t _tpi_cmd_addr;
    extern uint8_t _tpi_csr_addr;
    extern uint8_t _tpi_chunks;

  } /* NAMELESS */;
};

namespace ISP {
  size_t jtag_scope_isp (void);
};

namespace JTAG {
  bool dap_command_check (void);
  void jtag_scope_branch (void);
};

namespace NVM::V0 { bool setup (void); };
namespace NVM::V1 { bool setup (void); };
namespace NVM::V2 { bool setup (void); };
namespace NVM::V3 { bool setup (void); };
namespace NVM::V4 { bool setup (void); };
namespace NVM::V5 { bool setup (void); };
namespace NVM::V6 { bool setup (void); };

namespace PDI {
  bool send_bytes (const uint8_t* _data, size_t _len);
  size_t connect (void);
  size_t disconnect (void);
  size_t erase_memory (void);
  size_t read_memory (void);
  size_t write_memory (void);
  size_t jtag_scope_xmega (void);
}

namespace SYS {
  void setup (void);
  void LED_HeartBeat (void);
  void LED_Flash (void);
  void LED_Blink (void);
  void LED_Fast (void);
  void extclk_enable (void);
  void extclk_disable (void);
  void check_firmwaremode (void);
  void power_reset (bool _off = true, bool _on = true);
  void reset_enter (void);
  void reset_leave (void);
  void clear_falling (void);
  void reboot (void);
  bool is_boundary_flash_page (uint32_t _dwAddr);
  void setup_adc (void);
  uint16_t get_vdd (void);
#ifdef PIN_PGM_VSENSE
  void setup_adc_ext (void);
  uint16_t get_vdd_ext (void);
#endif
  void hvc_enable (void);
  void hvc_leave (void);
  void delay_55us (void);
  void delay_100us (void);
  void delay_800us (void);
  void delay_2500us (void);
  void delay_20ms (void);
  void delay_40ms (void);
  void delay_125ms (void);
};

namespace Timeout {
  void start (uint16_t _ms);
  void stop (void) __attribute__((used, naked, noinline));
  void extend (uint16_t _ms);
  void delay_rtc_millis (uint16_t _ms);
  size_t command (size_t (*func_p)(void), size_t (*fail_p)(void) = nullptr, uint16_t _ms = 800);
};

namespace TPI {
  void idle_clock (const size_t clock);
  size_t connect (void);
  size_t disconnect (void);
  size_t erase_memory (void);
  size_t read_memory (void);
  size_t write_memory (void);
  size_t jtag_scope_tpi (void);
};

namespace UPDI {
  bool send_break (void);
  bool recv (void);
  bool recv_byte (uint32_t _dwAddr);
  bool recv_bytes (uint8_t* _data, size_t _len);
  bool send (const uint8_t _data);
  bool send_byte (uint32_t _dwAddr, uint8_t _data);
  bool send_bytes (const uint8_t* _data, size_t _len);
  bool is_ack (void);
  bool recv_bytes_block (uint32_t _dwAddr, size_t _wLength);
  bool recv_words_block (uint32_t _dwAddr, size_t _wLength);
  bool send_bytes_block (uint32_t _dwAddr, size_t _wLength);
  bool send_words_block (uint32_t _dwAddr, size_t _wLength);
  bool send_bytes_data (uint32_t _dwAddr, uint8_t* _data, size_t _wLength);
  bool send_bytes_block_slow (uint32_t _dwAddr, size_t _wLength);
  bool nvm_ctrl (uint8_t _nvmcmd);
  bool chip_erase (void);
  bool write_userrow (void);
  size_t read_dummy (void);
  size_t connect (void);
  size_t disconnect (void);
  size_t enter_progmode (void);
  size_t jtag_scope_updi (void);
};

namespace USART {
  void setup (void);
  uint16_t calk_baud_khz (uint16_t _khz);
  void drain (size_t _delay = 1024);
  void disable_vcp (void);
  void change_vcp (void);
  void change_updi (void);
  void change_tpi (void);
  void change_pdi (void);
  void set_line_encoding (LineEncoding_t* _buff);
  void set_line_state (uint8_t _line_state);
  LineEncoding_t& get_line_encoding (void);
  LineState_t get_line_state (void);
};

namespace USB {
  uint8_t* get_descriptor_ptr (void);
  bool is_ep_setup (void);
  bool is_not_dap (void);
  void usb_detach (void);
  void ep_dpi_pending (void);
  void ep_cdo_pending (void);
  void complete_dap_out (void);
  void cci_break_count (void);
  void cci_interrupt (void);
  void read_drop (void);
  void vcp_receiver (void);
  void vcp_receiver_9bit (void);
  void vcp_transceiver (void);
  void vcp_transceiver_9bit (void);
  void setup_device (bool _force = false);
  void handling_bus_events (void);
  void handling_control_transactions (void);
};

// end of header
