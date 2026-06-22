/*
|==========================================================================
|   RCP.H   -   defines for RCP.C
|==========================================================================
*/

/*  Version numbers follow form of:  x.yy
 |      x = major version:  0..9
 |      y = minor version: 00..99
 */
#define Version_Name   "RCP Accuray Orion Hand Control II"
#define Version_Major  0x04
#define Version_Minor  0x07   /* Ver 4.07 */
#define Version_Year     7    /* base year 2007 */
#define Version_Month    11    /* November */
#define Version_Day      02

#define USING_C8051F310     1
#define EXTRA_CODE_SPACE    0

#define NEW_PENDANT         1

#define EXPT   0

// BYTE type definition
#ifndef _BYTE_DEF_
#define _BYTE_DEF_
typedef unsigned char BYTE;
#endif   /* _BYTE_DEF_ */

#ifndef _WORD_DEF_              // Compiler Specific, written for Little Endian
#define _WORD_DEF_
typedef unsigned int WORD;
#endif   /* _WORD_DEF_ */

/*** Useful MACROS ***/
#if !defined(min)
  #define MAX(a,b) (((a) > (b)) ? (a) : (b))
  #define MIN(a,b) (((a) < (b)) ? (a) : (b))
  #define RANGE_LMT(a, l, h) (((a) > (h)) ? (h) : (((a) < (l)) ? (l) : (a)))
  /* note: this macro allows clean BYTE to WORD conversions (without hassles with sign extension */
  #define BTOW(msb, lsb)((((msb)&0xFF)<<8) | ((lsb)&0xFF))
#endif

#if !defined(LOWBYTE)
  #define LOWBYTE(word)   ((BYTE)( (word)&0xFF) )
  #define HIGHBYTE(word)  (LOWBYTE( (word)>>8 ) )
  #define DIM(x)          (sizeof(x) / sizeof(x[0]))
#endif



#ifdef RCP_C
  #define  _EXTRN_            // inside UART.C module
        BYTE  bdata         cFlag                  _at_ 0x20;  //Flag Bits
        BYTE  bdata         table_state            _at_ 0x21;  //Flag Bits
    sbit    cFlg7           = cFlag^7;
    sbit    cFlg6           = cFlag^6;
    sbit    cFlg5           = cFlag^5;
    sbit    cFlg4           = cFlag^4;
    sbit    cFlg3           = cFlag^3;
    sbit    cFlg2           = cFlag^2;
    sbit    cFlg1           = cFlag^1;
    sbit    cFlg0           = cFlag^0;

    sbit    PINCH_SENSOR    = table_state^4;   // 0x10
    sbit    TABLE_FLAT      = table_state^3;   // 0x08
    sbit    TABLE_SEAT      = table_state^2;   // 0x04
    sbit    TABLE_LOCKED    = table_state^1;   // 0x02
    sbit    TABLE_FOOT_REST = table_state^0;   // 0x01
#else
  #define  _EXTRN_  extern    // all other modules
extern BYTE  bdata         cFlag;                              //Flag Bits
extern BYTE  bdata         table_state;                        //Flag Bits
extern bit  cFlg7;
extern bit  cFlg6;
extern bit  cFlg5;
extern bit  cFlg4;
extern bit  cFlg3;
extern bit  cFlg2;
extern bit  cFlg1;
extern bit  cFlg0;

extern bit  PINCH_SENSOR;
extern bit  TABLE_FLAT;
extern bit  TABLE_SEAT;
extern bit  TABLE_LOCKED;
extern bit  TABLE_FOOT_REST;
#endif

/*  Global Values */



_EXTRN_   bit   ea_flg;           // holds copy of EA flag bit
_EXTRN_   WORD  timer;           /* inc every 10msec */
_EXTRN_   volatile bit  timer_flag;   /* set every 10msec */
_EXTRN_   bit  flash_flag;   /* when to toggle flashing LEDs */

