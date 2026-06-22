/*  7/12/2003
 |=========================================================================
 |
 |  OPC_I2C.C  -  I2C handler routines for Cygnal C8051F041
 |
 |  This module contains the routines that handle I2C interrupts.
 |
 |  Functions included in this module:
 |     I2C_INIT()  - initialization of I2C routines
 |     I2C_ISR()   - I2C interrupt handler
 |     EE_WRITE()  - write value to EEPROM
 |     EE_READ()  - block read values from EEPROM
 |
 |  Debug Functions:
 |     FILL_I2C_DEBUG_DATA_W_FF() - Clears I2C isr's debug data array
 |     DISPLAY_I2C_DEBUG_DATA()   - displays I2C debug data
 |
 |
 |  General Notes of Interest:
 |
 |    1) I2C routines are interrupt-driven only.
 |       I2C communication speed will be 96KHz.
 |            I2C Clk rate = SYSCLK / (2*(256-SMB0CR))
 |            I2C BusFree Timeout ~= 10 * ((256-SMB0CR)+1) / SYSCLK
 |            SCL-low time   = (256-SMB0CR)/SYSCLK
 |            SCL-High time ~= 625nsec + (258-SMB0CR)/SYSCLK
 |            If SMB0CR = 131, SYSCLK = 24000000 then
 |                I2C Clock Rate = 96.0KHz
 |                I2C Bus-Free Timeout = 52.5usec (must be > 50usec)
 |                SCL-low Time = 5.2usec
 |                SCL-high Time ~= 5.9usec
 |
 |    2) I2C_ISR() assumes that the C8051F041 is always the Master
 |       that initiates I2C communication with one or more slave
 |       devices (eg. EEPROM, i/o port expander).  The only I2C
 |       transfer modes in use are Master TX and Master RX.
 |       Since the uC always operates as the Master, the following
 |       features have not been activated:
 |          a) SCL Low Timeout  (if SCL=0 for >25msec during xfer,
 |                               this timeout happens and the uC
 |                               must reset I2C communication within
 |                               10msec after this timeout)
 |          b) SCL High Timeout (SDA=SCL=1 for >50usec, I2Cbus is free)
 |          c) Free-Bus Timeout (see SMB0CN.1 and SMB0CR sfr)
 |
 |    3) Special function registers for I2C configuration:
 |              SMB0CR = 0x83
 |              SMB0CN = 0x40
 |              EIE |= 0x02
 |
 |    4) The I2C addresses of a few slave devices are:
 |          a) 1010aaa Binary for 24LC64 (64K EEPROM)
 |            (1010000 Binary for UA Unit)
 |          b) 0111aaa Binary for PCF8574 (i/o port expander)
 |
 |    5) Before the transfer of data between the I2C device and
 |       the uC, address locations of data are specified by:
 |          a) I2C_ADDR_HIGH, I2C_ADDR_LOW for the I2C device,
 |          b) XRAM_PTR for the C8051F041
 |
 |    6) The following constants below must be defined in the
 |       application's header file.
 |              #define I2C_E0_BUS_ERR             0x01
 |              #define I2C_E1_MASTER_LOST         0x02
 |              #define I2C_E2_ACK_POLL_FAILURE    0x04
 |              #define I2C_E3_DEVICE_FAILURE      0x08
 |              #define I2C_E4_EE_WRITE_VERIFY_ERR 0x10
 |              #define I2C_E5_BUS_ERR             0x20
 |              #define I2C_E6_BUS_ERR             0x40
 |              #define I2C_E7_ISR_STATE_ERROR     0x80
 |
 |=========================================================================
 */
#include <stdio.h>
#include "REGF310.H"    /* C8051F310 Registers */
#include "RCP.H"        /* project defines */

#define I2C_HW_DEBUG            0

#define I2C_DEBUG               0     /*  1= include extra debug routines */
#define I2C_EEPROM_ENB          0     /*  1=include EEPROM routines */
#define I2C_PCF8574_ENB         0     /*  1=include PCF8574 routines */
#define I2C_LP3943_ENB          1     /*  1=include LP3943 routines */

/* I2C Constants */
#if I2C_LP3943_ENB
   #define LP3943_SLAVE_ADDR0          0xC0    // Addr[2-0]=000
   #define LP3943_SLAVE_ADDR1          0xC2    // Addr[2-0]=001
   #define LP3943_SLAVE_ADDR2          0xC4    // Addr[2-0]=010
#endif
#if I2C_PCF8574_ENB
   #define PCF8574_SLAVE_ADDR          0x40    // Plus A2..A0 pins
   #define PCF8574A_SLAVE_ADDR         0x70    // Alternate chip
#endif
#if I2C_EEPROM_ENB
   #define DEVICE_ADDRESS_24LC64       0xA0
   #define I2C_DATA_COUNT_FOR_EE_WORD  0x02 // Must be less than 32 (0x1F)
#endif
#define I2C_DEBUG_DATA_SIZE           40
#define I2C_DEBUG_DATA_WIDTH           8 // PTR,STAT,oldI2C,newI2C,ERR,DATA
#define I2C_MAXIMUM_DATA_COUNT      0x20


