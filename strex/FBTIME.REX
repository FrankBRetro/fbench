/* FBTIME.REX - times a piece of REXX with Fbench's clock, ten runs,
   and writes a PDF report.   RX FBTIME */
options results
address 'FBENCH.1'
'FLOW REXX arithmetic, 2000 additions and a SQRT-free square root'
do run = 1 to 10
    'FLOWSTART'
    t = 0
    do i = 1 to 2000; t = t + i; end
    'FLOWSTEP add 2000 numbers'
    x = 2; do 20; x = (x + 2 / x) / 2; end      /* Newton: square root of 2 */
    'FLOWSTEP square root of 2'
    'FLOWSTOP'
    say 'run' run':' result 'ms'
end
'FLOWNOTE sum' t', square root of 2 =' x
'FLOWREPORT C:\FBTIME.PDF'
say 'Report:' result