_EXTRN_ bit   sw_rst_flg;       // 1=execute Software reset
_EXTRN_ bit   led_tog_flag;     // 1=LEDs turn ON, 0=LEDs turn off
_EXTRN_ bit   comm_active_mode; // 1=Comm Active with remote host, 0=Idle (debug messages OK)
_EXTRN_ bit   moten;            // 1=Motion Enable pressed, 0=released
_EXTRN_ bit   db_show_flag;     // 1=continous debug printouts
_EXTRN_ bit   tx_pkt_flag;      // 1=time to send TX packet
_EXTRN_ bit   moten_flag;       // 1=time to update MOTEN (every 50msec)
_EXTRN_ bit   send_sw_vers;     // 1=Hub has requested SW Version to be sent

_EXTRN_ BYTE  new_dimming_level;  // 1=implement new dimming level for any group of LEDs
_EXTRN_ BYTE  volatile xdata rx_timer;   // timeout if no packets rx's
_EXTRN_ BYTE  volatile xdata tx_timer;   // when to send packets


_EXTRN_ BYTE xdata  hub_type;   // 0x00=OLD_HUB (id=9011),  0x40=NEW_HUB (id=9021)
  #define  OLD_HUB      0
  #define  NEW_HUB      0x10
_EXTRN_ bit   ax1_moten;        // 1 = positive motion in axis #1 is enabled
_EXTRN_ bit   ax2_moten;        // 1 = positive motion in axis #2 is enabled
_EXTRN_ bit   ax3_moten;        // 1 = positive motion in axis #3 is enabled
_EXTRN_ bit   ax1_moten_neg;    // 1 = negative motion in axis #1 is enabled
_EXTRN_ bit   ax2_moten_neg;    // 1 = negative motion in axis #2 is enabled
_EXTRN_ bit   ax3_moten_neg;    // 1 = negative motion in axis #3 is enabled


_EXTRN_ BYTE  xdata speed_mode;       // 0=low, 1=NOM, 2=HI
  #define  SP_NONE      0
  #define  SP_LOW       1
  #define  SP_NOM       2
  #define  SP_HI        3

_EXTRN_ BYTE  xdata jog_mode;         // 0=BASE, 1=JOINT, 2=ISO
  #define  JOG_NONE     0
  #define  JOG_BASE     1
  #define  JOG_JOINT    2
  #define  JOG_ISO      3

_EXTRN_ BYTE  rot_motion_type;        // 0=TRANSLATION, 1=ROTATION
  #define  TRANSLATION  0
  #define  ROTATION     1

_EXTRN_ BYTE /*xdata*/ move_led_st;      // 0=OFF, 1=YEL, 2=GRN, 3=Flash YEL, 4=Flash GRN
_EXTRN_ BYTE /*xdata*/ comm_led_st;      // 0=OFF, 1=YEL, 2=GRN, 3=Flash YEL, 4=Flash GRN
_EXTRN_ BYTE /*xdata*/ trt_led_st;      // 0=OFF, 1=WHT, 2=GRN, 3=Flash WHT, 4=Flash GRN
_EXTRN_ BYTE /*xdata*/ hzld_led_st;      // 0=OFF, 1=WHT, 2=GRN, 3=Flash WHT, 4=Flash GRN
_EXTRN_ BYTE /*xdata*/ stld_led_st;      // 0=OFF, 1=WHT, 2=GRN, 3=Flash WHT, 4=Flash GRN
_EXTRN_ BYTE /*xdata*/ ct_led_st;      // 0=OFF, 1=WHT, 2=GRN, 3=Flash WHT, 4=Flash GRN
  #define   LED_OFF        0
  #define   LED_YEL        1
  #define   LED_WHITE      1
  #define   LED_GRN        2
  #define   LED_YEL_FLASH  3
  #define   LED_WHT_FLASH  3
  #define   LED_GRN_FLASH  4

_EXTRN_ BYTE /*xdata*/ preset_state;        // Status of selected preset motion
  #define  PR_SEL_HZ_LOAD   0x00
  #define  PR_SEL_TREAT     0x01
  #define  PR_SEL_CT        0x02
  #define  PR_SEL_ST_LOAD   0x03
  #define  PR_SEL_FLASHING  0x04

