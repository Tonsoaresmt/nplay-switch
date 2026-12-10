// Real heartbeat worker/exit wait and catalog handoff; pthreads, simulated HTTP/SDL.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {spawnSync} from 'node:child_process';
import {resolve} from 'node:path';
const read=p=>readFileSync(p,'utf8').replace(/\r\n/g,'\n');
let player=read('source/player.c'),main=read('source/main.c');
if(process.argv.includes('--baseline')){
  const git='C:/Program Files/Git/cmd/git.exe';
  const load=p=>{const r=spawnSync(git,['show',`afc16fb:${p}`],{encoding:'utf8',windowsHide:true});if(r.status)throw Error(r.stderr);return r.stdout.replace(/\r\n/g,'\n');};
  player=load('source/player.c');main=load('source/main.c');
}
const section=(s,a,b)=>{const x=s.indexOf(a),y=s.indexOf(b,x);if(x<0||y<x)throw Error(`Review extraction: ${a}`);return s.slice(x,y);};
mkdirSync('build',{recursive:true});
const typeStart=player.indexOf('typedef struct {\n    int item_id;\n    SDL_atomic_t session_id;');
const typeEnd=player.indexOf('} PlaybackHeartbeat;',typeStart)+'} PlaybackHeartbeat;'.length;
if(typeStart<0||typeEnd<typeStart)throw Error('Review heartbeat type');
writeFileSync('build/episode_handoff_types.inc',player.slice(typeStart,typeEnd));
writeFileSync('build/episode_handoff_worker.inc',section(player,'static int playback_heartbeat_thread(', '\nint player_run('));
const begin=player.lastIndexOf('    if (heartbeat) {');
const end=player.indexOf('\n    if (final_rc < 0)',begin);
if(begin<0||end<begin)throw Error('Review exit wait');
writeFileSync('build/episode_handoff_wait.inc',player.slice(begin,end));
writeFileSync('build/episode_handoff_memory.inc',section(main,'static void playback_memory_leave(void) {','typedef struct { int item_id, saved, completed; }'));
const completionStart=main.indexOf('typedef struct {\n    int item_id, saved;\n    SDL_atomic_t done;');
writeFileSync('build/episode_handoff_completion.inc',completionStart<0?'':
 '#define HAS_COMPLETION_WORKER\n'+main.slice(completionStart,main.indexOf('// HLS pode chegar',completionStart)));
const exe=resolve('build/test_episode_handoff.exe');
let r=spawnSync(process.env.HOST_CC||'gcc',['-std=c11','-Wall','-Wextra','-Werror','-pthread','-Itools/host-stubs','-Iinclude','-Ibuild',
 'tools/episode_handoff_host.c','source/player_sync.c','-o',exe],{encoding:'utf8',windowsHide:true,timeout:30000});
if(r.status!==0)throw Error(r.stderr||r.error?.message);
r=spawnSync(exe,process.argv.includes('--memory-only')?['memory']:[],{encoding:'utf8',windowsHide:true,timeout:15000});
process.stdout.write(r.stdout||'');if(r.status!==0)throw Error(r.stderr||r.error?.message||`exit ${r.status}`);
