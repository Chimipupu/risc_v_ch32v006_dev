/**
 * @file dbg_mon.c
 * @author Chimipupu(https://github.com/Chimipupu)
 * @brief デバッグモニタ(軽量板)
 * @version 0.1
 * @date 2026-07-05
 * @copyright Copyright (c) 2026 Chimipupu All Rights Reserved.
 */

#include "dbg_mon.h"

// WCH SDK
#include <ch32v00X_it.h>

// MY App
#include "app_io_reg.h"
#include "app_main.h"
#include "pcb_board_define.h"
#include "drv_uart.h"
#include "drv_i2c_eeprom_24c64.h"

// My Lib
#ifdef USE_74HC595
// 自前の74HC595ドライバ (https://github.com/Chimipupu/drv_74hc595.git)
#include "drv_74hc595.h"
extern volatile uint8_t g_74hc595_app_mode;
#endif // USE_74HC595

// -----------------------------------------------------------
// [DEBUG関連]
#ifdef DEBUG_DBG_MON
#endif // DEBUG_DBG_MON

// -----------------------------------------------------------
// バッファ関連
#define CMD_BUF_SIZE            32  // コマンドバッファサイズ
#define CMD_BUF_NUM             4   // コマンドバッファ段数

// コマンド構造体
typedef struct {
    const char *p_cmd_str;                   // コマンド
    void (*p_func)(const uint8_t *p_args);   // コマンドコールバック関数ポインタ
    const char* p_description;               // コマンドの説明
} dbg_cmd_info_t;

static void dbg_mon_init_msg(const uint8_t *p_args);

static void _cmd_help(const uint8_t *p_args);
static void _cmd_rst(const uint8_t *p_args);
static void _cmd_cls(const uint8_t *p_args);
static void _cmd_system(const uint8_t *p_args);
static void _cmd_mem_dump(const uint8_t *p_args);

#ifdef USE_APP_IO_REG
static void _cmd_reg(const uint8_t *p_args);
#endif // USE_APP_IO_REG

#ifdef EEPROM_USE
static void _cmd_eeprom(const uint8_t *p_args);
#endif // EEPROM_USE

#ifdef USE_74HC595
static void _cmd_74hc595(const uint8_t *p_args);
#endif // USE_74HC595

// コマンドテーブル
static const dbg_cmd_info_t g_cmd_tbl[] = {
//  | コマンド    | コールバック関数   | コマンド説明 |
    // [システム関連コマンド]
    { "?",          &_cmd_help,         "Show All Cmd"    },
    { "rst",        &_cmd_rst,          "Reset Cmd"       },
    { "cls",        &_cmd_cls,          "Display Clear"   },
    { "sif",        &_cmd_system,       "Show SysInfo"    },
    { "mdp",        &_cmd_mem_dump,     "MemDump Cmd"     },

    // [ペリフェラル関連コマンド]
#ifdef USE_APP_IO_REG
    { "irg",        &_cmd_reg,          "I/O Reg R/W Cmd" },
#endif // USE_APP_IO_REG

#ifdef EEPROM_USE
    { "e2p",        &_cmd_eeprom,       "EEPROM R/W Cmd" },
#endif // EEPROM_USE

#ifdef USE_74HC595
    { "595",        &_cmd_74hc595,      "74HC595 CtrlCmd" },
#endif // USE_74HC595
};
#define CMD_TBL_CNT    sizeof(g_cmd_tbl) / sizeof(g_cmd_tbl[0])

static void _cmd_exec(void);

// コマンドバッファ
static uint8_t s_cmd_buf[CMD_BUF_NUM][CMD_BUF_SIZE];
static uint8_t s_rx_buf_idx = 0;
static uint8_t s_rx_buf_number = 0;
static uint32_t s_rx_data_byte = 0;
// -----------------------------------------------------------
// [Static関数]

static void dbg_mon_init_msg(const uint8_t *p_args)
{
    DEBUG_PRINTF("\nDebug Monior for %s Ver%d.%d.%d\n",  MCU_NAME,
                                                DBG_MON_VER_MAJOR,
                                                DBG_MON_VER_MINOR,
                                                DBG_MON_VER_REVISION);
    DEBUG_PRINTF("Copyright (c) 2026 Chimipupu All Rights Reserved.\n");
}

static void _cmd_rst(const uint8_t *p_args)
{
    DEBUG_PRINTF("Now on Reset System! Will Be Restart.\r\n");
    NVIC_SystemReset(); // S/Wリセット
}

static void _cmd_help(const uint8_t *p_args)
{
    dbg_mon_init_msg(p_args);

    DEBUG_PRINTF("\nCmd Cnt: [%d]\n", CMD_TBL_CNT);
    for (uint8_t i = 0; i < CMD_TBL_CNT; i++)
    {
        DEBUG_PRINTF("  %-10s |  %s\n", g_cmd_tbl[i].p_cmd_str, g_cmd_tbl[i].p_description);
    }
}