_EXTRN_ BYTE /*xdata*/ preset_enable;        // Status of preset enables & motion active
  #define  PR_SEL_ENB_MASK  0x03
  #define  PR_SEL_ENB_04hex 0x04
  #define  PR_SEL_MOVING    0x10
//#define  PR_SEL_MOVING    0x04

_EXTRN_ BYTE /*xdata*/ preset_enable_all;    // Flag for all presets enabled

_EXTRN_ BYTE /*xdata*/ motion_type_change_timeout;


_EXTRN_ BYTE xdata sw_1;  /* debounced switches #1 */
  #define   SW1_MODE_KEY      0x04  /* P1.2 MOD  - MODE */
  #define   SW1_SPEED_KEY     0x08  /* P1.3 SPD  - SPEED */
  #define   SW1_HOME_KEY      0x10  /* P1.4 HOM  - HOME */
  #define   SW1_ST_LD_KEY     0x10  /* P1.1 SEATED_LD motion preset key */
  #define   SW1_TREAT_KEY     0x20  /* P1.5 TREAT motion preset key */
  #define   SW1_CT_KEY        0x40  /* P1.6 CT motion preset key */
  #define   SW1_HZ_LD_KEY     0x80  /* P1.7 HORIZONTAL_LD motion preset key */
_EXTRN_ BYTE xdata sw_2;  /* debounced switches #2 */
  #define   SW2_AX3L_KEY      0x01  /* P2.0 AX3L - AX3L */
  #define   SW2_AX3R_KEY      0x02  /* P2.1 AX3R - AX3R */
  #define   SW2_AX2L_KEY      0x04  /* P2.2 AX2L - AX2L */
  #define   SW2_AX2R_KEY      0x08  /* P2.3 AX2R - AX2R */
  #define   SW2_AX1L_KEY      0x10  /* P2.4 AX1L - AX1L */
  #define   SW2_AX1R_KEY      0x20  /* P2.5 AX1R - AX1R */
  #define   SW2_AX0L_KEY      0x40  /* P2.6 AX0L - AX0L */
  #define   SW2_AX0R_KEY      0x80  /* P2.7 AX0R - AX0R */
_EXTRN_ BYTE xdata sw_3;  /* debounced switches #3 */
  #define   SW3_ESTOP_KEY     0x10  /* P3.4 ESTOP - ESTOP */

_EXTRN_ WORD xdata mon_24;     // 24V monitor (x0.1v)
_EXTRN_ BYTE xdata btemp_degc; // board temperature (Deg C)

_EXTRN_ WORD xdata moten_adc_acc;   // MOTEN ADC filter accumlator
_EXTRN_ WORD xdata moten_adc;       // MOTEN filtered ADC

_EXTRN_ WORD  xdata temp_accum;      /* Board Temperature ADC filter accumulator */
_EXTRN_ WORD  xdata temp_adc;        /* filtered board temp (ADC)  */

_EXTRN_   bit   adc0_fault;      /* 1=ADC0 timeout fault occurred */

_EXTRN_       BYTE xdata old_jog_mode, old_speed_mode;


/*
 | LP3943 Register Map
 |  LPA drives first bank of LEDS
 |  LPB drives 2nd bank of LEDS
 |
 | current state of mode lamps
 |  (00=OFF, 01=ON, 10=DIM0_RATE, 11=DIM1_RATE)
 */
