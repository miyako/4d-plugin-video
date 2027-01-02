// What the 4D adapter needs from the operating system.
#pragma once
#include "../core/Backend.h"
#include "4DPluginAPI.h"

namespace vid::host {
std::shared_ptr<IBackend> createBackend();
void pinModule();  // code stays mapped while an OS callback can still arrive
// The window that receives the surface: NSWindow* on macOS, HWND on Windows. Never derived from a drawing port.
void* window(const PA_PluginProperties&);
void* drawingContext(PA_PluginParameters, const PA_PluginProperties*);  // CGContextRef or HDC of the current event
void fill(void* context, PA_Rect area, PA_Rect port, uint32_t rgb);
void poster(void* context, PA_Rect area, PA_Rect port, const std::string& name);
double scale(void* window);  // area units to surface units
}  // namespace vid::host
