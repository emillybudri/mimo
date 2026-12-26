// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#pragma once

#import <Cocoa/Cocoa.h>

#include "../app.h"

inline NSString* Ns(const std::wstring& s) { return [NSString stringWithUTF8String:ToUtf8(s).c_str()] ?: @""; }
inline std::wstring Wide(NSString* s) { return s ? FromUtf8(s.UTF8String) : std::wstring(); }

inline NSURL* FileUrl(const std::wstring& path) { return [NSURL fileURLWithPath:Ns(path).stringByExpandingTildeInPath]; }

NSFont* FontFor(const std::wstring& family, float size, int weight, bool italic);

void SetMenuHandler(NSMenu* menu, void (^handler)(UINT cmd));
