// Alamat di main.dol Need for Speed Carbon (RNSE69), dari tabel simbol NfsMWRelease.elf yang ada di disc
// (kodenya sama persis dengan main.dol; daftar lengkap: carbon-simbol.txt).
#pragma once
#include <stdint.h>

enum : uint32_t {
    // mulai
    kMulai = 0x8000403C,            // __start
    kTumpukan = 0x8073F950,         // _stack_addr
    kAwalSdk = 0x8045F824,          // ai.c: kode sebelum ini milik game dan pustaka EA
    kAkhirSdk = 0x8051C000,         // sesudah WUD: pustaka suara EA (snd)

    // penjadwal
    kRunQueueBits = 0x806FB878,
    kRunQueueHint = 0x806FB874,
    kReschedule = 0x806FB870,
    kPemanggilSaveContext = 0x80508D04,   // alamat kembali OSSaveContext di dalam SelectThread (80508C04)
    kOSWakeupThread = 0x80509A00,

    // alarm
    kAlarmQueue = 0x806FB7F0,       // head, tail
    kGetTime = 0x80509C00,          // __OSGetSystemTime
    kInsertAlarm = 0x80500E6C,

    // layar
    kRetraceCount = 0x806FB9E0,
    kPreRetrace = 0x806FB9BC,
    kPostRetrace = 0x806FB9B8,
    kRetraceQueue = 0x806FB9C0,
    kFlushFlag = 0x806FB9DC,
    kNextBufAddr = 0x806FB9A8,
    kCurrBufAddr = 0x806FB9A4,

    // grafis
    kBreakPointCB = 0x806FB5D4,
    kDrawDone = 0x806FB5F0,         // byte
    kDrawDoneCB = 0x806FB5F4,
    kFinishQueue = 0x806FB5E8,
    kTokenCB = 0x806FB5F8,

    // suara
    kAXSiap = 0x806FB398,           // __AXOutDspReady
    kAXPB = 0x80661F60,             // __AXPB: larik tetap, 64 voice x 288 byte
    kAntreCampur = 0x806E92E0,      // snddrv + 5936: antrean tidur SNDDRV_thread
    kAuxA = 0x8065A2A0,             // __AXBufferAuxA: 3 giliran x 3 saluran x 96 sampel 32 bit
    kAXOutNewFrame = 0x804618D0,
    kAXOutAiCallback = 0x80461B00,
    kAIDCallback = 0x806FB2F8,
};
