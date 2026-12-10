#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
typedef int SDL_Joystick;
typedef int32_t Sint32;
#include "player.h"
#include "player_sync.h"
#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct SDL_Thread { pthread_t id; int (*fn)(void *); void *arg; int heap; };
static pthread_t renderer;
static int frames,pumps,progress_calls,stop_calls,stop_sent,mode;
static Uint32 stop_began,stop_ended;
Uint32 SDL_GetTicks(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (Uint32)(t.tv_sec*1000u+t.tv_nsec/1000000u);}
void SDL_Delay(Uint32 ms){struct timespec t={ms/1000,(long)(ms%1000)*1000000};nanosleep(&t,NULL);}
int SDL_AtomicGet(SDL_atomic_t *a){return __atomic_load_n(&a->value,__ATOMIC_SEQ_CST);}
int SDL_AtomicSet(SDL_atomic_t *a,int n){return __atomic_exchange_n(&a->value,n,__ATOMIC_SEQ_CST);}
int SDL_AtomicCAS(SDL_atomic_t *a,int before,int after){return __atomic_compare_exchange_n(&a->value,&before,after,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);}
void SDL_AtomicLock(int *lock){while(__atomic_exchange_n(lock,1,__ATOMIC_ACQUIRE))sched_yield();}
void SDL_AtomicUnlock(int *lock){__atomic_store_n(lock,0,__ATOMIC_RELEASE);}
void SDL_PumpEvents(void){assert(pthread_equal(renderer,pthread_self()));pumps++;}
void SDL_RenderPresent(SDL_Renderer *r){(void)r;assert(pthread_equal(renderer,pthread_self()));frames++;}
static void pui_draw_loading(SDL_Renderer *r,...){(void)r;assert(pthread_equal(renderer,pthread_self()));}
static void pui_draw_finishing(SDL_Renderer *r,...){(void)r;assert(pthread_equal(renderer,pthread_self()));}
static void diag_player_event(const char *a,const char *b,const char *f,...){(void)a;(void)b;(void)f;}
void SDL_WaitThread(SDL_Thread *t,int *status){(void)status;assert(!pthread_join(t->id,NULL));if(t->heap)free(t);}
#include "episode_handoff_types.inc"
#include "episode_handoff_worker.inc"
static void *thread_main(void *arg){SDL_Thread*t=arg;t->fn(t->arg);return NULL;}
static int thread_oom;
SDL_Thread *SDL_CreateThread(int (*fn)(void *),const char *name,void *arg){
    (void)name;if(thread_oom)return NULL;
    SDL_Thread*t=malloc(sizeof(*t));assert(t);t->fn=fn;t->arg=arg;t->heap=1;
    assert(!pthread_create(&t->id,NULL,thread_main,t));return t;
}
static void *gRen;
static int completion_calls,completion_result;
int api_mark_watched(int id){
    assert(id==42&&!pthread_equal(renderer,pthread_self()));completion_calls++;
    SDL_Delay(80);return completion_result;
}
#include "episode_handoff_completion.inc"
static void wait_for_exit(PlaybackHeartbeat initial){
    PlaybackHeartbeat hb=initial;
    SDL_Thread thread={.fn=playback_heartbeat_thread,.arg=&hb},*heartbeat=&thread;
    SDL_Renderer *ren=NULL; PlayerRequest request_value={.title="Episode fixture"},*request=&request_value;
    // Kept usable against the historical inline wait without UI calls.
    (void)ren;(void)request;(void)pui_draw_loading;(void)pui_draw_finishing;
    assert(!pthread_create(&thread.id,NULL,thread_main,&thread));
#include "episode_handoff_wait.inc"
    assert(SDL_AtomicGet(&hb.finished));
}
static int progress(int item,int pos,int duration,SDL_atomic_t *cancel,void *u){
    (void)u;assert(item==42&&pos==1799&&duration==1800);progress_calls++;
    if(mode==1||mode==3)while(!SDL_AtomicGet(cancel))SDL_Delay(5);
    return SDL_AtomicGet(cancel)?-1:0;
}
static int stop(int item,int sid,SDL_atomic_t *cancel,void *u){
    (void)u;assert(item==42&&sid==77);stop_calls++;
    stop_began=SDL_GetTicks();
    if(!SDL_AtomicGet(cancel))stop_sent++;
    if(mode==2||mode==3)while(!SDL_AtomicGet(cancel))SDL_Delay(5);
    else SDL_Delay(10);
    stop_ended=SDL_GetTicks();return SDL_AtomicGet(cancel)?-1:0;
}
static int g_playback_chain,g_tab,cover_resumes,landing_loads;
static void *g_land;
#define TAB_SAGAS 3
static void cover_resume_after_playback(void){cover_resumes++;}
static void load_landing(int tab){(void)tab;landing_loads++;}
#include "episode_handoff_memory.inc"
static int test_memory(void){
    for(int i=0;i<100;i++){
        g_playback_chain=1;playback_memory_leave();
        if(cover_resumes||landing_loads){fputs("FAIL: background covers/catalog resumed between episodes\n",stderr);return 1;}
    }
    g_playback_chain=0;playback_memory_leave();assert(cover_resumes==1&&landing_loads==1);
    return 0;
}
int main(int argc,char **argv){
    if(argc>1&&!strcmp(argv[1],"memory"))return test_memory();
    renderer=pthread_self();
#ifdef HAS_COMPLETION_WORKER
    for(int failure=0;failure<2;failure++){
        completion_calls=frames=pumps=0;completion_result=failure?-1:0;
        assert(mark_watched_with_animation(42)==!failure);
        assert(completion_calls==1&&frames>=3&&pumps>=3);
    }
    thread_oom=1;completion_calls=0;assert(!mark_watched_with_animation(42)&&!completion_calls);thread_oom=0;
#else
    (void)gRen;(void)api_mark_watched;
#endif
    for(mode=0;mode<4;mode++){
        PlaybackHeartbeat hb={0};hb.item_id=42;hb.session_id.value=77;
        hb.current_pos.value=1799;hb.duration.value=1800;hb.final_progress.value=1;
        hb.progress_cb=progress;hb.stop_cb=stop;
        frames=pumps=progress_calls=stop_calls=stop_sent=0;
        Uint32 began=SDL_GetTicks();wait_for_exit(hb);Uint32 elapsed=SDL_GetTicks()-began;
        assert(progress_calls==1&&stop_calls==1);
        if(!stop_sent){fprintf(stderr,"FAIL: cancelled final progress suppressed exact session STOP (mode=%d)\n",mode);return 1;}
        if(mode==1||mode==3)assert(stop_began-began>=PLAYER_SYNC_EXIT_GRACE_MS&&stop_began-began<2400);
        if(mode==2||mode==3)assert(stop_ended-stop_began>=PLAYER_SYNC_EXIT_GRACE_MS&&stop_ended-stop_began<2400);
        assert(elapsed<4000);
        if(mode)assert(frames>20&&pumps>20);
    }
    PlaybackHeartbeat hb={0};hb.item_id=42;hb.final_progress.value=1;
    hb.current_pos.value=1799;hb.duration.value=1800;hb.progress_cb=progress;mode=0;
    stop_calls=0;wait_for_exit(hb);assert(!stop_calls); // No fabricated SID.
    if(test_memory())return 1;
    puts("PASS episode handoff: actual worker/exit wait, pthread join, slow progress, slow STOP, independent cancellation/budgets, rendering, exact SID/no SID; cover/catalog stay asleep for 100 handoffs. HTTP/SDL simulated; no console.");
    return 0;
}