#define I2C_E0_BUS_ERR              0x01
#define I2C_E1_MASTER_LOST          0x02
#define I2C_E2_ACK_POLL_FAILURE     0x04
#define I2C_E3_DEVICE_FAILURE       0x08
#define I2C_E4_EE_WRITE_VERIFY_ERR  0x10
#define I2C_E5_BUS_ERR              0x20
#define I2C_E6_BUS_ERR              0x40
#define I2C_E7_ISR_STATE_ERROR      0x80


#if USING_C8051F310
#define I2C_ST_START            0xE0
#define I2C_ST_START_           0xE2
#define I2C_ST_ADDR_W_NACK_RX   0xC0
#define I2C_ST_ADDR_R_NACK_RX   0xC0
#define I2C_ST_DATADDR_W_ACK_RX 0xC2
#define I2C_ST_DATA_RX_ACK_REQ0 0x88
#define I2C_ST_DATA_RX_ACK_REQ1 0x8A
#else
#define I2C_ST_START            0x08
#define I2C_ST_START_REPEAT     0x10
#define I2C_ST_ADDR_W_NACK_RX   0x20
#define I2C_ST_ADDR_R_NACK_RX   0x48
#define I2C_ST_ADDR_W__ACK_RX   0x18
#define I2C_ST_DATA_W__ACK_RX   0x28
#endif

//**********************************************************
//      External Variables
//
#if I2C_DEBUG
extern xdata BYTE           str_BYTE_hex[];   // "XXh"
extern xdata BYTE           str_BYTE_bin[];  // "XXXX.XXXXb"
#endif

//**********************************************************
//      Local Variables
//
        BYTE   xdata  *XRAM_ptr;
        BYTE                        bdata     bit_I2C;
        sbit    I2C_ISR_STATE0              = bit_I2C^0;
        sbit    I2C_ISR_STATE1              = bit_I2C^1;
        sbit    I2C_ISR_ERROR_EVENT         = bit_I2C^2;
        sbit    I2C_ISR_DONE                = bit_I2C^3;
        sbit    I2C_SLV_DEVICE_ADDR_L       = bit_I2C^4;
        sbit    I2C_SLV_DEVICE_ADDR_H       = bit_I2C^5;
        sbit    I2C_LAUNCH_SLV_DEVICE_RD    = bit_I2C^6;
        sbit    I2C_LAUNCH_SLV_DEVICE_WR    = bit_I2C^7;

xdata   BYTE    i2c_st         ;
xdata   BYTE    i2c_device_addr;// equals (Device_Addr << 1) + RD
xdata   BYTE    i2c_addr_high  ;// Address of BYTE in I2C device
xdata   BYTE    i2c_addr_low   ;
xdata   BYTE    i2c_data_count ;// # of data bytes for transfer
xdata   BYTE    i2c_retry_count;// # of retries (for ACK polling)
xdata   BYTE    i2c_old_st     ;// Updated w/ SMB0STA sfr (p. 224)
xdata   BYTE    i2c_error_code ;// updated by ISR
#if I2C_DEBUG
xdata   BYTE    i2c_debug_index;
xdata   BYTE    i2c_debug_record_cnt;
xdata   BYTE    i2c_debug_data[I2C_DEBUG_DATA_SIZE]
                              [I2C_DEBUG_DATA_WIDTH];
#endif
xdata   BYTE    i2c_val;

/*** Local Prototypes ***/
BYTE i2c_wait_done(void);

