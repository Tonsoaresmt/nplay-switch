// Execute the actual player supervisor; modeled HTTP/pipeline/time, real C logic.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {spawnSync} from 'node:child_process';
import {resolve} from 'node:path';
const read=p=>readFileSync(p,'utf8').replace(/\r\n/g,'\n');
let player=read('source/player.c'),recovery=read('include/player_recovery.h');
if(process.argv.includes('--baseline-064')){
 const old=p=>{const r=spawnSync('C:/Program Files/Git/cmd/git.exe',['show',`0a2fcff:${p}`],{encoding:'utf8',windowsHide:true});if(r.status)throw Error(r.stderr);return r.stdout.replace(/\r\n/g,'\n');};
 player=old('source/player.c');recovery=old('include/player_recovery.h');
}
mkdirSync('build/network-policy',{recursive:true});writeFileSync('build/network-policy/player_recovery.h',recovery);
const begin=player.indexOf('int player_run('),type=player.indexOf('typedef struct {\n    int item_id;\n    SDL_atomic_t session_id;');
const end=player.indexOf('} PlaybackHeartbeat;',type)+'} PlaybackHeartbeat;'.length;
if(begin<0||type<0||end<type)throw Error('Review supervisor extraction');
const api=read('include/api.h'),head=read('include/player.h').replace(/^#pragma once.*$/m,'').replace(/^#include.*$/gm,'');
writeFileSync('build/player_supervisor_types.inc',api.slice(api.indexOf('typedef enum {'),api.indexOf('} PlaybackSource;')+'} PlaybackSource;'.length)+'\n'+head+'\n'+player.slice(type,end));
writeFileSync('build/player_supervisor_function.inc',player.slice(begin));
const exe=resolve('build/test_network_resume.exe');
let r=spawnSync(process.env.HOST_CC||'gcc',['-std=c11','-Wall','-Wextra','-Werror','-DTEST_NETWORK_RECOVERY','-Ibuild/network-policy','-Iinclude','-Ibuild','tools/player_supervisor_host.c','source/player_sync.c','-o',exe],{encoding:'utf8',windowsHide:true,timeout:30000});
if(r.status!==0)throw Error(r.stderr||r.error?.message);
r=spawnSync(exe,[],{encoding:'utf8',windowsHide:true,timeout:10000});process.stdout.write(r.stdout||'');if(r.status!==0)throw Error(r.stderr||r.error?.message||`exit ${r.status}`);
