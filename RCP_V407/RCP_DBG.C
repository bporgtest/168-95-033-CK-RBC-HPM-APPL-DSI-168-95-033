/*  6/26/03
|=========================================================================
|
|  RCP_DBG.C
|
|  Debug Routines for TubeHandleDisplay
|
|  Routines in this module:
|    do_debug_menu() - process debug commands
|    DO_SW_RESET()  -   execute software reset
|    DO_DEBUG_EXIT()  -  exit to debug monitor
|    GET_INT()  -  enter integer value from keyboard
|=========================================================================
*/

#include <stdio.h>       // printf...
#include <ctype.h>       // toupper...
#include "regf310.h"     // SFR declarations
#include "rcp.h"         // RCP project defines
#include "rcp_uart.h"    // UART.C defines
#include "rcp_cfg.h"     // CFG defines


/*** Local Prototypes ***/
static BYTE  get_cal(void);

/*
|---------------------------------------------------
|   DO_DEBUG_MENU()  -  handle debug menu tasks
|---------------------------------------------------
*/
void do_debug_menu(char c)
{


    if(c){
        switch(toupper(c)){
            case '?':
                show_vers();
                show_serno();
                printf("\n A - Show debug data ");
                printf("\n C - Enter Config values");
                printf("\n U - CFG Utility menu");
                printf("\n X - Clear screen");
                printf("\n^A - Toggle debug data show");
                printf("\n^R - software RESET");
                break;

            case 'A':
                show_debug_data();
                break;

            case 'C': /* set Config values */
                cfg_enter();
                break;

            case 'U':  /* CFG util */
                cfg_util();
                break;

            case 'X':
                clear_screen();
                break;

            case CNTL_A:  /* toggle continuous SHOW status */
                db_show_flag = !db_show_flag;
                if(db_show_flag) {
                    clear_screen();
                }
                break;

            case CNTL_R:  /* software RESET */
                printf("\n1=HW Reset, 2=Exit to BOOT loader: ");
                c=getchar();
                if(c == '1')
                    do_sw_reset();
                else if(c == '2')
                    do_debug_exit();
                break;

            default:
                db_show_flag = 0;
                printf("\n");
                break;

        }
        putchar('\n');
    }
}




/*
|-------------------------------------------------------------------------
|  DO_SW_RESET()  -   execute software reset
|--------------------------------------------------------------------------
*/
void do_sw_reset(void)
{
    printf("\n** Software Reset...");
#if USE_IRQ
    while(tx_busy){};  /* wait for message to send. */
#endif
    shut_down();  /* turn everything off */
    EA = 0;

    RSTSRC = 0x10;  /* force H/W reset, Make sure VDDMON reset is enabled */

}

/*
|-------------------------------------------------------------------------
|  DO_DEBUG_EXIT()  -  Exit to Boot Loader
|--------------------------------------------------------------------------
*/
void do_debug_exit(void)
{
    void (*f)(void);

    shut_down();  /* turn everything off */

    printf("\n** Exiting to Boot Loader...");
#if USE_IRQ
    while(tx_busy){};  /* wait for message to send. */
#endif
    EA = 0;

    /* jump to absolute addr 0x00AB */
    f = 0x00AB;
    f();
}



#if 0   /* not currently used */
/*
|--------------------------------------------------------------
|  GET_INT()  -  enter integer value from keyboard
|--------------------------------------------------------------
*/
BYTE get_int(int *val){
    int i_temp;

    i_temp = *val;
    gets(sbuf, SBUFLEN);
    if(sbuf[0] == ESC)
        return(0);  /* abort input */
    if(sscanf(sbuf, "%i", &i_temp)==1)
        *val = i_temp;
    return(1);  /* OK - new value entered or default accepted */
}
#endif


/* end RCP_DBG.C */