// LPA - chip addr #0
//      REG_LPA_INP1 0x00   // Input Reg 1 (not used)
//      REG_LPA_INP2 0x01   // Input Reg 2 (not used)
#define REG_LPA_PSC0 0x02   // Freq Prescaler 0
#define REG_LPA_PWM0 0x03   // PWM Reg 0
#define REG_LPA_PSC1 0x04   // Freq Prescaler 1
#define REG_LPA_PWM1 0x05   // PWM Reg 1
#define REG_LPA0     0x06   // LED0-3 Selector
#define REG_LPA1     0x07   // LED4-7 Selector
#define REG_LPA2     0x08   // LED8-11 Selector
#define REG_LPA3     0x09   // LED12-15 Selector
// LPB - chip addr #1
//      REG_LPB_INP1 0x10   // Input Reg 1 (not used)
//      REG_LPB_INP2 0x11   // Input Reg 2 (not used)
#define REG_LPB_PSC0 0x12   // Freq Prescaler 0
#define REG_LPB_PWM0 0x13   // PWM Reg 0
#define REG_LPB_PSC1 0x14   // Freq Prescaler 1
#define REG_LPB_PWM1 0x15   // PWM Reg 1
#define REG_LPB0     0x16   // LED0-3 Selector
#define REG_LPB1     0x17   // LED4-7 Selector
#define REG_LPB2     0x18   // LED8-11 Selector
#define REG_LPB3     0x19   // LED12-15 Selector
// LPC - chip addr #2
//      REG_LPC_INP1 0x20   // Input Reg 1 (not used)
//      REG_LPC_INP2 0x21   // Input Reg 2 (not used)
#define REG_LPC_PSC0 0x22   // Freq Prescaler 0
#define REG_LPC_PWM0 0x23   // PWM Reg 0
#define REG_LPC_PSC1 0x24   // Freq Prescaler 1
#define REG_LPC_PWM1 0x25   // PWM Reg 1
#define REG_LPC0     0x26   // LED0-3 Selector
#define REG_LPC1     0x27   // LED4-7 Selector
#define REG_LPC2     0x28   // LED8-11 Selector
#define REG_LPC3     0x29   // LED12-15 Selector

#define DIM00_LP     0x02
#define DIM01_LP     0x08
#define DIM02_LP     0x20
#define DIM03_LP     0x80
#define DIM10_LP     0x03
#define DIM11_LP     0x0C
#define DIM12_LP     0x30
#define DIM13_LP     0xC0

#if NEW_PENDANT

_EXTRN_ BYTE /*xdata*/      mode_leds_XXXX;
_EXTRN_ BYTE /*xdata*/      cfg_led_dim_green_top;
_EXTRN_ BYTE /*xdata*/      cfg_led_dim_amber_top;
_EXTRN_ BYTE /*xdata*/      cfg_led_dim_green_mde;
_EXTRN_ BYTE /*xdata*/      cfg_led_dim_white_mde;
_EXTRN_ BYTE /*xdata*/      cfg_led_dim_blue_mtn;
_EXTRN_ BYTE /*xdata*/      cfg_led_dim_green_mtn;
_EXTRN_ BYTE /*xdata*/      cfg_led_dim_mtn_btn;
_EXTRN_ BYTE /*xdata*/      cfg_debug_table_leds;

#define LEDS_LPA0    0x00
_EXTRN_ BYTE /*xdata*/      mode_leds_LPA0;
#define TABLEG_LPA0  0x00   //LedOn=0x01   LED0:  TABLE indicator Green
#define FOOTG_LPA0   0x04   //LedOn=0x04   LED1:  FOOT indicator Green
#define ALERTY_LPA0  0x08   //LedOn=0x10   LED2:  ALERT indicator Yellow
#define SEATG_LPA0   0x0C   //LedOn=0x40   LED3:  SEAT indicator Green
#define TABLEG_MASK  0x03
#define FOOTG_MASK   0x0C
#define ALERTY_MASK  0x30
#define SEATG_MASK   0xC0

#define LEDS_LPA1    0x10
_EXTRN_ BYTE /*xdata*/      mode_leds_LPA1;
#define SEATY_LPA1   0x00   //LedOn=0x01   LED4:  SEAT indicator Yellow
#define TABLEY_LPA1  0x04   //LedOn=0x04   LED5:  TABLE indicator Yellow
#define TOPY_LPA1    0x08   //LedOn=0x10   LED6:  STAT Yellow
#define SPD0G_K_LPA1 0x0C   //LedOn=0x40   LED7:  SPD0_AND_KEY_BASE Green & White
#define SEATY_MASK   0x03
#define TABLEY_MASK  0x0C
#define TOPY_MASK    0x30
#define SPD0G_K_MASK 0xC0

