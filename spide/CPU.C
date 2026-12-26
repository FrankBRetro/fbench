/* Which processor: the old CPU.C tries it with instructions in gcc's own assembler syntax, here the system is asked. See PORT.H of SpIDE */
#include <port.h>
#define cpu_probe old_cpu_probe
#include "../cpu.c"
#undef cpu_probe

long cpu_probe(void)
{
    long v;
    return Getcookie(C__CPU, &v) == C_FOUND ? v : 0;
}