static void _cmd_cls(const uint8_t *p_args)
{
    DEBUG_PRINTF(ANSI_ESC_CLS);
}

static void _cmd_system(const uint8_t *p_args)
{
    uint32_t *p_uid_buf;

    DEBUG_PRINTF("\n[System Info]\n");

    // 基板
    DEBUG_PRINTF("\nPCB: %s\n", PCB_NAME);

    // マイコン
    // DEBUG_PRINTF("MCU: %s\n", MCU_NAME);
    app_util_print_mcu_chip_type();
    DEBUG_PRINTF("CPU: RISC-V RV32EmC (QingKe V2C)\n");
    DEBUG_PRINTF("Clock: %d MHz\r\n", SystemCoreClock / 1000000);
    DEBUG_PRINTF("Flash: %d KB\n", MCU_FLASH_SIZE);
    DEBUG_PRINTF("SRAM: %d KB\n", MCU_RAM_SIZE);
    p_uid_buf = app_util_chip_uid_read(); // 96bit UID
    app_util_mem_dump((const uint8_t *) p_uid_buf, 12);
}

static void _cmd_mem_dump(const uint8_t *p_args)
{
    // TODO
}

#ifdef USE_APP_IO_REG
/**
 * @brief アプリ I/O レジスタR/Wコマンド関数
 * @param p_args コマンド引数
 */
static void _cmd_reg(const uint8_t *p_args)
{
    // TODO
}
#endif // USE_APP_IO_REG

#ifdef EEPROM_USE
/**
 * @brief EEPROM R/Wコマンド関数
 * @param p_args コマンド引数
 * @note EEPROM ページ指定Read  ... 例 「e2p r p0」
 * @note EEPROM ページ指定Write: 未実装
 */
static void _cmd_eeprom(const uint8_t *p_args)
{
    uint8_t i;
    uint8_t *p_ptr;
    uint8_t rw = '\0';
    uint16_t cmd_arg_e2p_page = 0;
    uint8_t e2p_page_buf[EEPROM_24C64_PAGE_BYTE_SIZE] = {0};

    // コマンド第1引数: 「e2p r」 or 「e2p w」の'r' or 'w'の部分
    if(s_cmd_buf[1][0] != '\0') {
        p_ptr = (uint8_t *) s_cmd_buf[1];
        rw = *p_ptr;
    }
    // エラー: 第1引数が'r'でも'w'でもない
    if((rw != 'r') && (rw != 'w')) {
        DEBUG_PRINTF( ANSI_TXT_COLOR_RED    \
                "[ERROR] EEPROM Cmd Unknown Args: '%c' (must be 'r' or 'w')\r\n"    \
                ANSI_TXT_COLOR_RESET, rw);
        return;
    }

    // コマンド第2引数: ページ指定(xxx=0~255まで)
    if(s_cmd_buf[2][0] != '0') {
        p_ptr = (uint8_t *) s_cmd_buf[2];
        for(i = 0; i < CMD_BUF_SIZE; i++)
        {
            if((*p_ptr >= '0') && (*p_ptr <= '9')) {
                cmd_arg_e2p_page = (cmd_arg_e2p_page * 10) + (uint16_t)((*p_ptr - '0'));
            }

            p_ptr++;
        }
    }
    // エラー: 第2引数のページ指定がEEPROMのページ数以上
    if(cmd_arg_e2p_page > EEPROM_24C64_PAGE_NUM) {
        DEBUG_PRINTF( ANSI_TXT_COLOR_RED    \
                "[ERROR] EEPROM Cmd, Page = %d, must be Page <= %d\r\n"    \
                ANSI_TXT_COLOR_RESET, cmd_arg_e2p_page, EEPROM_24C64_PAGE_NUM);
        return;
    }

    switch (rw)
    {
        // e2p r
        case 'r':
            DEBUG_PRINTF("[DEBUG] EEPROM Read Cmd, Page [%d] Read\r\n", cmd_arg_e2p_page);
            drv_eeprom_read_page(cmd_arg_e2p_page, (uint8_t *)&e2p_page_buf[0]);
            app_util_mem_dump((const uint8_t *)&e2p_page_buf[0], EEPROM_24C64_PAGE_BYTE_SIZE);
            break;

        // e2p w
        case 'w':
            // TODO: EEPROMの書き込みコマンド対応
            DEBUG_PRINTF( ANSI_TXT_COLOR_RED    \
                    "[ERROR] EEPROM Write Cmd, Not Support\r\n"    \
                    ANSI_TXT_COLOR_RESET);
            break;

        default:
            // NOP
            break;
    }
}
#endif // EEPROM_USE