#define LEDS_LPA2    0x20
_EXTRN_ BYTE /*xdata*/      mode_leds_LPA2;
#define TOPG_LPA2    0x00   //LedOn=0x01   LED8:  STAT Green
#define SPD1G_LPA2   0x04   //LedOn=0x04   LED9:  SPD1 Green
#define SPD2G_LPA2   0x08   //LedOn=0x10   LED10: SPD2 Green
#define HZLDG_LPA2   0x0C   //LedOn=0x40   LED11: HZLD indicator Green
#define TOPG_MASK    0x03
#define SPD1G_MASK   0x0C
#define SPD2G_MASK   0x30
#define HZLDG_MASK   0xC0

#define LEDS_LPA3    0x30
_EXTRN_ BYTE /*xdata*/      mode_leds_LPA3;
#define HZLDW_LPA3   0x00   //LedOn=0x01   LED12: HZLD indicator White
#define STLDW_LPA3   0x04   //LedOn=0x04   LED13: STLD indicator White
#define STLDG_LPA3   0x08   //LedOn=0x10   LED14: STLD indicator Green
#define K_STLDW_LPA3 0x0C   //LedOn=0x40   LED15: STANDARD_LOAD Key backlight White
#define HZLDW_MASK   0x03
#define STLDW_MASK   0x0C
#define STLDG_MASK   0x30
#define K_STLDW_MASK 0xC0

#define LEDS_LPB0    0x40
_EXTRN_ BYTE /*xdata*/      mode_leds_LPB0;
#define K_ROTB_LPB0  0x00   //LedOn=0x01   LED0:  ROT_SELECT Key Lamp Blue
#define K_AX1RW_LPB0 0x04   //LedOn=0x04   LED1:  AXIS-1 RIGHT Key backlight White
#define ROTPnB_LPB0  0x08   //LedOn=0x10   LED2:  ROTP-ve arrow light Blue
#define TRLZpG_LPB0  0x0C   //LedOn=0x40   LED3:  TRLZ+ve arrow light Green
#define K_ROTB_MASK  0x03
#define K_AX1RW_MASK 0x0C
#define ROTPnB_MASK  0x30
#define TRLZpG_MASK  0xC0

#define LEDS_LPB1    0x50
_EXTRN_ BYTE /*xdata*/      mode_leds_LPB1;
#define K_AX2RW_LPB1 0x00   //LedOn=0x01   LED4:  AXIS-2 RIGHT Key backlight White
#define TRLYnG_LPB1  0x04   //LedOn=0x04   LED5:  TRLY-ve arrow light Green
#define ROTRpB_LPB1  0x08   //LedOn=0x10   LED6:  ROTR+ve arrow light Blue
#define TRLXpG_LPB1  0x0C   //LedOn=0x40   LED7:  TRLX+ve arrow light Green
#define K_AX2RW_MASK 0x03
#define TRLYnG_MASK  0x0C
#define ROTRpB_MASK  0x30
#define TRLXpG_MASK  0xC0

#define LEDS_LPB2    0x60
_EXTRN_ BYTE /*xdata*/      mode_leds_LPB2;
#define TRTG_LPB2    0x00   //LedOn=0x01   LED8:  TRT indicator Green
#define TRTW_LPB2    0x04   //LedOn=0x04   LED9:  TRT indicator White
#define K_AX3RW_LPB2 0x08   //LedOn=0x10   LED10: AXIS-3 RIGHT Key backlight White
#define TRLXnG_LPB2  0x0C   //LedOn=0x40   LED11: TRLX-ve arrow light Green
#define TRTG_MASK    0x03
#define TRTW_MASK    0x0C
#define K_AX3RW_MASK 0x30
#define TRLXnG_MASK  0xC0

#define LEDS_LPB3    0x70
_EXTRN_ BYTE /*xdata*/      mode_leds_LPB3;
#define CTW_LPB3     0x00   //LedOn=0x01   LED12:  CT indicator White
#define CTG_LPB3     0x04   //LedOn=0x04   LED13:  CT indicator Green
#define K_CTW_LPB3   0x08   //LedOn=0x10   LED14:  STANDARD_LOAD Key backlight White
#define ROTWnB_LPB3  0x0C   //LedOn=0x40   LED15:  ROTW-ve arrow light Blue
#define CTW_MASK     0x03
#define CTG_MASK     0x0C
#define K_CTW_MASK   0x30
#define ROTWnB_MASK  0xC0

