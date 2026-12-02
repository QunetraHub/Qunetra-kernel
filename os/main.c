	#define QUNETRA_BROWSER
//	#define QUNETRA_MEMORY
//	#define QUNETRA_STRING
//	#define QUNETRA_MOUSE
//	#define QUNETRA_TIMER
//	#define QUNETRA_BITS
//	#define QUNETRA_MATH
	#define QUNETRA_CLI
//	#define QUNETRA_CPU
//	#define QUNETRA_LFB
//	#define QUNETRA_NET
//	#define QUNETRA_FS
#include "qunetra.h" // IWYU pragma: keep

extern void qcp_test();
// Calls functions before the loop
void qunetraStart() {
	addQunetraBaseCommands();
	qcp_test();
}
// The system's main loop passes the currently pressed keyboard key
void qunetraLoop(const char keyPressed) {
	(void)keyPressed;
}