//-------------------------------------------------------------------------
//  Before initiating I2C communication, the calling routine
//  must setup by doing the following:
//        a) Setup the following I2C bits
//             1) Bring I2C_ISR's state machine to state #0.
//                  I2C_ISR_STATE0 = 0;
//                  I2C_ISR_STATE1 = 0;
//
//             2) Specify length of I2C device data's address.
//                  I2C_SLV_DEVICE_ADDR_L     =0  =1  =0  =1
//                  I2C_SLV_DEVICE_ADDR_H     =0  =0  =1  =1
//                                             |   |   |   |
//                         no addr specified---+   |   |   |
//                    up to 8-bit addr(<256)-------+   |   |
//                                 UNDEFINED-----------+   |
//                   up to 16-bit addr(<64K)---------------+
//
//             3) Specify the I2C operation type.
//                  I2C_LAUNCH_SLV_DEVICE_WR  =0  =0  =1  =1
//                  I2C_LAUNCH_SLV_DEVICE_RD  =1  =0  =1  =0
//                                             |   |   |   |
//                                 UNDEFINED---+   |   |   |
//         UNIMPORTANT:-Simple Read (no address)---+   |   |
//                    Location Read (w/ address)-------+   |
//                   Location Write (w/ address)-----------+
//                  NOTE:  I2C_Device->XRAM for a "read"
//                  NOTE:  XRAM->I2C_Device for a "write"
//
//        b) Specify the number of data bytes that must be
//           transferred between the C8051F041 and I2C device.
//              Update i2c_data_count;
//
//        c) Specify the address location for the data to
//           be written to or read from C8051F041's XRAM.
//              Update XRAM_ptr;
//
//        d) Specify the address location for the data to
//           be written to or read from I2C device.
//              Update i2c_addr_high;
//              Update i2c_addr_low;
//
//        e) Specify the device address of the I2C Device.
//              Update i2c_device_addr = I2C_Device_Addr<<1;
//
//  The calling routine can now initiate I2C communication
//  by ordering a START condition:    STA = 1;
//
//  The calling routine monitors the state of the I2C_ISR
//  state machine as follows:
//      if (I2C_ISR_ERROR_EVENT) {
//          Read i2c_error_code for a description of error;
//          No more I2C comm;
//          Calling routine must prepare to try again later;
//      }
//      else if (I2C_ISR_STATE0 && I2C_ISR_STATE1)
//          I2C communication is completed.
//
//
//
//  FlowChart of I2C Comm Events separated by Status Codes
//         from the C8051F041's I2C Control Logic.
//         =======================================
//
//  +<----"Start"                      "GiveUp"<---------+
//  |                                                    |
//  +<---------------------------------------------------+
//  |                                                    |
//  |                       +-->0x48-->+                 |
//  |                       |          |                 |
//  +->0x08->+-->I2C_COMM-->+-->0x20-->+-->ACK_POLLING-->+
//           |   (State#0)  |              (State#0)
//           |              |
//           |              |
//  +->0x10->+              |          "GiveUp"<--0x30<--+
//  |                       |                            |
//  |                       |          "Stop"<-+         |
//  |                       |                  |         |
//  |                       |          +<------+--0x28<--+
//  |                       |          |                 |
//  |     +-----------+     +-->0x18-->+-->WRITING_DAT-->+---+
//  |     |State#3 is |     |              (State#1)         |
//  |     |reported if|     |                                |
//  |     |I2C Comm is|     |                                |
//  |     |completed  |     |          "Stop"<----0x58<--+   |
//  |     |w/ success.|     |                            |   |
//  |     |State# is  |     |          +<---------0x50<--+   |
//  |     |N/A if err |     |          |                 |   |
//  |     |or give-up.|     +-->0x40-->+-->READING_DAT-->+   |
//  |     +-----------+                    (State#2)         |
//  |                                                        |
//  +<-------------------------------------------------------+
//
//
//  Any I2C device can be accessed using the flowchart above.
//  =========================================================
//
//
//  COMMUNICATION PROTOCOL B/N 24LC64 EEPROM AND C8051F041:
//
//      C8051F041 uC is Master and 24LC64 (8Kx8) is Slave.
//
//  Byte Wr:  S-DevW-A-AddrH-A-AddrL-A-Data-A-P
//  Page Wr:  S-DevW-A-AddrH-A-AddrL-A-Data-A-...-Data-A-P
//            |      |       |       |      |          |
//          0x08   0x18    0x28    0x28   0x28       0x28
//
//  Byte Rd:  S-DevW-A-AddrH-A-AddrL-A-S-DevR-A-Data-N-P
//  Page Rd:  S-DevW-A-AddrH-A-AddrL-A-S-DevR-A-Data-A-...-Data-N-P
//            |      |       |       | |      |      |  |       |
//          0x08   0x18    0x28   0x28 0x10 0x40  0x50 0x50    0x58
//
//
//-------------------------------------------------------------------------



/*----------------------------------------------------------------------
 *  i2c_init()
 *
 *  Initialization for the I2C routines and isr.
 *----------------------------------------------------------------------*/