#define LEDS_LPC0    0x80
_EXTRN_ BYTE /*xdata*/      mode_leds_LPC0;
#define ROTWpB_LPC0  0x04   //LedOn=0x04   LED1:  ROTW+ve arrow light Blue
#define PAT3B_LPC0   0x08   //LedOn=0x10   LED2:  PATIENT (ABOVE) LEGEND Blue
#define PAT3G_LPC0   0x0C   //LedOn=0x40   LED3:  PATIENT (ABOVE) LEGEND Green
#define ROTWpB_MASK  0x0C
#define PAT3B_MASK   0x30
#define PAT3G_MASK   0xC0

#define LEDS_LPC1    0x90
_EXTRN_ BYTE /*xdata*/      mode_leds_LPC1;
#define K_AX3LW_LPC1 0x00   //LedOn=0x01   LED4:  AXIS-3 LEFT Key backlight White
#define TRLZnG_LPC1  0x04   //LedOn=0x04   LED5:  TRLZ-ve arrow light Green
#define ROTPpB_LPC1  0x08   //LedOn=0x10   LED6:  ROTP+ve arrow light Blue
#define TRLYpG_LPC1  0x0C   //LedOn=0x40   LED7:  TRLY+ve arrow light Green
#define K_AX3LW_MASK 0x03
#define TRLZnG_MASK  0x0C
#define ROTPpB_MASK  0x30
#define TRLYpG_MASK  0xC0

#define LEDS_LPC2    0xA0
_EXTRN_ BYTE /*xdata*/      mode_leds_LPC2;
#define ROTRnB_LPC2  0x00   //LedOn=0x01   LED8:  ROTR-ve arrow light Blue
#define K_AX2LW_LPC2 0x04   //LedOn=0x04   LED9:  AXIS-2 LEFT Key backlight White
#define PAT2B_LPC2   0x08   //LedOn=0x10   LED10: PATIENT (HEAD) LEGEND Blue
#define PAT2G_LPC2   0x0C   //LedOn=0x40   LED11: PATIENT (HEAD) LEGEND Green
#define ROTRnB_MASK  0x03
#define K_AX2LW_MASK 0x0C
#define PAT2B_MASK   0x30
#define PAT2G_MASK   0xC0

#define LEDS_LPC3    0xB0
_EXTRN_ BYTE /*xdata*/      mode_leds_LPC3;
#define PAT1B_LPC3   0x00   //LedOn=0x01   LED12: PATIENT (SIDE) LEGEND Blue
#define PAT1G_LPC3   0x04   //LedOn=0x04   LED13: PATIENT (SIDE) LEGEND Green
#define K_AX1LW_LPC3 0x08   //LedOn=0x10   LED14: AXIS-1 LEFT Key backlight White
#define K_TRAG_LPC3  0x0C   //LedOn=0x40   LED15: TRA_SELECT Key Lamp Green
#define PAT1B_MASK   0x03
#define PAT1G_MASK   0x0C
#define K_AX1LW_MASK 0x30
#define K_TRAG_MASK  0xC0

#else