#ifdef USE_74HC595
static void _cmd_74hc595(const uint8_t *p_args)
{
    uint8_t i = 0;
    uint8_t *p_cmd_op;
    uint8_t reg_val = 0;

    // コマンド第1引数: 「595 reg」 or 「595 mode」の"reg" or "mode"の部分
    if(s_cmd_buf[1][0] != '\0') {
        p_cmd_op = (uint8_t *) s_cmd_buf[1];
    }
    // エラー: 第1引数
    if((strcmp((const char *) p_cmd_op, "reg") != 0) && (strcmp((const char *) p_cmd_op, "mode") != 0)) {
        DEBUG_PRINTF( ANSI_TXT_COLOR_RED    \
                "[ERROR] 74HC595 Ctrl Cmd Unknown Args: %s\r\n"    \
                ANSI_TXT_COLOR_RESET, s_cmd_buf[1]);
        return;
    }

    // コマンド第2引数: 値(xxx=0~255まで)
    while(s_cmd_buf[2][i] != '\0')
    {
        if((s_cmd_buf[2][i] >= '0') && (s_cmd_buf[2][i] <= '9')) {
            reg_val = (reg_val * 10) + (s_cmd_buf[2][i] - '0');
        }
        i++;
    }

    if(strcmp((const char *) p_cmd_op, "reg") == 0) {
        DEBUG_PRINTF( ANSI_TXT_COLOR_RED    \
                "[ERROR] 74HC595 Reg Val: %d\r\n"    \
                ANSI_TXT_COLOR_RESET,
                reg_val);

        g_74hc595_app_mode = APP_74HC595_MODE_NONE;

        drv_74hc595_write_data_byte(reg_val);
    } else if(strcmp((const char *) p_cmd_op, "mode") == 0) {
        if((reg_val == APP_74HC595_MODE_NONE) ||    \
            (reg_val > APP_74HC595_MODE_BYTE_CNT))
        {
            g_74hc595_app_mode = APP_74HC595_MODE_NONE;

            DEBUG_PRINTF( ANSI_TXT_COLOR_RED    \
                        "[ERROR] 74HC595 Mode Invalid Val: %d!\r\n"    \
                        ANSI_TXT_COLOR_RESET,
                        reg_val);
        } else {
            g_74hc595_app_mode = reg_val;
        }
    }
}
#endif // USE_74HC595

// -----------------------------------------------------------
static void _cmd_exec(void)
{
    uint8_t i;
    bool is_hit = false;

    // テーブルから該当コマンドを検索
    for(i = 0; i < CMD_TBL_CNT; i++)
    {
        // コマンドと一致か？
        if(strcmp((const char *) s_cmd_buf[0], g_cmd_tbl[i].p_cmd_str) == 0) {
            is_hit = true;
            break;
        }
    }

    if(is_hit != false) {
        g_cmd_tbl[i].p_func(NULL); // コマンド実行
    }
}

// -----------------------------------------------------------
// [API]

/**
 * @brief デバッグコマンドモニターの初期化
 */
void dbg_mon_init(void)
{
    memset(&s_cmd_buf[0], 0x00, sizeof(s_cmd_buf));
    s_rx_buf_idx = 0;

    // DEBUG_PRINTF(ANSI_ESC_CLS);
    _cmd_help(NULL);
    DEBUG_PRINTF("\n>");
}

/**
 * @brief デバッグコマンドモニターのメイン処理
 */
void dbg_mon_main(void)
{
    uint8_t c;
    bool drv_ret;

    // UARTから1バイト受信
    drv_ret = drv_uart_get_char(&c);

    if(drv_ret == true) {
        // デリミタ(CR, LF)を受信でコマンド実行へ
        if((c == '\r') || (c == '\n')) {
            // コマンド実行
            if(s_rx_data_byte > 0) {
                _cmd_exec();
                DEBUG_PRINTF("\n>");
            }

            // バッファ関連メモリお掃除
            memset(&s_cmd_buf[0], 0x00, sizeof(s_cmd_buf));
            s_rx_buf_idx = 0;
            s_rx_buf_number = 0;
            s_rx_data_byte = 0;

            c = 0;
            drv_ret = false;
        }
        else if(c == ' ') {
            s_rx_buf_idx = 0;
            s_rx_buf_number = (s_rx_buf_number + 1) % CMD_BUF_NUM;
        }
        // バッファにデータを詰める更新
        else {
            s_cmd_buf[s_rx_buf_number][s_rx_buf_idx] = c;
            s_rx_buf_idx = (s_rx_buf_idx + 1) % CMD_BUF_SIZE;
            s_rx_data_byte++;
        }
    }
}