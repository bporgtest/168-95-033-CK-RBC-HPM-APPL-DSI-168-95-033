/*  11/14/05
|========================================================
|  RCP_CFG.H   -   Configuration Parameter Defines
|========================================================
*/


// *** Global Values ***
// Values defined here are owned by CFG.C module and
// are "extern" to other modules.
//
#ifdef  CFG_C
  #define   _EXTRN_          // inside CFG.C
#else
  #define   _EXTRN_  extern
// all other modules
#endif
#if !defined(_BYTE_DEF_)
  typedef unsigned char BYTE;
  typedef unsigned int WORD;
  typedef unsigned long;
  #define _BYTE_DEF_
#endif

#if !defined(LOWBYTE)
  #define LOWBYTE(word)   ((BYTE)( (word)&0xFF) )
  #define HIGHBYTE(word)  (LOWBYTE( (word)>>8 ) )
  #define DIM(x)          (sizeof(x) / sizeof(x[0]))
#endif

//  config[] array holds parameter values which are
//  accessed by various program routines at run time.
//  They are initialized to the values stored in FLASH and
//  can be updated using enter_config() routines.
//
#define  CONFIG_SIZE    64         /* smallest FLASH sector is 512 bytes, be don't need that much */
_EXTRN_  int xdata config[CONFIG_SIZE];
// Define locations of CONFIG[] array
#define   CFG_DB_RATE              0
#define   CFG_DB_TERM_TYPE         1
#define   CFG_DB_PRT               2     /* debug printout enable flags */
   #define   PRT_TICKLER_01             0x01   /* 0x01 = Enable Tickler prints */
   #define   PRT_02                     0x02   /* 0x02 = spare */
   #define   PRT_04                     0x04   /* 0x04 = spare */
   #define   PRT_08                     0x08   /* 0x08 = spare */
   #define   PRT_10                     0x10   /* 0x10 = spare */
   #define   PRT_20                     0x20   /* 0x20 = spare */
   #define   PRT_40                     0x40   /* 0x40 = spare */
   #define   PRT_80                     0x80   /* 0x80 = spare */
#define   CFG_ADC0_OFFS            3
#define   CFG_ADC0_SCALER          4
#define   CFG_DEMO_MODE            5   // 0=Norm, 1=Demo Mode

#define   CFG_TX_TIM               6
#define   CFG_RX_TIMOUT            7
#define   CFG_MOTEN_THRES          8
#define   CFG_MOTEN_DB             9
#define   CFG_MOTEN_FLT           10
#define   CFG_BEEP_TIM            11
#define   CFG_KEY_DB              12

#define   CFG_TEMP_FILT           13   /* Temperature ADC filter (2^N) */
#define   CFG_TEMP_OFFS           14   /* Temperature sensor offset (DegC) */

#define   CFG_LP__FREQUENCY       15   /* Dimming Frequency for all LED drivers */
#define   CFG_LPA_DUTY_CYCLE_0    16   /* Dimming Duty Cycle0 of DriverA's LEDs */
#define   CFG_LPA_DUTY_CYCLE_1    17   /* Dimming Duty Cycle1 of DriverA's LEDs */
#define   CFG_LPB_DUTY_CYCLE_0    18   /* Dimming Duty Cycle0 of DriverB's LEDs */
#define   CFG_LPB_DUTY_CYCLE_1    19   /* Dimming Duty Cycle1 of DriverB's LEDs */

#define   CFG_LED_DIM_WHITE_MDE   20   /* Dimming selector for white mode LEDs */
#define   CFG_LED_DIM_AMBER_MDE   21   /* Dimming selector for amber mode LEDs */
#define   CFG_LED_DIM_WHITE_MTN   22   /* Dimming selector for white motion LEDs */
#define   CFG_LED_DIM_GREEN_MTN   23   /* Dimming selector for green motion LEDs */
#define   CFG_LED_DIM_BLUE_MTN    24   /* Dimming selector for blue motion LEDs */
#define   CFG_LED_DIM_AMBER_MTN   25   /* Dimming selector for Amber motion LEDs */