_EXTRN_ BYTE xdata          mode_leds_LPA0;
#define SPD3W_LPA0   0x01     //LED0: Speed 3 (Nom) White (backlight)
#define SPD3Y_LPA0   0x04     //LED1: Speed 3 (Nom) Yellow (selected)
#define SPD2W_LPA0   0x10     //LED2: Speed 2 (Low) White (backlight)
#define SPD2Y_LPA0   0x40     //LED3: Speed 2 (Low) Yellow (selected)
#define SPD3W_MASK   0x03
#define SPD3Y_MASK   0x0C
#define SPD2W_MASK   0x30
#define SPD2Y_MASK   0xC0
_EXTRN_ BYTE xdata          mode_leds_LPA1;
#define SPD1W_LPA1   0x01    //LED4: Speed 1 (Hi) White (backlight)
#define SPD1Y_LPA1   0x04    //LED5: Speed 1 (Hi) Yellow (selected)
#define SPD0W_LPA1   0x10    //LED6: Speed 0 (button) White (backlight)
#define SPD0Y_LPA1   0x40    //LED7: Speed 0 (button) Yellow (selected)
#define SPD1W_MASK   0x03
#define SPD1Y_MASK   0x0C
#define SPD0W_MASK   0x30
#define SPD0Y_MASK   0xC0
_EXTRN_ BYTE xdata          mode_leds_LPA2;
#define MOD0W_LPA2   0x01    //LED8: Mode 0 (button) White (backlight)
#define MOD0Y_LPA2   0x04    //LED9: Mode 0 (button) Yellow (selected)
#define MOD1W_LPA2   0x10    //LED10: Mode 1 (Iso) White (backlight)
#define MOD1Y_LPA2   0x40    //LED11: Mode 1 (Iso) Yellow (selected)
#define MOD0W_MASK   0x03
#define MOD0Y_MASK   0x0C
#define MOD1W_MASK   0x30
#define MOD1Y_MASK   0xC0
_EXTRN_ BYTE xdata          mode_leds_LPA3;
#define MOD2W_LPA3   0x01    //LED12: Mode 2 (Joint) White (backlight)
#define MOD2Y_LPA3   0x04    //LED13: Mode 2 (Joint) Yellow (selected)
#define MOD3W_LPA3   0x10    //LED14: Mode 3 (Base) White (backlight)
#define MOD3Y_LPA3   0x40    //LED15: Mode 3 (Base) Yellow (selected)
#define MOD2W_MASK   0x03
#define MOD2Y_MASK   0x0C
#define MOD3W_MASK   0x30
#define MOD3Y_MASK   0xC0

_EXTRN_ BYTE xdata          mode_leds_LPB0;
#define TOPG_LPB0    0x01    //LED0: Top Green
#define TRTW_LPB0    0x04    //LED1: Treat Button White (backlight)
#define TRTY_LPB0    0x10    //LED2: Treat Button Yellow (selected)
#define LGOB_LPB0    0x40    //LED3: Logo Blue (always ON)
#define TOPG_MASK    0x03
#define TRTW_MASK    0x0C
#define TRTY_MASK    0x30
#define LGOB_MASK    0xC0
_EXTRN_ BYTE xdata          mode_leds_LPB1;
#define ROTG_LPB1    0x01    //LED4: Rotate Button Green (selected)
#define ROTW_LPB1    0x04    //LED5: Rotate Button White (backlight)
#define B_RO_LPB1    0x10    //LED6: Translate Mode Legends (x12) Blue (selected)
#define B_TR_LPB1    0x40    //LED7: Rotate Mode Legends (x12) Green (selected)
#define ROTG_MASK    0x03
#define ROTW_MASK    0x0C
#define B_RO_MASK    0x30
#define B_TR_MASK    0xC0
_EXTRN_ BYTE xdata          mode_leds_LPB2;
#define K_TR_LPB2    0x01    //LED8: Axis Buttons (x6) Green (selected)
#define K_RO_LPB2    0x04    //LED9: Axis Buttons (x6) Blue (selected)
#define TRAW_LPB2    0x10    //LED10: Translate Button White (backlight)
#define TRAB_LPB2    0x40    //LED11: Translate Button Blue (selected)
#define K_TR_MASK    0x03
#define K_RO_MASK    0x0C
#define TRAW_MASK    0x30
#define TRAB_MASK    0xC0
_EXTRN_ BYTE xdata          mode_leds_LPB3;
#define K_LA_LPB3    0x01    //LED12: Axis4 Legend+Button Yel (selected)
#define HOMW_LPB3    0x04    //LED13: Home Button White (backlight)
#define HOMY_LPB3    0x10    //LED14: Home Button Yellow (selected)
#define TOPY_LPB3    0x40    //LED15: TOP Yellow
#define K_LA_MASK    0x03
#define HOMW_MASK    0x0C
#define HOMY_MASK    0x30
#define TOPY_MASK    0xC0
#endif

