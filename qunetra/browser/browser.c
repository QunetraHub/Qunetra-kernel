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
#include "../utility/string.h"
#include "../kernel/console.h"
#include "../utility/types.h"
#include "../utility/math.h"
#include "../drivers/lfb.h"
#include "../kernel/cli.h"

static uint32 startX = 0, startY = 0, sizeX = 0, sizeY = 0;
void setBrowserWindow(const uint32 posX, const uint32 posY, const uint32 width, const uint32 height) {
	const uint32 w = getWidth(), h = getHeight();
	startX = kclamp64(posX, 1, w);
	startY = kclamp64(posY, 41, h);
	sizeX = kclamp64(width, 192, w);
	sizeY = kclamp64(height, 108, h);
}
void getSiteIndex(const char* qurl, char out[512]) {
	const int status = webOpen("https://raw.githubusercontent.com/QunetraHub/web-registry/main/sites.txt");
	if (status < 0) kprintf("%q[%s%s%s]\n", 20, httpErrorText(status), status == HTTP_ERR_TLS ? ": " : "", status == HTTP_ERR_TLS ? httpErrorDetail() : "");
	else if (status != 200) kprintf("%q[HTTP %d]\n", 20, status);
	else {
		char line[64], author[64], repo[64], branch[64], path[128];
		uint l = 0;
		state ir = false;
		uint8 ad = 0;
		while (webReadLine(line, sizeof(line))) {
			if (ad == 4) break;
			if (ir) {
				switch (ad) {
					case 0: strCopy(author, line); break;
					case 1: strCopy(repo, line); break;
					case 2: strCopy(branch, line); break;
					case 3: strCopy(path, line); break;
				}
				ad++;
				continue;
			}
			if (l % 6) {
				l++;
				continue;
			}
			l++;
			if (strIs(line, qurl)) ir = true;
		}
		l = 0;
		strAddStr(out, 512, &l, "https://raw.githubusercontent.com/");
		strAddStr(out, 512, &l, author);
		strAddChar(out, 512, &l, '/');
		strAddStr(out, 512, &l, repo);
		strAddChar(out, 512, &l, '/');
		strAddStr(out, 512, &l, branch);
		strAddStr(out, 512, &l, path);
		strAddStr(out, 512, &l, "index.qwf");
		if (webError()) kprintf("%q[%s]\n", 20, httpErrorText(webError()));
	}
	webClose();
}
static state opened = false, cs = false, cls = false;
static void closeWebsite() {
	if (opened) {
		opened = false;
		setToDefaultPosition();
		setConsoleState(cs);
		setCLIState(cls);
		webClose();
	}
}
static uint32 webCursorX = 4, webCursorY = 4;
void updateWebsite() {
	//
}
#define wc(cmd) if (strStartWith(line, #cmd ":")) { strShiftLeft(line, sizeof(line), strLen(#cmd) + 1); strTrim(line);
void openWebsite(const char* qurl, const state drawTitle, const state drawBorder) {
	if (opened) return;
	char url[512], line[512];
	getSiteIndex(qurl, url);
	const int status = webOpen(url);
	if (status < 0) kprintf("%q[%s%s%s]\n", 20, httpErrorText(status), status == HTTP_ERR_TLS ? ": " : "", status == HTTP_ERR_TLS ? httpErrorDetail() : "");
	else if (status != 200) kprintf("%q[HTTP %d]\n", 20, status);
	else {
		opened = true;
		cs = getConsoleState();
		setConsoleState(false);
		cls = getCLIState();
		setCLIState(false);
		if (drawTitle) {
			if (drawBorder) {
				drawRect(startX - 1, startY - 21, sizeX + 2, 21, 0xDDDDDD);
				drawRect(startX, startY - 20, sizeX, 20, 0);
			}
			setNewTextPosition(startX + 6, startY - 18);
			kprintf("Test website");
		}
		if (drawBorder) {
			drawRect(startX - 1, startY - 1, sizeX + 2, sizeY + 2, 0xDDDDDD);
			drawRect(startX, startY, sizeX, sizeY, 0);
		}
		// char area[33];
		while (webReadLine(line, sizeof(line))) {
			strTrim(line);
			if (line[0] == '#') continue;
			setNewTextPosition(startX + webCursorX, startY + webCursorY);
			wc(h1)
				setCharSize(1);
				kprintf("%s\n", line);
				webCursorY += 11;
			} else
			wc(h2)
				setCharSize(2);
				kprintf("%s\n", line);
				webCursorY += 22;
			} else
			wc(h3)
				setCharSize(3);
				kprintf("%s\n", line);
				webCursorY += 33;
			} else
			wc(t)
				setCharSize(1);
				kprintf("%s\n", line);
				webCursorY += 11;
			}
		}
	}
	closeWebsite();
}
