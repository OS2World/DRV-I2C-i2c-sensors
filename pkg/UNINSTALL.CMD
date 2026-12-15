/* I2C-SENSORS uninstaller (REXX).  UNINSTALL [/Y] [program directory] */
yes = 0
target = ''
args = arg(1)
do i = 1 to words(args)
   w = word(args, i)
   if translate(w) = '/Y' then yes = 1
   else target = w
end

call RxFuncAdd 'SysLoadFuncs', 'REXXUTIL', 'SysLoadFuncs'
call SysLoadFuncs
boot = SysBootDrive()
parse source . . me
here = left(me, lastpos('\', me) - 1)
if target = '' then do
   if stream(here'\MIIXACC.DLL', 'C', 'QUERY EXISTS') \= '' then target = here
   else target = boot'\I2CSEN'
end

say 'This will remove the I2CSEN.SYS line from' boot'\CONFIG.SYS,' boot'\I2CSEN.SYS and the programs in' target'.'
if \yes then do
   call charout , 'Continue (Y/N)? '
   pull ans
   if left(ans, 1) \= 'Y' then do
      say 'Nothing was changed.'
      exit 2
   end
end

cfg = boot'\CONFIG.SYS'
n = 0; removed = 0
do while lines(cfg) > 0
   l = linein(cfg)
   if pos('I2CSEN.SYS', translate(l)) > 0 & left(strip(translate(l)), 7) = 'DEVICE=' then
      removed = removed + 1
   else do
      n = n + 1
      keep.n = l
   end
end
call stream cfg, 'C', 'CLOSE'
if removed > 0 then do
   new = boot'\CONFIG.NEW'
   '@del' new '2> nul'
   do k = 1 to n
      call lineout new, keep.k
   end
   call stream new, 'C', 'CLOSE'
   '@copy' cfg boot'\CONFIG.UNS > nul'
   '@copy' new cfg '> nul'
   '@del' new
   say 'Removed' removed 'I2CSEN.SYS line(s) from CONFIG.SYS (the previous file is' boot'\CONFIG.UNS).'
end
else say 'CONFIG.SYS had no I2CSEN.SYS line.'

'@del' boot'\I2CSEN.SYS 2> nul'
if stream(boot'\I2CSEN.SYS', 'C', 'QUERY EXISTS') \= '' then say 'I2CSEN.SYS is in use: delete it after the next restart.'
list = 'MIIXACC.DLL ACCELTEST.EXE DLLTEST.EXE README.md COPYING'
do k = 1 to words(list)
   '@del "'target'\'word(list, k)'" 2> nul'
end
say 'Programs removed.  The file UNINSTALL.CMD and the directory' target 'can be deleted by hand.'
exit 0