/*  Port Usage   */
sbit   SDA          = P0^0;   /* P0.0 I2C DATA */
sbit   SCL          = P0^1;   /* P0.1 I2C CLOCK */
sbit   P0_2         = P0^2;   /* P0.2 TP11 */
sbit   P0_3         = P0^3;   /* P0.3 TP12 */
sbit   TX0          = P0^4;   /* P0.4 UART0 TX RS232 output */
sbit   RX0          = P0^5;   /* P0.5 UART0 RX RS232 input */
sbit   K_TRAW_N     = P0^6;   /* P0.6 White LED driver for Translational Button */
sbit   K_ROTW_N     = P0^7;   /* P0.7 White LED driver for Rotational Button */

sbit   BLINK_LED_N  = P1^0;   /* P1.0 Blink LED (0=ON) */
sbit   DBG_LED_N    = P1^1;   /* P1.1 Debug LED (0=ON) */
sbit   P1_2         = P1^2;   /* P1.2 TP9 */
sbit   SPD_N        = P1^3;   /* P1.3 SPEED  button input */
sbit   SEAT_LD_N    = P1^4;   /* P1.4 SEATED_LOAD  button input */
sbit   TRT_N        = P1^5;   /* P1.5 TREAT  button input */
sbit   CT_N         = P1^6;   /* P1.6 CT button input */
sbit   HORZ_LD_N    = P1^7;   /* P1.7 HORIZONTAL_LOAD button input */

sbit   AX3L_N       = P2^0;   /* P2.0 AX3L button input */
sbit   AX3R_N       = P2^1;   /* P2.1 AX3R button input */
sbit   AX2L_N       = P2^2;   /* P2.2 AX2L button input */
sbit   AX2R_N       = P2^3;   /* P2.3 AX2R button input */
sbit   AX1L_N       = P2^4;   /* P2.4 AX1L button input */
sbit   AX1R_N       = P2^5;   /* P2.5 AX1R button input */
sbit   AX0L_N       = P2^6;   /* P2.6 AX0L button input */
sbit   AX0R_N       = P2^7;   /* P2.7 AX0R button input */

sbit   C2D_INTF     = P3^0;   /* P3.0 C2 interface data pin */
sbit   PGM_N        = P3^1;   /* P3.1 Programming Jumper Block (0=Enter Bootrom, 1=Run App) */
sbit   P3_2         = P3^2;   /* P3.2 TP7 */
sbit   MOT_EN       = P3^3;   /* P3.3 Motion Enable switch (analog input) */
sbit   EM_STOP      = P3^4;   /* P3.4 Emergency Stop switch (0=Closed-ok, 1=open-fault) */


/* Function prototypes */
void init(void);
void delay(int dly);
void delay_cyc(WORD dly);
WORD  adc0_convert(BYTE sel);
   #define   ADC0_P3_3    0x13
   #define   ADC0_P3_4    0x14
   #define   ADC0_TEMP    0x1E
void set_op_mode(BYTE pgmsw);
void show_vers(void);
void show_serno(void);
int adc2temp(WORD adc);
void show_debug_data(void);
void send_key_pkt(void);
void send_vers_pkt(void);
void do_rx_task(void);
void update_motion_LEDs(BYTE);
void manage_other_motion_leds(BYTE, BYTE);
void dimmer(void);
void LED_self_test(void);
void LED_all_off(void);
void shut_down(void);


/* routines in RCP_DBG.C */
void do_debug_menu(char c);
void do_sw_reset(void);
void do_debug_exit(void);
void do_touch_cal(void);
BYTE get_int(int *val);

/* routines in RCP_I2C.C */
void i2c_init(void);
BYTE i2c_pcf8574_wr(BYTE data_val);
BYTE i2c_lp3943_wr(BYTE reg_addr, BYTE data_val);

/* routines in RCP_UART.C */
char if_key(void);
void clear_screen(void);
void low_putc(char c);

#undef  _EXTRN_


/* end RCP.H */


