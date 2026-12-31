#pragma once
// Build paths remain literals because libnx calls concatenate ROOT with resource names.
#if defined(FD_TEST) && defined(APPEND_TEST)
#error Select one game profile
#endif
#if !defined(__SWITCH__)
#define ROOT ""
#define WRITE_ROOT ROOT
#elif defined(ESC_ROMFS) && !defined(NO_ROMFS)
#define ROOT "romfs:/"
#ifdef FD_TEST
#define WRITE_ROOT "sdmc:/escnx_fd_progress/"
#else
#define WRITE_ROOT "sdmc:/escnx_app/"
#endif
#define LOCAL_ARCHIVES 1
#elif defined(FD_TEST)
#define ROOT "sdmc:/escnx_fd/"
#define WRITE_ROOT "sdmc:/escnx_fd_progress/"
#define LOCAL_ARCHIVES 1
#elif defined(APPEND_TEST)
#define ROOT "sdmc:/escnx_append_test/"
#define WRITE_ROOT "sdmc:/escnx_append_progress/"
#define LOCAL_ARCHIVES 1
#else
#define WRITE_ROOT "sdmc:/escnx_proc/"
#ifdef SMOKE
#define ROOT "sdmc:/escnx_wipetest_v2/"
#elif defined(FX_PORTABLE)
#define ROOT "sdmc:/escnx_fx93/"
#else
#define ROOT "sdmc:/escnx_voice/"
#endif
#endif
#define APPEND_SCENE 295
#define STRINGIFY_ID_IMPL(x) #x
#define STRINGIFY_ID(x) STRINGIFY_ID_IMPL(x)
enum { APPEND_NODE=49549, APPEND_END=2218, FD_ROUTE_COUNT=3, FD_SCENE_COUNT=83 };
static const unsigned char speaker_actor[]={0,0,1,1,2,2,2,3,3,3,4,4,4,5,5,5,5,6,6,7,7,7,8,8,8,0,0,0,0,0,0,4,7,6,0,0,0,0,0,0,8,2,3,0,0,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const unsigned char fd_speakers[]={0,5,5,4,0,0,0,8,0,0,2,3,3,7,6,6,1,1,0,0,0,8,7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
