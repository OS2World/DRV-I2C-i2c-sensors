/* I2C-SENSORS installer (REXX).  INSTALL [/Y] [target directory]    - see README.md */
call RxFuncAdd 'SysLoadFuncs', 'REXXUTIL', 'SysLoadFuncs'
call SysLoadFuncs

yes = 0
target = ''
args = arg(1)
do i = 1 to words(args)
   w = word(args, i)
   if translate(w) = '/Y' then yes = 1
   else target = w
end

boot = SysBootDrive()
if target = '' then target = boot'\I2CSEN'
parse source . . me
here = left(me, lastpos('\', me) - 1)

if stream(here'\bin\I2CSEN.SYS', 'C', 'QUERY EXISTS') = '' then do
   say 'Cannot find' here'\bin\I2CSEN.SYS - run INSTALL from the unzipped package directory.'
   exit 1
end

say 'DRV-I2C-i2c-sensors 0.1.1 - sensors of the Lenovo Miix 510-12ISK (accelerometer for screen rotation)'
say 'The driver is for the Lenovo Miix 510-12ISK ONLY - it does not check the machine type.'
say ''
say 'This will'
say '  - copy I2CSEN.SYS to' boot'\'
say '  - add the line DEVICE='boot'\I2CSEN.SYS to' boot'\CONFIG.SYS (the old file is saved as CONFIG.SEN)'
say '  - copy MIIXACC.DLL and the test programs to' target
say ''
if \yes then do
   call charout , 'Continue (Y/N)? '
   pull ans
   if left(ans, 1) \= 'Y' then do
      say 'Nothing was changed.'
      exit 2
   end
end

/* files */
call SysMkDir target
'@copy "'here'\bin\I2CSEN.SYS" 'boot'\ > nul'
if rc \= 0 then do; say 'Cannot copy I2CSEN.SYS (rc' rc').'; exit 3; end
list = 'MIIXACC.DLL ACCELTEST.EXE DLLTEST.EXE'
do k = 1 to words(list)
   '@copy "'here'\bin\'word(list, k)'" "'target'\" > nul'
end
'@copy "'here'\README.md" "'target'\" > nul'
'@copy "'here'\COPYING" "'target'\" > nul'
'@copy "'here'\UNINSTALL.CMD" "'target'\" > nul'
say 'Files copied.'

/* CONFIG.SYS */
cfg = boot'\CONFIG.SYS'
found = 0
do while lines(cfg) > 0
   l = linein(cfg)
   if pos('I2CSEN.SYS', translate(l)) > 0 & left(strip(translate(l)), 7) = 'DEVICE=' then found = 1
end
call stream cfg, 'C', 'CLOSE'
if found then
   say 'CONFIG.SYS already loads I2CSEN.SYS - left as it is.'
else do
   '@copy 'cfg boot'\CONFIG.SEN > nul'                  /* always a fresh copy of the file as it is right now */
   call lineout cfg, 'DEVICE='boot'\I2CSEN.SYS'
   call stream cfg, 'C', 'CLOSE'
   say 'Added DEVICE='boot'\I2CSEN.SYS to CONFIG.SYS.'
end

say ''
say 'Done.  Restart the computer.  Then test:   cd' target '  and run   acceltest 40 250'
say '(turn the tablet and watch the rotation value).  The DLL can be loaded with the full path' target'\MIIXACC.DLL.'
say 'If the computer does not start: press Alt+F1 at the boot logo, open a command prompt and run'
say '   copy' boot'\CONFIG.SEN' boot'\CONFIG.SYS'
exit 0