#define   CFG_KEY_LAMP_ENB        26   /* 1=Enable button LEDS */
#define   CFG_LOGO_ENB            27   /* 1=Enable LOGO LED */
#define   CFG_AX4_LEG_ENB         28   /* 1=Enable Axis 4 Legend LEDS */
#define   CFG_LED_DIM_AMBER_TOP   29   /* Dimming selectgor for Amber TOP led */
#define   CFG_LED_DIM_GREEN_TOP   30   /* Dimming selectgor for GREEN TOP led */

#define   CFG_LED_DIM_MDE_BTN     31   /* Dimming selectgor for Mode Buttons */
#define   CFG_LED_DIM_MTN_BTN     32   /* Dimming selectgor for Motion Buttons */
#define   CFG_LED_DIM_GREEN_MDE   33   /* Dimming selector for green mode LEDs */

#define   CFG_TABLE_DEBUG         34

/* rest are spare till end */
#define   CFG_VERS                62   /* CFG Default Version # */
#define   CFG_SERNO               63   /* Unit Serial Number */


typedef  struct {
    char   desc[50];    /* prompt string */
    BYTE   cfg_addr;    /* config[] addr  */
    int    min_data;    /* low limit */
    int    max_data;    /* high limit */
    BYTE   disp_format; /* 0=unsigned decimal (%6u) */
                        /* 1=signed decimal (% 6d) */
                        /* 2=hex byte (%02X) */
                        /* 3=hex word (%04X) */
    BYTE   action;      /* update action code */
} CFG_DEF;


//
//  Define an array in CODE space, starting at loc. 0x3C00.
//  This is the last available FLASH 512 byte block available,
//  which is used here for nv data.
//
//  Note: Last usable CODE memory is 0x39FF.
//
//  It can then be read as a simple array:
//     val = cfg_dat_rd[i];
//  or written
//     cfg_dat_wr[i] = val;
//
//  Note special bits in PSCTL reg must be enabled for
//  access to be allowed.  When enabled, reads
//  are from CODE memory.  When enabled writes are to
//  XDATA memory.
//
//  Note: Page from 0x3C00-3DFF is reserved for the Security LOCK byte
//        and connot be used for normal data or code storage.
//
//  Values can be READ from this sector
#define  cfg_dat_rd ((int code *) 0x3A00)
//  Values can be WRITTEN to this sector (PSWE=1) (one byte at a time!)
#define  cfg_dat_wr ((BYTE xdata *) 0x3A00)



/*
|-----------------------------------------------------
|  Each config parameter has these values:
|
|  typedef  struct {
|      char   desc[50];       prompt string
|      BYTE   size;           # of bytes:  1 or 2
|      BYTE   ee_addr;        EEPROM addr
|      int    min_data;       low limit
|      int    max_data;       high limit
|      BYTE   disp_format;    0=unsigned decimal (%6u)
|                             1=signed decimal (% 6d)
|                             2=hex byte (%02X)
|                             3=hex word (%04X)
|      BYTE   action;         update action code
|  } CFG_DEF;
|
|-----------------------------------------------------
*/