void i2c_init(void)
{
//    printf("\nI2C Init...");

#if USING_C8051F310
    //----------------------------------------------------------------
    //
    //  SMBus Configuration in C8051F310 uC (pages 142, 144)
    //
    //  C8051F310 is master over two LP3943 LED drivers.
    //  C8051F310's I2C timing specs (see below) satisfy LP3943 requirements.
    //  C8051F310's I2C Bus Interface has 3 sfrs: SMB0CF, SMB0CN, and SMB0DAT.
    //
    //  Clock Source is Timer1's overflow
    //      Timer1 clk = sysclk/4 = 3062500/4 = 765625 Hz
    //      Timer1 overflows after 20 counts
    //      Timer1 overflow rate = 765625/20  = 38281Hz
    //      I2C BitRate = ClkSourceOverflow/3 = 12760Hz
    //      I2C Clk High Time = 1/ClkSourceOverflow = 26usec
    //      I2C Clk Low Time = 1/ClkSourceOverflow = 26usec
    //      I2C Data min setup = T(low) - 4 sysclks = 26 - 4/3062500 = 24.7usec
    //      I2C Data min hold = 3 sysclks = 3/3062500 = 1.0usec
    //
    //  SMB0CF sfr bits:
    //      ENSMB=1             I2C Bus is enabled
    //      INH=1               I2C Bus Slave mode is inhibited
    //      BUSY=0              I2C Busy indicator is hardware-controlled
    //      EXTHOLD=0           Setup & Hold times not extended becos clk is slow
    //      SMBTOE=0            I2C SCLK Timeout Detection is not enabled
    //      SMBFTE=1            I2C Bus Free Timeout Detection is enabled
    //      SMBCS1=0, SMBCS0=0  Clock source is Timer0 Overflow
    //
    //  SMB0CN sfr bits indicating Status of SMBus peripheral:
    //      bit7 = MASTER  (h/w ctrl)
    //      bit6 = TXMODE  (h/w ctrl)
    //      bit5 = STA                = I2C Bus start flag
    //      bit4 = STO                = I2C Bus stop flag
    //      bit3 = ACKRQ   (h/w ctrl) = I2C Bus acknowledge request flag
    //      bit2 = ARBLOST (h/w ctrl) = I2C Bus arbitration lost flag
    //      bit1 = ACK                = I2C Bus acknowledge flag
    //      bit0 = SI      (h/w ctrl) = I2C Bus interrupt flag
    //                                  (set in h/w, cleared by SMB0's isr in s/w)
    //
    //  SMB0DAT sfr is data register
    //      Sends/Receives I2C data and slave addresses
    //
    //----------------------------------------------------------------
  //SMB0CF = 0xC6; // SMBus Clock/Configuration Register (p.142 of C8051F310 uC)
    SMB0CF = 0xC0; // SMBus Clock/Configuration Register (p.142 of C8051F310 uC)
    SMB0CN = 0x00; // SMBus Control Register (p.144 of C8051F310 uC)
#else
    //----------------------------------------------------------------
    //  SMBus Configuration in C8051F041 uC
    //
    //      I2C Clk rate = SYSCLK / (2*(256-SMB0CR))
    //      I2C BusFree Timeout ~= 10 * ((256-SMB0CR)+1) / SYSCLK
    //      SCL-low time   = (256-SMB0CR)/SYSCLK
    //      SCL-High time ~= 625nsec + (258-SMB0CR)/SYSCLK
    //      If SMB0CR = 131, SYSCLK = 24000000 then
    //          I2C Clock Rate = 96.0KHz
    //          I2C Bus-Free Timeout = 52.5usec (must be > 50usec)
    //          SCL-low Time = 5.2usec
    //          SCL-high Time ~= 5.9usec
    //----------------------------------------------------------------
    SFRPAGE = 0x00;
    SMB0CN  = 0x40; // SMBus Control Register (p.221 of C8051F040 uC)
    SMB0ADR = 0x00; // SMBus Address Register
    SMB0CR  = 0x83;  // SMBus Clock Rate Register (p. 222)
#endif

    I2C_ISR_DONE = 0;

#if I2C_DEBUG
    fill_i2c_debug_data_w_FF();
    i2c_debug_record_cnt = 0x00;
    i2c_debug_index = 0x00;
#endif

    i2c_error_code = 0x00;

#if USING_C8051F310
    EIP1 &= ~0x01;  /* PSMB0=0, low priority interrupt */
    EIE1 |= 0x01;   /* ESMB0=1, enable I2C interrupts */
#else
    EIP1 &= ~0x02;  /* PSMB0=0, low priority interrupt */
    EIE1 |= 0x02;   /* ESMB0=1, enable I2C interrupts */
#endif

}

/*
 *----------------------------------------------------------------------
 *  i2c_isr()
 *
 *  Services all I2C interrupts.
 *  Uses register bank #1 - may not have to ???????????
 *  SMBus Interface's Interrupt Vector is 0x003B (#7)
 *----------------------------------------------------------------------
 */
