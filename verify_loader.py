"""One-shot Lua loader isolation checks; no game process is used."""
from pathlib import Path
from lupa import LuaRuntime
import json
root=Path(__file__).resolve().parent
source=(root/'package/fd_exit_fix/Scripts/main.lua').read_text()
setup=r'''
logs={};loads=0;initializations=0;status='FD_EXIT_FIX_1 123 abc 1 cloth_status_exit_callback_skipped\n'
available=true;old=false;remove_ok=true;missing=false;invalid=false;error_call=false
print=function(text) logs[#logs+1]=text end
debug.getinfo=function() return {source='@X:\\Mods\\fd_exit_fix\\Scripts\\main.lua'} end
io.open=function(path)
 if not available or (old==false and initializations==0) or missing then return nil end
 return {close=function() end,read=function() return status end}
end
os.remove=function(path) if remove_ok then old=false;available=false;return true end;return nil,'denied' end
package.loadlib=function(path,symbol)
 loads=loads+1;assert(symbol=='fd_exitfix_enable' and path:match('fd_exit_fix.dll$'))
 if invalid then return nil,'missing DLL' end
 return function() initializations=initializations+1;if error_call then error('bad native call') end;available=true end
end
LoopAsync=function() error('unexpected periodic check') end
FindAllOf=function() error('unexpected scan') end
RegisterHook=function() error('unexpected gameplay hook') end
'''
cases={
 'one_startup_call':('', 'assert(loads==1 and initializations==1 and logs[1]:find("armed"))'),
 'native_disabled':("status='FD_EXIT_FIX_1 123 abc 0 unsupported_game_hash\\n'", 'assert(logs[1]:find("DISABLED") and logs[1]:find("unsupported_game_hash"))'),
 'stale_status_removed':('old=true', 'assert(initializations==1 and logs[1]:find("armed"))'),
 'stale_status_not_writable':('old=true;remove_ok=false','assert(loads==0 and initializations==0 and logs[1]:find("DISABLED"))'),
 'native_load_failure':('invalid=true','assert(initializations==0 and logs[1]:find("DISABLED"))'),
 'native_call_failure':('error_call=true','assert(logs[1]:find("DISABLED"))'),
 'missing_status':('missing=true','assert(logs[1]:find("native status missing"))'),
 'invalid_status':("status='FD_EXIT_FIX_1 0 abc 1 good\\n'",'assert(logs[1]:find("native status invalid"))'),
}
passed=[]
for name,(before,after) in cases.items():
    lua=LuaRuntime();lua.execute(setup);lua.execute(before);lua.execute(source);lua.execute(after);passed.append(name)
report={'passed':passed,'count':len(passed),'runtime_verified':False}
(root/'loader-verification.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report))
