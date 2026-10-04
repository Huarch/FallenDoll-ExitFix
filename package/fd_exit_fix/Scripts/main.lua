-- FDExitFix v1.0. One startup call; no timers, scans or gameplay hooks.
local function log(message) print('[FD-ExitFix] '..message..'\n') end
local source=debug.getinfo(1,'S').source:gsub('^@','')
local directory=source:match('^(.*[/\\])')
if not directory or type(package)~='table' or type(package.loadlib)~='function' then
    log('DISABLED: native loading unavailable');return
end
local status_path=directory..'exit-fix-status.txt'
local old=io.open(status_path,'rb')
if old then
    old:close()
    local removed,problem=os.remove(status_path)
    if not removed then log('DISABLED: stale status removal failed: '..tostring(problem));return end
end
local okay,initialize,problem=pcall(package.loadlib,directory..'fd_exit_fix.dll','fd_exitfix_enable')
if not okay or type(initialize)~='function' then
    log('DISABLED: native load failed: '..tostring(okay and problem or initialize));return
end
okay,problem=pcall(initialize)
if not okay then log('DISABLED: native initialize failed: '..tostring(problem));return end
local stream=io.open(status_path,'rb')
if not stream then log('DISABLED: native status missing');return end
local data=stream:read('*a');stream:close()
local pid,created,ready,reason=(data or ''):match('^FD_EXIT_FIX_1 (%d+) (%x+) ([01]) ([%w_]+)%s*$')
if not pid or tonumber(pid)<1 then log('DISABLED: native status invalid');return end
if ready~='1' then log('DISABLED: '..reason);return end
log('v1.0 armed: ph.Cloth.Status exit cleanup only; pid='..pid)
