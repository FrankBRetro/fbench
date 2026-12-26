; SpIDE form
form setup "Settings" dialog 368 232 open=on_setup_open
label l1 16 18 96 16 "This machine:"
edit name 128 18 224 16 "" max=33 hint="For reports, such as Falcon with 14 MB"
label l2 16 46 96 16 "Each test:"
combo length 128 44 224 20 "Half a second\nA second\n3 seconds"
label l3 16 74 96 16 "GDOS font:"
combo font 128 72 224 20 ""
check ten 16 104 336 16 "All tests ten times, with their swing" hint="Takes long. The result is the average"
check blitter 16 126 336 16 "Use the blitter"
check mouse 16 148 336 16 "The mouse pointer stays visible"
check polite 16 170 336 16 "Stay behind other programs" hint="Tests that need the front window are left out then"
button ok 80 200 88 16 "OK" default close click=on_setup_ok
button cancel 200 200 88 16 "Cancel" cancel close
