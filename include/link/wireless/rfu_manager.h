#ifndef GUARD_RFU_MANAGER_H
#define GUARD_RFU_MANAGER_H

#include "global.h"

/* SDK manager prefix reconciled with the game's callback/configuration tail. */
/* Link manager callback messages (SDK names; confidence=low from 0x42 up). */
#define LMAN_MSG_INITIALIZE_COMPLETED                    0x00
#define LMAN_MSG_NEW_CHILD_CONNECT_DETECTED              0x10
#define LMAN_MSG_NEW_CHILD_CONNECT_ACCEPTED              0x11
#define LMAN_MSG_NEW_CHILD_CONNECT_REJECTED              0x12
#define LMAN_MSG_SEARCH_CHILD_PERIOD_EXPIRED             0x13
#define LMAN_MSG_END_WAIT_CHILD_NAME                     0x14
#define LMAN_MSG_PARENT_FOUND                            0x20
#define LMAN_MSG_SEARCH_PARENT_PERIOD_EXPIRED            0x21
#define LMAN_MSG_CONNECT_PARENT_SUCCEEDED                0x22
#define LMAN_MSG_CONNECT_PARENT_FAILED                   0x23
#define LMAN_MSG_CHILD_NAME_SEND_COMPLETED               0x24
#define LMAN_MSG_CHILD_NAME_SEND_FAILED_AND_DISCONNECTED 0x25
#define LMAN_MSG_LINK_LOSS_DETECTED_AND_DISCONNECTED     0x30
#define LMAN_MSG_LINK_LOSS_DETECTED_AND_START_RECOVERY   0x31
#define LMAN_MSG_LINK_RECOVERY_SUCCEEDED                 0x32
#define LMAN_MSG_LINK_RECOVERY_FAILED_AND_DISCONNECTED   0x33
#define LMAN_MSG_LINK_DISCONNECTED_BY_USER               0x40
#define LMAN_MSG_CHANGE_AGB_CLOCK_SLAVE                  0x41
#define LMAN_MSG_RFU_POWER_DOWN                          0x42
#define LMAN_MSG_MANAGER_STOPPED                         0x43
#define LMAN_MSG_MANAGER_FORCED_STOPPED_AND_RFU_RESET    0x44
#define LMAN_MSG_RECOVERY_NOTICE                         0x45
#define LMAN_MSG_RECV_DATA_REQ_COMPLETED                 0x50
#define LMAN_MSG_REQ_API_ERROR                           0xF0
#define LMAN_MSG_WATCH_DOG_TIMER_ERROR                   0xF1
#define LMAN_MSG_CLOCK_SLAVE_MS_CHANGE_ERROR_BY_DMA      0xF2
#define LMAN_MSG_LMAN_API_ERROR_RETURN                   0xF3
#define LMAN_MSG_RFU_FATAL_ERROR                         0xFF

/* Link manager states (RfuLinkManager.state); 0x17 and 0x18 are guesses. */
#define LMAN_STATE_READY                 0x00
#define LMAN_STATE_CHECK_ADAPTER_ID       0x01
#define LMAN_STATE_RESET_ADAPTER          0x02
#define LMAN_STATE_CONFIG_SYSTEM          0x03
#define LMAN_STATE_CONFIG_GAME_DATA      0x04
#define LMAN_STATE_START_SEARCH_CHILD    0x05
#define LMAN_STATE_POLL_SEARCH_CHILD     0x06
#define LMAN_STATE_END_SEARCH_CHILD      0x07
#define LMAN_STATE_WAIT_RECV_CHILD_NAME  0x08
#define LMAN_STATE_START_SEARCH_PARENT   0x09
#define LMAN_STATE_POLL_SEARCH_PARENT    0x0a
#define LMAN_STATE_END_SEARCH_PARENT     0x0b
#define LMAN_STATE_START_CONNECT_PARENT  0x0c
#define LMAN_STATE_POLL_CONNECT_PARENT   0x0d
#define LMAN_STATE_END_CONNECT_PARENT    0x0e
#define LMAN_STATE_SEND_CHILD_NAME       0x0f
#define LMAN_STATE_START_LINK_RECOVERY   0x10
#define LMAN_STATE_POLL_LINK_RECOVERY    0x11
#define LMAN_STATE_END_LINK_RECOVERY     0x12
#define LMAN_STATE_MS_CHANGE             0x13
#define LMAN_STATE_STOP_MODE             0x15
#define LMAN_STATE_BACK_STATE            0x16
#define LMAN_STATE_FORCED_STOP           0x17
#define LMAN_STATE_WAIT_CHILD_DISCONNECT 0x18
/* pcswitch_flag and fastSearchParent_flag values. */
#define FSP_ON                1
#define PCSWITCH_2ND_SP_START 0x03
#define PCSWITCH_2ND_SP       0x04
#define PCSWITCH_3RD_SC_START 0x05
#define PCSWITCH_3RD_SC       0x06
#define PCSWITCH_CP           0x07
#define PCSWITCH_SC_LOCK      0x08
#define PCSWITCH_1ST_SC_START 0x01
#define FSP_START             2
/* Frames after boot before an adapter that never answers is given up on. */
#define WIRELESS_ADAPTER_TIMEOUT_FRAMES 450

struct RfuVBlankTimer {
    u8 active, unk01;
    u16 count_max;
    u16 count[4];
};

union RfuEventParameters {
    struct { u8 bits, unk01; u16 value; } bytes;
    struct { u16 code, value; } words;
    u16 param[2];
};

struct RfuConfig;
struct RfuLinkManager {
    u8 acceptSlot_flag, acceptCount;
    vu8 childClockSlave_flag, parentAck_flag;
    u8 state, next_state, parent_child, pcswitch_flag;
    u8 RFU_powerOn_flag, linkRecovery_enable, linkRecovery_start_flag, fastSearchParent_flag;
    u8 connectSlot_flag_old, reserveDisconnectSlot_flag, active, msc_exe_flag;
    u8 child_slot, state_bak[2], unk13;
    union RfuEventParameters event;
    u16 NI_failCounter_limit, connect_period, pcswitch_period_bak, work;
    const u16 *acceptable_serialNo_list;
    struct RfuVBlankTimer nameAcceptTimer, linkRecoveryTimer;
    struct RfuConfig *config;
    void (*eventCallback)(u8 message, u8 paramCount);
    void (*mscCallback)(u16 reqCommandId);
};

/* 0x03005390 */
extern struct RfuLinkManager gRfuLinkManager;

#endif
