#!/bin/bash
# The console has no Unix signals: SDL's pthread thread code masks them in new threads and kills with
# SIGKILL. Compile those parts out under __XSDK__. Run inside the SDL-xsdk copy.
f=src/thread/pthread/SDL_systhread.c
grep -q '__XSDK__' $f && exit 0
# signal list
sed -i 's|^static int sig_list\[\] = {|#ifndef __XSDK__\n&|' $f
sed -i '0,/^};/s|^};|};\n#endif|' $f
# masking in SDL_SYS_SetupThread
sed -i 's|^\tsigset_t mask;|#ifndef __XSDK__\n&|' $f
sed -i 's|^\tpthread_sigmask(SIG_BLOCK, &mask, 0);|&\n#endif|' $f
# SDL_SYS_KillThread
sed -i 's|^\tpthread_kill(thread->handle, SIGKILL);|#ifndef __XSDK__\n&\n#endif|' $f
grep -n -A1 -B1 '__XSDK__\|#endif' $f | head -40