void i2c_isr(void) interrupt 7 using 1
{
#if I2C_DEBUG
    xdata WORD wtemp;
#endif

#if USING_C8051F310
    i2c_st = SMB0CN & 0xFE;
#else
    i2c_st = SMB0STA;
#endif

#if I2C_DEBUG
    wtemp = (WORD) XRAM_ptr;
    i2c_debug_data[i2c_debug_index][1] = LOWBYTE(wtemp); // LSB
    i2c_debug_data[i2c_debug_index][0] = HIGHBYTE(wtemp);// MSB

    i2c_debug_data[i2c_debug_index][7] = i2c_debug_record_cnt++;

    i2c_debug_data[i2c_debug_index][2] = i2c_st;
    i2c_debug_data[i2c_debug_index][3] = bit_I2C;
#endif

    switch (i2c_st) {

#if !USING_C8051F310
        case 0x00:  // Illegal START of STOP
            I2C_ISR_STATE0 = I2C_ISR_STATE1 = 0;
            STO = 1;            // Reset I2C Bus with a STOP.
            I2C_ISR_ERROR_EVENT = 1;
            i2c_error_code |= I2C_E0_BUS_ERR;
            i2c_old_st = 0x00;
            I2C_ISR_DONE = 1;
            break;

        case 0x38:  // Arbitration Lost
            I2C_ISR_STATE0 = I2C_ISR_STATE1 = 0;
            I2C_ISR_ERROR_EVENT = 1;
            i2c_error_code |= I2C_E1_MASTER_LOST;
            i2c_old_st = 0x00;
            I2C_ISR_DONE = 1;
            break;
#endif




//////////
////////// Case for START condition TXed
//////////              (NOTE: no repeated start TXed condition for C8051F031)
//////////
#if USING_C8051F310
        case I2C_ST_START:         // START Condition TXed.
        case I2C_ST_START_:        //
#else
        case I2C_ST_START_REPEAT:  // Repeated START Condition TXed.
        case I2C_ST_START:         // START Condition TXed.
#endif
            I2C_ISR_STATE0 = I2C_ISR_STATE1 = 0;
            if (i2c_old_st==I2C_ST_ADDR_W_NACK_RX ||
                i2c_old_st==I2C_ST_ADDR_R_NACK_RX)
                i2c_retry_count++; // for ACK-polling
            else
                i2c_retry_count = 0x00;
            if (I2C_LAUNCH_SLV_DEVICE_WR) {
                SMB0DAT = i2c_device_addr & ~0x01;
                // I2C_LAUNCH_SLV_DEVICE_WR = 0;
            }
            else {
                SMB0DAT = i2c_device_addr | 0x01;
                if (i2c_data_count == 0x00)
                    i2c_data_count = 0x01;
            }
#if USING_C8051F310
            STO = 0;
#endif
            STA = 0;
            break;




//////////
////////// Case for NACK received
//////////
#if USING_C8051F310
        case I2C_ST_ADDR_W_NACK_RX:  // SlvAddr+W TXed and NACK RXed.
            I2C_ISR_STATE0 = I2C_ISR_STATE1 = 0;
            if (i2c_old_st==I2C_ST_START  ||
                i2c_old_st==I2C_ST_START_) {
                if (i2c_retry_count > 0x09) {
                    I2C_ISR_ERROR_EVENT = 1;
                    i2c_error_code |= I2C_E2_ACK_POLL_FAILURE;
                    I2C_ISR_DONE = 1;
                    STA = 0;    // Abort
                    STO = 1;
                }
                else {
                    STA = 1;    // Restart (retry) transfer
                    STO = 0;
                }
            }
            else if (i2c_old_st==0xC2) {  //
                I2C_ISR_ERROR_EVENT = 1;
                i2c_error_code |= I2C_E3_DEVICE_FAILURE;
                I2C_ISR_DONE = 1;
                STA = 0;    // Abort
                STO = 1;
            }
            else {
                I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
                i2c_error_code |= I2C_E7_ISR_STATE_ERROR + I2C_E3_DEVICE_FAILURE;
                I2C_ISR_DONE = 1;
                STA = 0;    // Abort
                STO = 1;
            }
            break;
#else
        case I2C_ST_ADDR_W_NACK_RX:  // SlvAddr+W TXed and NACK RXed.
        case I2C_ST_ADDR_R_NACK_RX:  // SlvAddr+R TXed and NACK RXed.
            I2C_ISR_STATE0 = I2C_ISR_STATE1 = 0;
            if (i2c_old_st==I2C_ST_START        ||
                i2c_old_st==I2C_ST_START_REPEAT) {
                STO = 1;
                if (i2c_retry_count > 0x09) {
                    I2C_ISR_ERROR_EVENT = 1;
                    i2c_error_code |= I2C_E2_ACK_POLL_FAILURE;
                    I2C_ISR_DONE = 1;
                }
                else
                    STA = 1;
            }
            else {
                I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
                i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
                STA = 0;        // Abort
                STO = 1;
                I2C_ISR_DONE = 1;
            }
            break;
#endif




//////////
////////// Case for ACK received after address/data TXed.
//////////
#if USING_C8051F310
        case I2C_ST_DATADDR_W_ACK_RX: //(Master) data or address TXed and ACK RXed.
            I2C_LAUNCH_SLV_DEVICE_WR = 0;
#else
        case I2C_ST_ADDR_W__ACK_RX:  // SlvAddr+W TXed and ACK RXed
            I2C_LAUNCH_SLV_DEVICE_WR = 0;
        case I2C_ST_DATA_W__ACK_RX:  // Data TXed and ACK RXed
#endif
            I2C_ISR_STATE0 = 1;
            I2C_ISR_STATE1 = 0;

            switch (i2c_old_st) {
#if USING_C8051F310
                // Checking START condition if ACK=1 or =0 (see C8051F031's p.151)
                case I2C_ST_START_:
                case I2C_ST_START:
                case I2C_ST_DATADDR_W_ACK_RX:
#else
                case I2C_ST_START:
                case I2C_ST_ADDR_W__ACK_RX:
                case I2C_ST_DATA_W__ACK_RX:
#endif
                    /* Need to send address bytes? */
                    if (I2C_SLV_DEVICE_ADDR_H) {
                        SMB0DAT = i2c_addr_high;
                        I2C_SLV_DEVICE_ADDR_H = 0;
#if USING_C8051F310
                            STA = 0;
                            STO = 0;
#endif
                    }
                    else if (I2C_SLV_DEVICE_ADDR_L) {
                        SMB0DAT = i2c_addr_low;
                        I2C_SLV_DEVICE_ADDR_L = 0;
#if USING_C8051F310
                            STA = 0;
                            STO = 0;
#endif
                    }
                    else if (I2C_LAUNCH_SLV_DEVICE_RD) {
                        STO = 0;  //Initiate repeated START
                        STA = 1;
                        I2C_LAUNCH_SLV_DEVICE_RD = 0;
                    }
                    /* Send Data Bytes */
                    else {
#if USING_C8051F310
                        if (i2c_data_count--) {
                            SMB0DAT = *XRAM_ptr++;
                            STA = 0;
                            STO = 0;
                        }
                        else {
                            /* no more data to send */
                            STA = 0;
                            STO = 1;
#else
                        if (i2c_data_count--)
                            SMB0DAT = *XRAM_ptr++;
                        else {
                            /* no more data to send */
                            STO = 1;
#endif
                            I2C_ISR_STATE0 = 1;
                            I2C_ISR_STATE1 = 1;
                            I2C_ISR_DONE = 1;
                        }
                    }
                    break;
                default:
                    I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
                    i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
                    STA = 0;
                    STO = 1;
                    I2C_ISR_DONE = 1;
                    break;
            }
            break;




#if !USING_C8051F310
        case 0x30:  // Data TXed and NACK RXed
            switch (i2c_old_st) {
                default:
                    I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
                    i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
                    // No break statement!!!
                case 0x18:
                case 0x28:
                    I2C_ISR_ERROR_EVENT = 1;
                    i2c_error_code |= I2C_E3_DEVICE_FAILURE;
                    STA = 0;
                    STO = 1;
                    I2C_ISR_DONE = 1;
                    break;
            }
            break;
#endif





//////////
////////// Case for data received and a request from sender to be ACKed.
//////////
#if USING_C8051F310
        case I2C_ST_DATA_RX_ACK_REQ0:  //Data RXed, sender waiting for ACK or NACK
        case I2C_ST_DATA_RX_ACK_REQ1:  //
            I2C_ISR_STATE0 = 0;
            I2C_ISR_STATE1 = 1;
            switch (i2c_old_st) {
                case I2C_ST_START:
                case I2C_ST_START_:
                case I2C_ST_DATA_RX_ACK_REQ0:
                case I2C_ST_DATA_RX_ACK_REQ1:
                    if (i2c_data_count) {
                        i2c_data_count--;
                        *XRAM_ptr = SMB0DAT;
                        if (i2c_data_count == 0x00) {
                            STA = 0;
                            STO = 1;
                            ACK = 0;
                        }
                        else {
                            XRAM_ptr++;
                            STA = 0;
                            STO = 0;
                            ACK = 1;
                        }
                    }
                    else {
                        I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
                        i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
                        STA = 0;
                        STO = 1;
                        ACK = 0;
                        I2C_ISR_DONE = 1;
                    }
                    break;

                default:
                    I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
                    i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
                    STA = 0;
                    STO = 1;
                    ACK = 0;
                    I2C_ISR_DONE = 1;
                    break;
            }
            break;
#else
        case 0x40:  // SlvAddr+R TXed and ACK RXed
        case 0x50:  // Data RXed and ACK TXed
        case 0x58:  // Data RXed and NACK TXed
            I2C_ISR_STATE0 = 0;
            I2C_ISR_STATE1 = 1;
            switch (i2c_old_st) {
                case I2C_ST_START:
                case I2C_ST_START_REPEAT:
                case 0x50:
                case 0x40:
                case 0x58:
                    switch (i2c_st) {
                        case 0x50:
                            if (i2c_data_count--)
                                *XRAM_ptr++ = SMB0DAT;
                        case 0x40:
                            if (i2c_data_count == 0x01)
                                AA = 0;
                            else
                                AA = 1;
                            break;
                        case 0x58:
                            *XRAM_ptr = SMB0DAT;
                            STO = 1;
                            I2C_ISR_STATE0 = 1;
                            I2C_ISR_STATE1 = 1;
                            I2C_ISR_DONE = 1;
                            break;
                    }
                    break;
                default:
                    I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
                    i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
                    STA = 0;
                    STO = 1;
                    I2C_ISR_DONE = 1;
                    break;
            }
            break;
#endif
    }
    i2c_old_st = i2c_st;

#if I2C_DEBUG
    i2c_debug_data[i2c_debug_index][4] = bit_I2C;
    i2c_debug_data[i2c_debug_index][5] = i2c_error_code;
    i2c_debug_data[i2c_debug_index][6] = SMB0DAT;
    i2c_debug_index++;
    if (i2c_debug_index >= I2C_DEBUG_DATA_SIZE)
        i2c_debug_index = 0x00;
#endif

    SI = 0;                 // Clearing I2C interrupt.

#if I2C_HW_DEBUG
	P0_2 = I2C_ISR_STATE0;  // #if I2C_HW_DEBUG
	P0_3 = I2C_ISR_STATE1;  // #if I2C_HW_DEBUG
#endif
}


/* Wait until done */
BYTE i2c_wait_done(void)
{
    BYTE tick;

    tick = (BYTE)timer;
//    P1_6_BLIP = 1;
    while (!I2C_ISR_DONE) {
        if((BYTE)timer - tick > 10){  /* 100msec */
//            P1_6_BLIP = 0;
            return(1);  /* timeout */
        }
    }
//    P1_6_BLIP = 0;
    return(0);  /* success */
}

#if I2C_DEBUG
/*
 *----------------------------------------------------------------------
 *  fill_i2c_debug_data_w_FF()
 *
 *  Fills i2c_debug_data[][] with 0xFF
 *----------------------------------------------------------------------
 */
void fill_i2c_debug_data_w_FF(void)
{
    BYTE i, j;

    i2c_debug_index = 0x00;
    for (i=0; i<I2C_DEBUG_DATA_SIZE; i++)
        for (j=0; j<I2C_DEBUG_DATA_WIDTH; j++)
            i2c_debug_data[i][j] = 0xFF;
}


/*
 *----------------------------------------------------------------------
 *  display_i2c_debug_data()
 *
 *  FORMAT:
 *
 *  STA:XXh  I2C:XXXX.XXXXb->XXXX.XXXXb  ERR:XXh  DATA:XXh
 *               (old-I2C) -> (new-I2C)
 *----------------------------------------------------------------------
 */
void display_i2c_debug_data(void)
{
    xdata BYTE i, n, j;
    xdata WORD wtemp;

    i=0;
    n = i2c_debug_data[i][2];
    while (n != 0xFF) {
//  while (i < i2c_debug_index) {
        j = i2c_debug_data[i][7];              // RECORD COUNT
        sprint_BYTE_hex(n);                    // STA
        sprint_BYTE_bin(i2c_debug_data[i][3]); // I2C-old
        wtemp = (WORD) i2c_debug_data[i][0];   // XRAM_PTR
        wtemp = wtemp << 8;
        wtemp += i2c_debug_data[i][1];
//        wtemp |= (WORD)i2c_debug_data[i][1];
//      printf(" %3Bu. ptr:%4.4X  STA:%s  I2C:%s->",
//            j, wtemp, str_BYTE_hex, str_BYTE_bin);
        printf(" %3Bu. ptr:%4.4X", j, wtemp);
        printf("  STA:%s", str_BYTE_hex);
        printf("  I2C:%s->", str_BYTE_bin);
        sprint_BYTE_bin(i2c_debug_data[i][4]); // I2C-new
        sprint_BYTE_hex(i2c_debug_data[i][5]); // ERR
        printf("%s  ERR:%s  ",
                  str_BYTE_bin, str_BYTE_hex);
        sprint_BYTE_hex(i2c_debug_data[i][6]); // DATA
        printf("DAT:%s\n", str_BYTE_hex);
        i++;
        n = i2c_debug_data[i][2];              // STA
        if (i >= I2C_DEBUG_DATA_SIZE)
            break;
    }
}
#endif


#if I2C_EEPROM_ENB
/*
 |--------------------------------------------------------------------
 |  EE_WRITE()  - write value to EEPROM
 |
 |  Write one 2-byte integer value to EEPROM
 |  The caller of ee_write() must have already written the
 |  new value into the config[] array.
 |
 |  Steps:
 |    a) read data from eeprom
 |    b) if data is different from new value, write to eeprom
 |    c) read back eeprom and check if its data matches the new value
 |--------------------------------------------------------------------
 */
BYTE ee_write(BYTE addr, int val)
{
//    printf("\nEE_WR addr:%bd val:%d", addr, val);

    /* only do write if needed */
    if(config[addr] != val){

        config[addr] = val;

        /* write 2-byte value to EEPROM */
        SFRPAGE = 0;
        i2c_error_code = 0;
        i2c_device_addr = DEVICE_ADDRESS_24LC64;
        I2C_SLV_DEVICE_ADDR_L = 1;  // 24LC64 uses a 10-bit addr
        I2C_SLV_DEVICE_ADDR_H = 1;
        i2c_data_count = 2;  /* 2 bytes per value */
        I2C_ISR_STATE0 = 0;
        I2C_ISR_STATE1 = 0;
        I2C_LAUNCH_SLV_DEVICE_WR = 1;
        I2C_LAUNCH_SLV_DEVICE_RD = 0;
        i2c_addr_high = 0x00;      // 1 left-shift for BYTE->INTEGER
        if (addr & 0x80)
            i2c_addr_high = 0x01;
        i2c_addr_low = addr << 1;
        XRAM_ptr = (BYTE xdata *) &config[addr];
        I2C_ISR_DONE = 0;
        STA = 1;
        /* wait for state machine to finish */
        if(i2c_wait_done() != 0){
            printf("\nI2C Timeout");
            goto ee_wr_err;
        }
        if (I2C_ISR_ERROR_EVENT) {
            goto ee_wr_err;
        }

        /* Delay 10msec to allow EEPROM write to complete */
        /* *** Need to change this to do proper ACK polling instead! *** */
        delay(2);

        /* Read data back from EEPROM to verify */
        if(ee_read(addr, 1) != 0)
            goto ee_wr_err;
        if(config[addr] != val){
            i2c_error_code |= I2C_E4_EE_WRITE_VERIFY_ERR;
            goto ee_wr_err;
        }
    }

    return(0);  /* success */

ee_wr_err:
    config[addr] = 0xFF;  /* don't know what's really there */
    return(i2c_error_code);
}



/*
 |--------------------------------------------------------------------
 |  EE_READ()  - block read values from EEPROM
 |
 |  Read specified number of 2-byte integer values from EEPROM into
 |  config[] array.
 |
 |--------------------------------------------------------------------
 */
BYTE ee_read(
    BYTE addr,    /* starting config[] index */
    WORD cnt      /* number of values to read */
    )
{

//    printf("\nEE_RD addr:%bd cnt:%d", addr, cnt);
    if(cnt > CONFIG_SIZE)
        cnt = CONFIG_SIZE;   /* largest size currently supported */

    i2c_error_code = 0;
    i2c_device_addr = DEVICE_ADDRESS_24LC64;
    I2C_SLV_DEVICE_ADDR_L = 1;  // 24LC64 uses a 10-bit addr
    I2C_SLV_DEVICE_ADDR_H = 1;  // send both low & high addr bytes
    I2C_LAUNCH_SLV_DEVICE_WR = 1;
    I2C_LAUNCH_SLV_DEVICE_RD = 1;

    SFRPAGE = 0;
    while(cnt > 0){  /* repeat until all values read (or error) */
        //
        // Read data from eeprom (eeprom[addr++]) into config[addr++]
        //

        /* how many BYTES to read this pass... */
        if(cnt >= 16)  /* 16 words or more left */
            i2c_data_count  = 32;  /* read 32 bytes */
        else
            i2c_data_count = cnt << 1;  /* bytes to read */

        I2C_ISR_STATE0 = 0;
        I2C_ISR_STATE1 = 0;

        /* setup eeprom addr bytes - (currently support only 8-bit addr) */
        i2c_addr_high = 0x00;       // Since BYTE->INTEGER
        if (addr & 0x80)            // i2c_addr = 2 * addr
            i2c_addr_high = 0x01;
        i2c_addr_low = addr << 1;

        XRAM_ptr = (BYTE xdata *)&config[addr];

        /* where to store bytes... */
        I2C_ISR_DONE = 0;
#if I2C_DEBUG
        i2c_debug_index = 0x00;
#endif
        STA = 1;      /* start i2c reads */

        /* wait for state machine to finish */
        if(i2c_wait_done() != 0){
            printf("\nI2C Timeout");
            return(0xFF);
        }
        if (I2C_ISR_ERROR_EVENT)
            return(i2c_error_code);

        if(cnt >= 16){
            addr += 16;
            cnt -= 16;
        }
        else{
            cnt = 0;
        }
    }
    return(0x00);
}

#endif /*  I2C_EEPROM_ENB  */

#if I2C_PCF8574_ENB
/*
|-----------------------------------------------------
|  I2C_PCF8274_WR() - write to PCF8574 I/O port
|-----------------------------------------------------
*/
BYTE i2c_pcf8574_wr(BYTE data_val){

  //printf("\ni2c_pcf8574_wr: %02bX", data_val);

    i2c_val = data_val;

    /* Setup I2C Interrupt routine values */
#if !USING_C8051F310
    SFRPAGE = 0;
#endif
    i2c_error_code = 0;
    i2c_device_addr = PCF8574_SLAVE_ADDR;
    I2C_SLV_DEVICE_ADDR_L = 0;  // no 1st Addr byte
    I2C_SLV_DEVICE_ADDR_H = 0;  // no 2nd addr byte
    i2c_data_count = 1;  /* 1 bytes per value */
    I2C_ISR_STATE0 = 0;
    I2C_ISR_STATE1 = 0;
    I2C_LAUNCH_SLV_DEVICE_WR = 1;
    I2C_LAUNCH_SLV_DEVICE_RD = 0;

    XRAM_ptr = (BYTE xdata *) &i2c_val;   /* Ptr to data array to send */
    I2C_ISR_DONE = 0;
    STA = 1;  /* Start Xfer */
    /* wait for state machine to finish */
    if(i2c_wait_done() != 0){
        printf("\nI2C Timeout");
        return(0xFF);  /* fail */
    }
    if (I2C_ISR_ERROR_EVENT) {
        return(i2c_error_code);  /* fail */
    }

#if 0   // old logic
    i2c_start();
    if(i2c_wr(PCF8574_SLAVE_ADDR)){
        i2c_stop();     /* no ACK - fail */
        return(0xFF);
    }
    if(i2c_wr(data_val)){
        i2c_stop();     /* no ACK - fail */
        return(0xFF);
    }
    i2c_stop();
#endif

    return(0);  /* success */
}

#endif /* I2C_PCF8574_ENB */


#if I2C_LP3943_ENB
/*
|-----------------------------------------------------
|  I2C_LP3943_WR() - write to LC3943 display driver
|-----------------------------------------------------
*/
BYTE i2c_lp3943_wr(BYTE reg_addr, BYTE data_val) {

  //printf("\ni2c_lp3943_wr: %02bX", data_val);

    i2c_val = data_val;
    if ((reg_addr & 0xF0) == 0x20)
    	i2c_device_addr = LP3943_SLAVE_ADDR2;
    else if ((reg_addr & 0xF0) == 0x10)
    	i2c_device_addr = LP3943_SLAVE_ADDR1;
    else
    	i2c_device_addr = LP3943_SLAVE_ADDR0;
    i2c_addr_low = reg_addr & 0x0F;

    /* Setup I2C Interrupt routine values */
#if !USING_C8051F310
    SFRPAGE = 0;
#endif
    i2c_error_code = 0;
    I2C_SLV_DEVICE_ADDR_L = 1;  // Address (1-byte) of LP3943 register to be accessed
    I2C_SLV_DEVICE_ADDR_H = 0;  //
    i2c_data_count = 1;  /* 1 bytes per value */
    I2C_ISR_STATE0 = 0;
    I2C_ISR_STATE1 = 0;
    I2C_LAUNCH_SLV_DEVICE_WR = 1;
    I2C_LAUNCH_SLV_DEVICE_RD = 0;

    XRAM_ptr = (BYTE xdata *) &i2c_val;   /* Ptr to data array to send */
    I2C_ISR_DONE = 0;
    STA = 1;  /* Start Xfer */
    /* wait for state machine to finish */
    if(i2c_wait_done() != 0){
        printf("\nI2C Timeout");
        return(0xFF);  /* fail */
    }
    if (I2C_ISR_ERROR_EVENT) {
        return(i2c_error_code);  /* fail */
    }

#if 0   // old logic
    i2c_start();
    if(i2c_wr(PCF8574_SLAVE_ADDR)){
        i2c_stop();     /* no ACK - fail */
        return(0xFF);
    }
    if(i2c_wr(data_val)){
        i2c_stop();     /* no ACK - fail */
        return(0xFF);
    }
    i2c_stop();
#endif

    return(0);  /* success */
}

#endif /* I2C_LP3943_ENB */
