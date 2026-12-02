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

#include "../drivers/net/http.h"
#include "../kernel/console.h"
#include "../utility/types.h"

static uint32 borderSX = 0, borderSY = 0, borderEX = 0, borderEY = 0;
void setBrowserBorder(const uint32 startX, const uint32 startY, const uint32 endX, const uint32 endY) {
	borderSX = startX;
	borderSY = startY;
	borderEX = endX;
	borderEY = endY;
}

static void printSink(const uint8* t, const uint16 n) {
	putChar('!');
	putChar(':');
	putChar('\n');
	for (uint16 i = 0; i < n; i++) putChar(t[i]);
	putChar('\n');
	putChar('!');
	putChar(':');
	putChar('\n');
}
void openWebsite(const char* url) {
	httpGetUrl(url, printSink);
}
