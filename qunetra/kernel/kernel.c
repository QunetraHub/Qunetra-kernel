/*
 * Copyright (c) 2026 Qunerum
 *
 * This file is part of Qunetra.
 *
 * Qunetra is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Qunetra is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Qunetra. If not, see <https://www.gnu.org/licenses/>.
 */

#include "../drivers/storage/storage.h"
#include "../drivers/net/net.h"
#include "../utility/memory.h"
#include "../utility/string.h"
#include "../utility/types.h"
#include "../drivers/timer.h"
#include "../utility/bits.h"
#include "../utility/math.h"
#include "../utility/cpu.h"
#include "../drivers/lfb.h"
#include "kernel_info.h"
#include "interrupts.h"
#include "keyboard.h"
#include "console.h"
#include "mouse.h"
#include "cli.h"

#define DISTANCE 35
static void prtState(const char* name, const state stat) {
	uint l = strLen(name);
	if (l >= DISTANCE) return;
	const int s =  DISTANCE - l - 6;
	if (0 > s) return;
	kprintf("%q%s", 8, name);
	for (int i = 0; i < s; i++) putChar(' ');
	kprintf("%q[%q%s%q]\n", 4, stat ? 132 : 20, stat ? " OK " : "FAIL", 4);
}
static uint8 getNumLen(uint v) {
	if (v == 0) return 1;
	uint length = 0;
	while (v > 0) {
		length++;
		v /= 10;
	}
	return length;
}
static void prtStateNxN(const char* name, const uint a, const uint b) {
	const state stat = a == b;
	const uint la = getNumLen(a), lb = getNumLen(b),
	l = strLen(name);
	const int s = DISTANCE - l - la - lb - 10;
	if (0 > s) return;
	kprintf("%q%s", 8, name);
	for (int i = 0; i < s; i++) putChar(' ');
	kprintf("%q[%q%d%q/%q%d%q] [%q%s%q]\n", 4, 8, a, 4, 8, b, 4, stat ? 132 : 20, stat ? " OK " : "FAIL", 4);
}
static void prtNxN(const char* name, const uint a, const char x, const uint b) {
	const uint la = getNumLen(a), lb = getNumLen(b),
	l = strLen(name);
	const int s = DISTANCE - l - la - lb - 3;
	if (0 > s) return;
	kprintf("%q%s", 8, name);
	for (int i = 0; i < s; i++) putChar(' ');
	kprintf("%q[%q%d%q%c%q%d%q]\n", 4, 8, a, 4, x, 8, b, 4);
}
static void prtCustom(const char* name, const char* custom) {
	const uint l = strLen(name), la = strLen(custom);
	if (l >= DISTANCE) return;
	const int s =  DISTANCE - l - la - 2;
	if (0 > s) return;
	kprintf("%q%s", 8, name);
	for (int i = 0; i < s; i++) putChar(' ');
	kprintf("%q[%q%s%q]\n", 4, 8, custom, 4);
}
static void prtVal(const char* name, const uint v, const char* type) {
	const uint l = strLen(name), la = getNumLen(v), lb = strLen(type);
	if (l >= DISTANCE) return;
	const int s =  DISTANCE - l - la - lb - 2;
	if (0 > s) return;
	kprintf("%q%s", 8, name);
	for (int i = 0; i < s; i++) putChar(' ');
	kprintf("%q[%q%d%s%q]\n", 4, 8, v, type, 4);
}
static uint64 getSectorSize(const uint64 sectors, const char** memUnit) {
	if      (sectors >= 2199023255552ULL) { *memUnit = " PiB"; return sectors / 2199023255552ULL; }
	else if (sectors >= 2147483648ULL)    { *memUnit = " TiB"; return sectors / 2147483648ULL; }
	else if (sectors >= 2097152ULL)       { *memUnit = " GiB"; return sectors / 2097152ULL; }
	else if (sectors >= 2048ULL)          { *memUnit = " MiB"; return sectors / 2048ULL; }
	else if (sectors >= 2ULL)             { *memUnit = " KiB"; return sectors / 2ULL; }
	else { *memUnit = " B"; return sectors * 512ULL; }
}
static void prtVersion() {
	const uint8 l = 19 - strLen(KERNEL_VERSION_STR), h = l / 2;
	kprintf("%q=-=-=-= ", 4);
	for (uint8 i = 0; i < h; i++) putChar(' ');
	kprintf("%q" KERNEL_VERSION_STR, 13);
	for (uint8 i = 0; i < h; i++) putChar(' ');
	if (l % 2 == 1) putChar(' ');
	kprintf(" %q=-=-=-=\n", 4);
}

extern void qunetraStart();
extern void qunetraLoop(const char keyPressed);
extern void updateWebsite();
extern void drawCursor();

void kernel_main(const uint32 magic, const uint32 addr) {
	if (magic != 0x36d76289) {
		vga("ERROR: Bad Multiboot2 Magic Number!");
		return;
	}
	const state lfb = initLFB(addr), console = initConsole();
	heap_init();
	lfbFill(0);
	kprintf("%q=-=-=-=-=-=-= %qQunetra %q=-=-=-=-=-=-=\n", 4, 13, 4);
	prtVersion();
	prtState("Magic number", true);
	prtState("LFB", lfb);
	prtState("Console", console);
	prtState("CLI", initCLI());
	prtNxN("Screen resolution", getWidth(), 'x', getHeight());
	prtState("Timer", initTimer());
	prtState("Kernel", true);
	kprintf("%q=-= %qInterrupts %q=-=\n", 4, 13, 4);
	prtState("IDT + PIC", initInterrupts());
	prtState("Keyboard", initKeyboard());
	sti();
	const state mouse = initMouse();
	prtState("Mouse", mouse);
	if (mouse) {
		mouseSetBounds(getWidth(), getHeight());
		prtState("Scroll wheel", mouseHasWheel());
	}
	kprintf("%q=-= %qStorage %q=-=\n", 4, 13, 4);
	prtCustom("Controller", initStorage());
	const char* memUnit;
	const uint64 sectors = storageSectors(), diskMem = getSectorSize(sectors, &memUnit);
	prtVal("Sectors", sectors, "");
	prtVal("Disk memory", diskMem, memUnit);
	kprintf("%q=-= %qNetwork %q=-=\n", 4, 13, 4);
	const state net = netInit();
	prtState("e1000", net);
	if (net) prtState("Link", netLinkUp());
	kprintf("%q=-= %qUtility %q=-=\n", 4, 13, 4);
	prtStateNxN("string.h", stringTest(), 23);
	prtStateNxN("memory.h", memoryTest(), 3);
	prtStateNxN("math.h", mathTest(), 11);
	prtStateNxN("bits.h", bitsTest(), 3);
	putChar('\n');
	for (uint8 y = 0; y < 16; y++) {
		for (uint8 x = 0; x < 16; x++) {
			setCharColor(y * 16 + x);
			putChar('\x80');
			putChar('\x80');
		}
		putChar('\n');
	}
	setDrawCursor(true);
	qunetraStart();
	while (true) {
		const char c = keyboardGet();
		setCharCLI(c);
		netPoll();
		updateWebsite();
		qunetraLoop(c);
		drawCursor();
	}
}
