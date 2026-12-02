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

#ifndef QUNETRA_H
#define QUNETRA_H

#include "../qunetra/utility/types.h" // IWYU pragma: keep
#include "../qunetra/kernel/console.h" // IWYU pragma: keep
#include "../qunetra/kernel/kernel_info.h" // IWYU pragma: keep

#ifdef QUNETRA_BROWSER
#include "../qunetra/browser/browser.h"
#endif
#ifdef QUNETRA_MEMORY
#include "../qunetra/utility/memory.h"
#endif
#ifdef QUNETRA_STRING
#include "../qunetra/utility/string.h"
#endif
#ifdef QUNETRA_MOUSE
#include "../qunetra/kernel/mouse.h"
#endif
#ifdef QUNETRA_TIMER
#include "../qunetra/drivers/timer.h"
#include "../qunetra/drivers/rtc.h"
#endif
#ifdef QUNETRA_BITS
#include "../qunetra/utility/bits.h"
#endif
#ifdef QUNETRA_MATH
#include "../qunetra/utility/math.h"
#endif
#ifdef QUNETRA_CLI
#include "../qunetra/kernel/cli.h"
#endif
#ifdef QUNETRA_CPU
#include "../qunetra/utility/cpu.h"
#endif
#ifdef QUNETRA_LFB
#include "../qunetra/drivers/lfb.h"
#endif
#ifdef QUNETRA_NET
#include "../qunetra/drivers/net/net.h"
#include "../qunetra/drivers/net/tcp.h"
#include "../qunetra/drivers/net/http.h"
#include "../qunetra/drivers/net/tls.h"
#endif
#ifdef QUNETRA_FS
#include "../qunetra/drivers/storage/storage.h"
#endif

#endif
