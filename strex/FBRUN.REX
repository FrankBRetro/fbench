/* FBRUN.REX - runs Fbench's tests and saves its report.
     RX FBRUN                  the selected tests
     RX FBRUN ALL              all of them
     RX FBRUN LINE BOX         the named tests (see TESTS)            */
parse arg which
options results
signal on syntax
address 'FBENCH.1'
'VERSION'; say result
'RUN' which
say result 'tests have results.'
'REPORT C:\FBENCH.TXT'
if rc = 0 then say 'Report: C:\FBENCH.TXT'
exit 0
syntax:
say 'Fbench (or REXXD) is not running.'
exit 10
