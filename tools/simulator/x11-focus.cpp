// Xvfb has no window manager to honor EWMH activation requests. Host adapter only.
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <cstdio>
void FocusNativeWindow(int id)
{
  if(auto display = XOpenDisplay(nullptr))
  {
    XSetInputFocus(display, static_cast<Window>(id), RevertToParent, CurrentTime);
    XFlush(display);
    XCloseDisplay(display);
    std::printf("[LANG-TEST][FOCUS] simulator-X11-native-activation window=%d\n", id);
  }
}

// Keep the requested TV coordinates on desktops that add/reposition window frames.
void PlaceNativeWindow(int id, int x, int y, int width, int height)
{
  if(auto display = XOpenDisplay(nullptr))
  {
    const auto window = static_cast<Window>(id);
    // Keep both halves in one canvas, offset by desktop panels/docks if present.
    // Xvfb has no work-area property and retains the exact (0,0)/(960,0) positions.
    Atom           actualType{};
    int            actualFormat{};
    unsigned long  items{}, remaining{};
    unsigned char* property{};
    const auto     workArea = XInternAtom(display, "_NET_WORKAREA", True);
    if(workArea && XGetWindowProperty(display, DefaultRootWindow(display), workArea, 0, 4, False, XA_CARDINAL,
                                      &actualType, &actualFormat, &items, &remaining, &property) == Success)
    {
      if(actualFormat == 32 && items >= 4 && property)
      {
        const auto* area = reinterpret_cast<unsigned long*>(property);
        x += static_cast<int>(area[0]);
        y += static_cast<int>(area[1]);
      }
      if(property)
      {
        XFree(property);
      }
    }

    const auto    motif = XInternAtom(display, "_MOTIF_WM_HINTS", False);
    unsigned long hints[5]{2, 0, 0, 0, 0}; // Decorations flag, no decorations.
    XChangeProperty(display, window, motif, motif, 32, PropModeReplace, reinterpret_cast<unsigned char*>(hints), 5);
    XSizeHints size{};
    size.flags       = USPosition | USSize | PWinGravity;
    size.x           = x;
    size.y           = y;
    size.width       = width;
    size.height      = height;
    size.win_gravity = StaticGravity;
    XSetWMNormalHints(display, window, &size);
    XMoveResizeWindow(display, window, x, y, width, height);
    XFlush(display);
    XCloseDisplay(display);
  }
}