_EXTRN_ CFG_DEF code cfg[]
    #ifdef CFG_C
    = {

#if EXTRA_CODE_SPACE
   "Debug Print Enable Flags................(bits)",
   CFG_DB_PRT,                /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   2,                         /* disp format: hex byte */
   0,                         /* update action: none */
#endif

   "DEMO Mode.....................(0=norm, 1=Demo)",
   CFG_DEMO_MODE,             /* config addr */
   0,                         /* min data */
   1,                         /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

   "Demo Table Lamps w/ keys(=0) or config(=1..15)",
   CFG_TABLE_DEBUG,           /* config addr */
   0,                         /* min data */
   15,                        /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

   "Button Lamp Enable...............(0=OFF, 1=ON)",
   CFG_KEY_LAMP_ENB,          /* config addr */
   0,                         /* min data */
   1,                         /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

   "Dimming Selector:White Motion Key Lamps(0,1,2)",
   CFG_LED_DIM_MTN_BTN,       /* config addr */
   0,                         /* min data */
   2,                         /* max data */
   0,                         /* disp format: unsigned  */
   3,                         /* update action: none */

   "Dimming Selector: Green Spd/Prset Lamps(0,1,2)",
   CFG_LED_DIM_AMBER_MDE,     /* CFG_LED_DIM_GREEN_MDE, config addr */
   0,                         /* min data */
   2,                         /* max data */
   0,                         /* disp format: unsigned  */
   3,                         /* update action: none */

   "Dimming Selector: White Preset Lamps...(0,1,2)",
   CFG_LED_DIM_WHITE_MDE,     /* config addr */
   0,                         /* min data */
   2,                         /* max data */
   0,                         /* disp format: unsigned  */
   3,                         /* update action: none */

   "Dimming Selector: Green Motion Lamps...(0,1,2)",
   CFG_LED_DIM_GREEN_MTN,     /* config addr */
   0,                         /* min data */
   2,                         /* max data */
   0,                         /* disp format: unsigned  */
   3,                         /* update action: none */

   "Dimming Selector: Blue Motion Lamps....(0,1,2)",
   CFG_LED_DIM_BLUE_MTN,      /* config addr */
   0,                         /* min data */
   2,                         /* max data */
   0,                         /* disp format: unsigned  */
   3,                         /* update action: none */

   "Dimming Selector: Amber Top/Table lamps(0,1,2)",
   CFG_LED_DIM_AMBER_TOP,     /* config addr */
   0,                         /* min data */
   2,                         /* max data */
   0,                         /* disp format: unsigned  */
   3,                         /* update action: none */

   "Dimming Selector: Green Top/Table lamps(0,1,2)",
   CFG_LED_DIM_GREEN_TOP,     /* config addr */
   0,                         /* min data */
   2,                         /* max data */
   0,                         /* disp format: unsigned  */
   3,                         /* update action: none */

#if 0
|  "Dimming Selector for Amber Mode Lamps..(0,1,2)",
|  CFG_LED_DIM_AMBER_MDE,     /* config addr */
|  0,                         /* min data */
|  2,                         /* max data */
|  0,                         /* disp format: unsigned  */
|  3,                         /* update action: none */
|
|  "Dimming Selector for Amber Motion Lamps(0,1,2)",
|  CFG_LED_DIM_AMBER_MTN,     /* config addr */
|  0,                         /* min data */
|  2,                         /* max data */
|  0,                         /* disp format: unsigned  */
|  3,                         /* update action: none */
|
#endif

 //"LP3943 #A's PWM 1 where duty_cycle=PWM/256..()",
   "All LP3943's PWM1 where duty_cycle=PWM/256..()",
   CFG_LPA_DUTY_CYCLE_0,      /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   0,                         /* disp format: unsigned  */
   1,                         /* update action: none */

 //"LP3943 #A's PWM 2 where duty_cycle=PWM/256..()",
   "All LP3943's PWM2 where duty_cycle=PWM/256..()",
   CFG_LPA_DUTY_CYCLE_1,      /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   0,                         /* disp format: unsigned  */
   1,                         /* update action: none */

   "LP3943's PSC0 & PSC1 for freq=160/(PSC+1)...()",
   CFG_LP__FREQUENCY,         /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   0,                         /* disp format: unsigned  */
   2,                         /* update action: none */

#if EXTRA_CODE_SPACE

   "LP3943 #B's PWM 1 where duty_cycle=PWM/256..()",
   CFG_LPB_DUTY_CYCLE_0,      /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   0,                         /* disp format: unsigned  */
   1,                         /* update action: none */

   "LP3943 #B's PWM 2 where duty_cycle=PWM/256..()",
   CFG_LPB_DUTY_CYCLE_1,      /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   0,                         /* disp format: unsigned  */
   1,                         /* update action: none */

   "Transmit Packet Period...............(x10msec)",
   CFG_TX_TIM,                /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

   "Receive Packet Timeout Period........(x10msec)",
   CFG_RX_TIMOUT,             /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

   "Key Debounce Period..................(x10msec)",
   CFG_KEY_DB,                /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

#endif

   "Moten ADC Threshold......................(adc)",
   CFG_MOTEN_THRES,           /* config addr */
   0,                         /* min data */
   4095,                      /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

   "Moten ADC Deadband.......................(adc)",
   CFG_MOTEN_DB,              /* config addr */
   0,                         /* min data */
   4095,                      /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

   "Moten ADC Filter Coef....................(2^n)",
   CFG_MOTEN_FLT,             /* config addr */
   0,                         /* min data */
   4,                         /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

#if EXTRA_CODE_SPACE
   "Board Temperature ADC Filter.............(2^N)",
   CFG_TEMP_FILT,             /* config addr */
   0,                         /* min data */
   4,                         /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "Board Temperature ADC Offset ...........(degC)",
   CFG_TEMP_FILT,             /* config addr */
   -5,                        /* min data */
   5,                         /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */
#endif

   "Debug Terminal Type..........(0=TV920, 1=VT52)",
   CFG_DB_TERM_TYPE,          /* config addr */
   0,                         /* min data */
   1,                         /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */


    }
    #endif
    ;


