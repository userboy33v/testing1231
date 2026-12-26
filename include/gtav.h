#pragma once
#include <stdint.h>
namespace gtav {
static constexpr uint64_t RVA_RegisterNativeHandler = 0x0305DFE0;
static constexpr uint64_t RVA_NativeRegTable = 0x05D8EBC0;
static constexpr uint64_t RVA_ScrThreadRun = 0x0305B8E0;
static constexpr uint64_t RVA_ScrThreadRunInterp = 0x0305BA00;
static constexpr uint64_t RVA_ActiveThreadGlobal = 0x05D8F3E0;
static constexpr uint64_t RVA_ActiveThreadCtx = 0x05D8F3F0;
static constexpr int64_t TLS_ACTIVE_THREAD_OFF = -0x140;
struct scrThread { void* vtable; uint32_t id; uint32_t _pad0; uint32_t scriptHash; uint32_t _pad1; uint32_t state; };
struct NativeCtx { void* pReturn; uint32_t nArgCount; uint32_t _pad0; void* pArgs;
  uint32_t nDataCount; uint32_t _pad1; uint64_t retBuf[4]; uint64_t argBuf[32]; };
typedef void (*NativeHandler)(NativeCtx*);
enum Control : int {
  CTRL_NEXT_CAMERA=0, CTRL_ATTACK=24, CTRL_AIM=25, CTRL_COVER=44, CTRL_VEH_HANDBRAKE=76,
  CTRL_FRONTEND_DOWN=187, CTRL_FRONTEND_UP=188, CTRL_FRONTEND_LEFT=189, CTRL_FRONTEND_RIGHT=190,
  CTRL_FRONTEND_ACCEPT=201, CTRL_FRONTEND_CANCEL=202, CTRL_FRONTEND_LB=205, CTRL_FRONTEND_RB=206,
  CTRL_FRONTEND_LT=207, CTRL_FRONTEND_RT=208 };
}
