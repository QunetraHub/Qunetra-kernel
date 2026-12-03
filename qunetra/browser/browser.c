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
#include "../utility/string.h"
#include "../utility/types.h"
#include "../drivers/lfb.h"

static uint32 startX = 0, startY = 0, sizeX = 0, sizeY = 0;
void setBrowserWindow(const uint32 posX, const uint32 posY, const uint32 width, const uint32 height) {
	startX = posX;
	startY = posY;
	sizeX = width;
	sizeY = height;
	drawRect(posX, posY, width, height, 0x99FF33);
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
void openWebsite(const char* qurl) {
	char url[512];
	getSiteIndex(qurl, url);
	const int status = webOpen(url);
	if (status < 0) kprintf("%q[%s%s%s]\n", 20, httpErrorText(status), status == HTTP_ERR_TLS ? ": " : "", status == HTTP_ERR_TLS ? httpErrorDetail() : "");
	else if (status != 200) kprintf("%q[HTTP %d]\n", 20, status);
	else {
		char line[512];
		while (webReadLine(line, sizeof(line))) {
			kprintf("%s\n", line);
		}
	}
}