/* total number of config parameters */
_EXTRN_ const BYTE code NUM_CFG_DEF
   #ifdef CFG_C
   = sizeof(cfg)/
     sizeof(cfg[0])
   #endif
   ;


/*
|   Array of default values for CONFIG[]
|
|   This values are to be loaded into the config[] array once
|   when system is first initialized.
|
|   Unused locations are 0xFFFF to avoid extra FLASH writes.
*/
_EXTRN_ const int code cfg_def[CONFIG_SIZE]
    #ifdef CFG_C
     = {
/*  CFG_DB_RATE          0  */     50,     /* debug screen refresh rate */
/*  CFG_DB_TERM_TYPE     1  */      1,     /* 0=VT920 (XTALK), 1=ANSI debug terminal */
/*  CFG_DB_PRT           2  */      0,     /* debug printout enable flags */
/*  CFG_ADC0_OFFS        3  */      0,     /* ADC0.0 Offset val = (adc * N) / 4096*/
/*  CFG_ADC0_SCALER      4  */    289,     /* ADC0.0 Scaler */
/*  CFG_DEMO_MODE        5  */      0,     /* 1=Run Demo Mode (no packet comm) */
/*  CFG_TX_TIM           6  */      5,     /* How often to send TX packets (x10msec) */
/*  CFG_RX_TIMOUT        7  */    200,     /* RX timeout to idle mode (x10msec) */
/*  CFG_MOTEN_THRES      8  */    200,     /* Moten ADC Threshold (adc) (approx 10.0V) */
/*  CFG_MOTEN_DB         9  */     50,     /* Moten ADC deadband (adc) */
/*  CFG_MOTEN_FLT       10  */      2,     /* Moten ADC filter coeffiecient (2^N) */
/*  CFG_BEEP_TIM        11  */      3,     /* Beep ON time (x10msec) */
/*  CFG_KEY_DB          12  */      2,     /* Key Debounce Time (x10msec) */

/*  CFG_TEMP_FILT       13  */      4,     /* Temperature ADC filter (2^N) */
/*  CFG_TEMP_OFFS       14  */      0,     /* Temperature sensor offset (DegC) */

/*  CFG_LP__FREQUENCY    15 */      0,     /* Dimming Freq0 160Hz [=160/(cfg+1)] of DrvA & DrvB */
/*  CFG_LPA_DUTY_CYCLE_0 16 */     64,     /* Dimming DCyc0 25% [=cfg/256] of DrvA's LEDs */
/*  CFG_LPA_DUTY_CYCLE_1 17 */     16,     /* Dimming DCyc1  6% [=cfg/256] of DrvA's LEDs */
/*  CFG_LPB_DUTY_CYCLE_0 18 */     64,     /* Dimming DCyc0 25% [=cfg/256] of DrvB's LEDs */
/*  CFG_LPB_DUTY_CYCLE_1 19 */     16,     /* Dimming DCyc1  6% [=cfg/256] of DrvB's LEDs */

/*  CFG_LED_DIM_WHITE_MDE 20  */    1,     /* Dimming selector for white preset LEDs */
/*  CFG_LED_DIM_AMBER_MDE 21  */    0,     /* Dimming selector for green preset/speed LEDS (formerly amber mode LEDs)*/
/*  CFG_LED_DIM_WHITE_MTN 22  */    2,     /* Dimming selector for white motion LEDs */
/*  CFG_LED_DIM_GREEN_MTN 23  */    0,     /* Dimming selector for green motion LEDs */
/*  CFG_LED_DIM_BLUE_MTN  24  */    1,     /* Dimming selector for blue motion LEDs */

/*  CFG_LED_DIM_AMBER_MTN 25  */    1,     /* Dimming selector for Amber motion LEDs */
/*  CFG_KEY_LAMP_ENB      26  */    1,     /* 1=Enable button LEDS */
/*  CFG_LOGO_ENB          27  */    1,     /* 1=Enable LOGO LED */
/*  CFG_AX4_LEG_ENB       28  */    0,     /* 1=Enable Axis 4 Legend LEDS */

/*  CFG_LED_DIM_AMBER_TOP  29  */   1,     /* Dimming selectgor for Amber TOP/TABLE led */
/*  CFG_LED_DIM_GREEN_TOP  30  */   1,     /* Dimming selectgor for GREEN TOP/TABLE led */

/*  CFG_LED_DIM_MDE_BTN    31  */   1,     /* Dimming selectgor for Mode Buttons */
/*  CFG_LED_DIM_MTN_BTN    32  */   1,     /* Dimming selectgor for Motion Buttons */

/*  CFG_LED_DIM_GREEN_MDE  33  */   0,     /* Dimming selector for green mode LEDs */

/*  CFG_TABLE_DEBUG        34  */   0,     /* Debugging Table Interface */

/*                           35   */ 0xFFFF,
/*                           36   */ 0xFFFF,
/*                           37   */ 0xFFFF,
/*                           38   */ 0xFFFF,
/*                           39   */ 0xFFFF,

/*                           40   */ 0xFFFF,
/*                           41   */ 0xFFFF,
/*                           42   */ 0xFFFF,
/*                           43   */ 0xFFFF,
/*                           44   */ 0xFFFF,
/*                           45   */ 0xFFFF,
/*                           46   */ 0xFFFF,
/*                           47   */ 0xFFFF,
/*                           48   */ 0xFFFF,
/*                           49   */ 0xFFFF,

/*                           50   */ 0xFFFF,
/*                           51   */ 0xFFFF,
/*                           52   */ 0xFFFF,
/*                           53   */ 0xFFFF,
/*                           54   */ 0xFFFF,
/*                           55   */ 0xFFFF,
/*                           56   */ 0xFFFF,
/*                           57   */ 0xFFFF,
/*                           58   */ 0xFFFF,
/*                           59   */ 0xFFFF,

/*                           60   */ 0xFFFF,
/*                           61   */ 0xFFFF,
/* CFG_VERS                  62   */      1, /* CFG Default Version # */
/* CFG_SERNO                 63   */      0  /* Unit Serial Number */

}
#endif
;

// *** function prototypes ***
void cfg_enter(void);
void cfg_util(void);
void cfg_save(void);
void cfg_init(void);
void cfg_load_def(void);


#undef  _EXTRN_

/* end RCP_CFG.H */


