#!/bin/bash
# live.sh [file.lua ...]: runs edited Lua of the DLL (src/ui) in the running test client, without a restart. No files:
# presets, menu, options, tester. The files go through Nampower's CustomData folder and !TestHarness's eval.
# It replaces what the DLL ran at login until the next /reload. Changes to C++ still need .scratch/cycle.sh.
cd "$(dirname "$0")/.."; S=.scratch; D=/f/Games/RavenCraft/CustomData
[ $# -eq 0 ] && set -- presets menu options sync tester
bash $S/ev.sh "local T=OwOTails if T then if T.shown then T.Close() end if T.minimap then T.minimap:Hide() T.minimap:SetScript('OnUpdate',nil) end if T.codebox then T.codebox:Hide() end if T.sheet then T.sheet:Hide() end if T.watch then T.watch:UnregisterAllEvents() T.watch:SetScript('OnEvent',nil) end if T.page then for i=table.getn(GameOptions),1,-1 do if GameOptions[i]==T.page then table.remove(GameOptions,i) end end end end for _,n in ipairs({'MinimapButton','SheetButton','Classic','Modern','Barber','Window','Code'}) do setglobal('OwOTails'..n,nil) end if OwOTailsTester then OwOTailsTester:Hide() OwOTailsTester=nil end return 'cleared'"
for n in "$@"; do
  n=$(basename $n .lua); /c/Tools/Lua/luac50.exe -p src/ui/$n.lua || exit 1
  cp src/ui/$n.lua $D/OwOTails_live.lua
  bash $S/ev.sh "local f,e=loadstring(ReadCustomFile('OwOTails_live.lua'),'$n.lua') if not f then return e end local ok,err=pcall(f) return '$n '..(ok and 'ran' or 'FAILED: '..tostring(err))"
done
rm -f $D/OwOTails_live.lua
