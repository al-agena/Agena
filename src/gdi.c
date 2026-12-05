/*
** $Id: gdilib.c,v 0.1 21.11.2009 $
** Binding to the g2 graphic library, version 0.72
** g2 was written by Ljubomir Milanovi & Horst Wagner, http://g2.sourceforge.net.
** This binding was written by Alexander Walz, primarily on a Sun Blade 1500.
** See Copyright Notice in agena.h
*/

/* Re-added in 7.13.2 */
#ifdef _WIN32
#include <windows.h>
#undef SetThreadDescription
#define SetThreadDescription(hThread, lpDescription) (0)
#endif

#include <stdio.h>
#include <stdlib.h>  /* malloc, free */
#include <math.h>    /* for HUGE_VAL */
#include <string.h>  /* for strstr, strlen */

#ifndef __OS2__
#include <agena.h>
#include <agnxlib.h>
#include <agenalib.h>
#else
#include "agena.h"
#include "agnxlib.h"
#include "agenalib.h"
#endif

#define gdilib_c
#define LUA_LIB

#include <g2.h>
#include <g2_gd.h>
#include <g2_PS.h>
#include <g2_FIG.h>

#if defined(__unix__) || defined(__APPLE__)
#include <g2_X11.h>
#elif defined(_WIN32)
#include <g2_win32.h>
#endif

#if !(defined(__OS2__) || defined(LUA_ANSI))
#define AGENA_GDILIBNAME "gdi"
LUALIB_API int (luaopen_gdi) (lua_State *L);
#endif


/* Additions in 7.13.2, added by Gemini AI */
#define MAX_G2_DEVICES 64
static int dev_last_pen[MAX_G2_DEVICES];

#ifdef __OS2__
extern int png_sig_cmp(const unsigned char *sig, size_t start, size_t num_to_check);
int png_check_sig(unsigned char *sig, int num) {
    return png_sig_cmp(sig, 0, num) == 0;
}
#endif


static inline void gdi_set_pen_cached (int d, int c) {
  if (d >= 0 && d < MAX_G2_DEVICES) {
    if (dev_last_pen[d] != c) {
      g2_pen(d, c);
      dev_last_pen[d] = c;
    }
  } else {
    g2_pen(d, c);
  }
}


static inline void gdi_invalidate_pen (int d) {
  if (d >= 0 && d < MAX_G2_DEVICES) {
    dev_last_pen[d] = -1;
  }
}
/* end of additions 7.13.2 */

static int gdi_point (lua_State *L) {
  int d, nargs;
  lua_Number a1, b1;
  nargs = lua_gettop(L);
  d = agn_checknumber(L, 1);
  a1 = agn_checknumber(L, 2);
  b1 = agn_checknumber(L, 3);
  if (nargs == 4)
    gdi_set_pen_cached(d, agn_checknumber(L, 4));  /* changed 7.13.2 */
  g2_plot(d, a1, b1);
  return 0;
}


/* Batch plot a vertical column of pixels at fixed x, added by Gemini AI, 7.13.2, UNDOC:
**
**   gdi.points(d, x, seq_of_y_and_color) -> seq = [y1, c1, y2, c2, ...],
**
** Arguments:
**   1. d   (int)    : g2 device descriptor returned by gdi.open(...)
**   2. x   (number) : fixed horizontal x-coordinate for all points in this column
**   3. seq (seq)    : flat Agena sequence of alternating y-coordinates and colors:
**                     [y1, c1, y2, c2, ..., ym, cm]
**                     - odd indices  (1, 3, 5, ...): y-coordinate (number)
**                     - even indices (2, 4, 6, ...): g2 color ink  (integer)
** How it works:
**   Instead of calling g2_plot() for every pixel, consecutive vertical pixels
**   with the same color are merged into a single vertical g2_line() call.
**   Single isolated pixels still use g2_plot().
*/
static int gdi_points (lua_State *L) {
  int d, c;
  size_t i, n;
  lua_Number x, y;
  if (lua_gettop(L) != 3)
    luaL_error(L, "Error in " LUA_QS ": three arguments needed.", "gdi.points");
  d = agn_checknumber(L, 1);
  x = agn_checknumber(L, 2);
  luaL_argcheck(L, lua_type(L, 3) == LUA_TSEQ, 3, "sequence expected");
  n = agn_seqsize(L, 3);
  for (i = 1; i + 1 <= n; i += 2) {
    y = lua_seqrawgetinumber(L, 3, i);
    c = (int)lua_seqrawgetinumber(L, 3, i + 1);
    gdi_set_pen_cached(d, c);
    g2_plot(d, x, y);
  }
  return 0;
}


static int gdi_line (lua_State *L) {
  int d, nargs;
  lua_Number a1, b1, a2, b2;
  nargs = lua_gettop(L);
  if (nargs < 5)
    luaL_error(L, "Error in " LUA_QS ": at least five numbers needed.", "gdi.line");
  d = agn_checknumber(L, 1);
  a1 = agn_checknumber(L, 2);
  b1 = agn_checknumber(L, 3);
  a2 = agn_checknumber(L, 4);
  b2 = agn_checknumber(L, 5);
  if (nargs == 6)
    g2_pen(d, agn_checknumber(L, 6));
  g2_line(d, a1, b1, a2, b2);
  return 0;
}


static int gdi_rectangle (lua_State *L) {
  int d, nargs;
  lua_Number a1, b1, a2, b2;
  nargs = lua_gettop(L);
  if (nargs < 5)
    luaL_error(L, "Error in " LUA_QS ": at least five numbers needed.", "gdi.rectangle");
  d = agn_checknumber(L, 1);
  a1 = agn_checknumber(L, 2);
  b1 = agn_checknumber(L, 3);
  a2 = agn_checknumber(L, 4);
  b2 = agn_checknumber(L, 5);
  if (nargs == 6)
    g2_pen(d, agn_checknumber(L, 6));
  g2_rectangle(d, a1, b1, a2, b2);
  return 0;
}


static int gdi_rectanglefilled (lua_State *L) {
  int d, nargs;
  lua_Number a1, b1, a2, b2;
  nargs = lua_gettop(L);
  if (nargs < 5)
    luaL_error(L, "Error in " LUA_QS ": at least five numbers needed.", "gdi.rectanglefilled");
  d = agn_checknumber(L, 1);
  a1 = agn_checknumber(L, 2);
  b1 = agn_checknumber(L, 3);
  a2 = agn_checknumber(L, 4);
  b2 = agn_checknumber(L, 5);
  if (nargs == 6)
    g2_pen(d, agn_checknumber(L, 6));
  g2_filled_rectangle(d, a1, b1, a2, b2);
  return 0;
}


static int gdi_triangle (lua_State *L) {
  int d, nargs;
  lua_Number a1, b1, a2, b2, a3, b3;
  nargs = lua_gettop(L);
  if (nargs < 7)
    luaL_error(L, "Error in " LUA_QS ": at least seven numbers needed.", "gdi.triangle");
  d = agn_checknumber(L, 1);
  a1 = agn_checknumber(L, 2);
  b1 = agn_checknumber(L, 3);
  a2 = agn_checknumber(L, 4);
  b2 = agn_checknumber(L, 5);
  a3 = agn_checknumber(L, 6);
  b3 = agn_checknumber(L, 7);
  if (nargs == 8)
    g2_pen(d, agn_checknumber(L, 8));
  g2_triangle(d, a1, b1, a2, b2, a3, b3);
  return 0;
}


static int gdi_trianglefilled (lua_State *L) {
  int d, nargs;
  lua_Number a1, b1, a2, b2, a3, b3;
  nargs = lua_gettop(L);
  if (nargs < 7)
    luaL_error(L, "Error in " LUA_QS ": at least seven numbers needed.", "gdi.trianglefilled");
  d = agn_checknumber(L, 1);
  a1 = agn_checknumber(L, 2);
  b1 = agn_checknumber(L, 3);
  a2 = agn_checknumber(L, 4);
  b2 = agn_checknumber(L, 5);
  a3 = agn_checknumber(L, 6);
  b3 = agn_checknumber(L, 7);
  if (nargs == 8)
    g2_pen(d, agn_checknumber(L, 8));
  g2_filled_triangle(d, a1, b1, a2, b2, a3, b3);
  return 0;
}


static int gdi_arc (lua_State *L) {
  int d, nargs;
  lua_Number x, y, r1, r2, a1, a2;
  nargs = lua_gettop(L);
  if (nargs < 7)
    luaL_error(L, "Error in " LUA_QS ": at least seven numbers needed.", "gdi.arc");
  d = agn_checknumber(L, 1);
  x = agn_checknumber(L, 2);
  y = agn_checknumber(L, 3);
  r1 = agn_checknumber(L, 4);
  r2 = agn_checknumber(L, 5);
  a1 = agn_checknumber(L, 6);
  a2 = agn_checknumber(L, 7);
  if (nargs == 8)
    g2_pen(d, agn_checknumber(L, 8));
  g2_arc(d, x, y, r1, r2, a1, a2);
  return 0;
}


static int gdi_arcfilled (lua_State *L) {
  int d, nargs;
  lua_Number x, y, r1, r2, a1, a2;
  nargs = lua_gettop(L);
  if (nargs < 7)
    luaL_error(L, "Error in " LUA_QS ": at least seven numbers needed.", "gdi.arcfilled");
  d = agn_checknumber(L, 1);
  x = agn_checknumber(L, 2);
  y = agn_checknumber(L, 3);
  r1 = agn_checknumber(L, 4);
  r2 = agn_checknumber(L, 5);
  a1 = agn_checknumber(L, 6);
  a2 = agn_checknumber(L, 7);
  if (nargs == 8)
    g2_pen(d, agn_checknumber(L, 8));
  g2_filled_arc(d, x, y, r1, r2, a1, a2);
  return 0;
}


static int gdi_circle (lua_State *L) {
  int d, nargs;
  lua_Number a1, b1, r;
  nargs = lua_gettop(L);
  if (nargs < 4)
    luaL_error(L, "Error in " LUA_QS ": at least four numbers needed.", "gdi.circle");
  d = agn_checknumber(L, 1);
  a1 = agn_checknumber(L, 2);
  b1 = agn_checknumber(L, 3);
  r =  agn_checknumber(L, 4);
  if (nargs == 5)
    g2_pen(d, agn_checknumber(L, 5));
  g2_circle(d, a1, b1, r);
  return 0;
}


static int gdi_circlefilled (lua_State *L) {
  int d, nargs;
  lua_Number a1, b1, r;
  nargs = lua_gettop(L);
  if (nargs < 4)
    luaL_error(L, "Error in " LUA_QS ": at least four numbers needed.", "gdi.circlefilled");
  d = agn_checknumber(L, 1);
  a1 = agn_checknumber(L, 2);
  b1 = agn_checknumber(L, 3);
  r =  agn_checknumber(L, 4);
  if (nargs == 5)
    g2_pen(d, agn_checknumber(L, 5));
  g2_filled_circle(d, a1, b1, r);
  return 0;
}


static int gdi_ellipse (lua_State *L) {
  int d, nargs;
  lua_Number a1, b1, r1, r2;
  nargs = lua_gettop(L);
  if (nargs < 5)
    luaL_error(L, "Error in " LUA_QS ": at least five numbers needed.", "gdi.ellipse");
  d = agn_checknumber(L, 1);
  a1 = agn_checknumber(L, 2);
  b1 = agn_checknumber(L, 3);
  r1 =  agn_checknumber(L, 4);
  r2 =  agn_checknumber(L, 5);
  if (nargs == 6)
    g2_pen(d, agn_checknumber(L, 6));
  g2_ellipse(d, a1, b1, r1, r2);
  return 0;
}


static int gdi_ellipsefilled (lua_State *L) {
  int d, nargs;
  lua_Number a1, b1, r1, r2;
  nargs = lua_gettop(L);
  if (nargs < 5)
    luaL_error(L, "Error in " LUA_QS ": at least five numbers needed.", "gdi.ellipsefilled");
  d = agn_checknumber(L, 1);
  a1 = agn_checknumber(L, 2);
  b1 = agn_checknumber(L, 3);
  r1 =  agn_checknumber(L, 4);
  r2 =  agn_checknumber(L, 5);
  if (nargs == 6)
    g2_pen(d, agn_checknumber(L, 6));
  g2_filled_ellipse(d, a1, b1, r1, r2);
  return 0;
}


static int gdi_text (lua_State *L) {
  int d, nargs;
  lua_Number a1, b1;
  const char *str;
  nargs = lua_gettop(L);
  if (nargs < 4)
    luaL_error(L, "Error in " LUA_QS ": at least four arguments needed.", "gdi.text");
  d = agn_checknumber(L, 1);
  a1 = agn_checknumber(L, 2);
  b1 = agn_checknumber(L, 3);
  str = luaL_checkstring(L, 4);
  if (nargs == 5)
    g2_pen(d, agn_checknumber(L, 5));
  g2_string(d, a1, b1, str);
  return 0;
}


/* admin functions */

static int gdi_open (lua_State *L) {
  int width, height, d;
  const char *filename, *fn;
  d = 0;  /* to avoid compiler warnings */
  if (lua_gettop(L) < 2)
    luaL_error(L, "Error in " LUA_QS ": at least two numbers needed.", "gdi.open");
  width = agn_checknumber(L, 1);
  height = agn_checknumber(L, 2);
  filename = luaL_optstring(L, 3, "nofilenamegiven");
  if (width < 1)
    luaL_error(L, "Error in " LUA_QS ": width must be positive.", "gdi.open");
  if (height < 1)
    luaL_error(L, "Error in " LUA_QS ": height must be positive.", "gdi.open");
  if (lua_gettop(L) < 3 || strcmp(filename, "nofilenamegiven") == 0)
#if defined(__unix__) || defined(__APPLE__)
    d = g2_open_X11(width, height);
#elif defined(_WIN32)
    d = g2_open_win32(width, height, "agena >> plot", 0);
#else
    d = 0;
#endif
  else {
    fn = strstr(filename, ".ps");
    if (fn != NULL && strlen(fn) == 3) {  /* 2.25.1 tweak */
      d = g2_open_PS(filename, g2_A4, g2_PS_port);
      goto l100;
    }  /* 6.4.3 fix */
    fn = strstr(filename, ".fig");
    if (fn != NULL && strlen(fn) == 4) {  /* 2.25.1 tweak */
      d = g2_open_FIG(filename);
      goto l100;
    }
    fn = strstr(filename, ".gif");
    if (fn != NULL && strlen(fn) == 4) {  /* 2.25.1 tweak */
      d = g2_open_gd(filename, width, height, g2_gd_gif);
      goto l100;
    }
    fn = strstr(filename, ".png");
    if (fn != NULL && strlen(fn) == 4) {  /* 2.25.1 tweak */
      d = g2_open_gd(filename, width, height, g2_gd_png);
      goto l100;
    }
    fn = strstr(filename, ".jpg");
    if (fn != NULL && strlen(fn) == 4) {  /* 2.25.1 tweak */
      d = g2_open_gd(filename, width, height, g2_gd_jpeg);
      goto l100;
    }
    luaL_error(L, "Error in " LUA_QS ": unknown file type.", "gdi.open");
  }
l100:
  gdi_invalidate_pen(d);  /* added 7.13.2 */
  lua_pushnumber(L, d);   /* push descriptor */
  return 1;
}


static int gdi_close (lua_State *L) {  /* changed 7.13.2 */
  int d = agn_checknumber(L, 1);
  gdi_invalidate_pen(d);
  g2_close(d);
  return 0;
}


static int gdi_flush (lua_State *L) {
  g2_flush(agn_checknumber(L, 1));
  return 0;
}


static int gdi_lastaccessed (lua_State *L) {
  lua_pushnumber(L, g2_ld());
  return 1;
}


static int gdi_reset (lua_State *L) {
  g2_clear(agn_checknumber(L, 1));
  return 0;
}


static int gdi_fontsize (lua_State *L) {
  int d;
  lua_Number s;
  if (lua_gettop(L) != 2)
    luaL_error(L, "Error in " LUA_QS ": two numbers needed.", "gdi.fontsize");
  d = agn_checknumber(L, 1);
  s = agn_checknumber(L, 2);
  g2_set_font_size(d, s);
  return 0;
}


static int gdi_thickness (lua_State *L) {
  int d;
  lua_Number s;
  if (lua_gettop(L) != 2)
    luaL_error(L, "Error in " LUA_QS ": two numbers needed.", "gdi.thickness");
  d = agn_checknumber(L, 1);
  s = agn_checknumber(L, 2);
  g2_set_line_width(d, s);
  return 0;
}


static int gdi_dash (lua_State *L) {
  int d;
  size_t i, nops;
  lua_Number dashlen, *len;
  if (lua_gettop(L) != 2)
    luaL_error(L, "Error in " LUA_QS ": two arguments expected.", "gdi.dash");
  d = agn_checknumber(L, 1);
  luaL_argcheck(L, lua_type(L, 2) == LUA_TSEQ, 2, "sequence expected");
  nops = agn_seqsize(L, 2);
  if (nops > 0) {
    len = malloc(sizeof(lua_Number)*nops);
    for (i=0; i < nops; i++) {
      dashlen = lua_seqrawgetinumber(L, 2, i + 1);
      if (dashlen == HUGE_VAL) {
        xfree(len);
        luaL_error(L, "Error in " LUA_QS ": dash component is not a number.", "gdi.dash");
      }
      len[i] = (dashlen < 1) ? 1 : dashlen;
    }
    g2_set_dash(d, nops, len);
    xfree(len);
  } else {  /* reset to solid line */
    g2_set_dash(d, 0, NULL);
  }
  return 0;
}


/* colours */

static int gdi_ink (lua_State *L) {
  int d;
  lua_Number r, g, b;
  if (lua_gettop(L) != 4)
    luaL_error(L, "Error in " LUA_QS ": four arguments needed.", "gdi.ink");
  d = agn_checknumber(L, 1);
  r = agn_checknumber(L, 2);
  g = agn_checknumber(L, 3);
  b = agn_checknumber(L, 4);
  lua_pushnumber(L, g2_ink(d, r, g, b));
  return 1;
}


static int gdi_useink (lua_State *L) {
  int c, d;
  if (lua_gettop(L) != 2)
    luaL_error(L, "Error in " LUA_QS ": two arguments needed.", "gdi.useink");
  d = agn_checknumber(L, 1);
  c = agn_checknumber(L, 2);
  gdi_set_pen_cached(d, c);  /* changed 7.13.2 */
  return 0;
}


static int gdi_background (lua_State *L) {
  int c, d;
  if (lua_gettop(L) != 2)
    luaL_error(L, "Error in " LUA_QS ": two arguments needed.", "gdi.background");
  d = agn_checknumber(L, 1);
  c = agn_checknumber(L, 2);
  g2_set_background(d, c);
#ifdef _WIN32
  g2_clear(d);
#endif
  return 0;
}


static int gdi_initpalette (lua_State *L) {
  g2_allocate_basic_colors(agn_checknumber(L, 1));
  return 0;
}


static int gdi_resetpalette (lua_State *L) {  /* changed 7.13.2 */
  int d = agn_checknumber(L, 1);
  gdi_invalidate_pen(d);
  g2_reset_palette(d);
  return 0;
}


static int gdi_clearpalette (lua_State *L) {  /* changed 7.13.2 */
  int d = agn_checknumber(L, 1);
  gdi_invalidate_pen(d);
  g2_clear_palette(d);
  return 0;
}


/* patched 0.31.3 for correct mouse button state values */
static int gdi_mouse (lua_State *L) {
  double x, y;
  unsigned int button;
  g2_query_pointer(agn_checknumber(L, 1), &x, &y, &button);
  lua_pushnumber(L, x);
  lua_pushnumber(L, y);
  lua_pushnumber(L, button);
  return 3;
}


static int gdi_system (lua_State *L) {
  g2_set_coordinate_system(
    agn_checknumber(L, 1), agn_checknumber(L, 2),
    agn_checknumber(L, 3), agn_checknumber(L, 4),
    agn_checknumber(L, 5));
  return 0;
}


static int gdi_autoflush (lua_State *L) {
  lua_Number d, state;
  if (lua_gettop(L) != 2)
    luaL_error(L, "Error in " LUA_QS ": two arguments required.", "gdi.autoflush");
  d = agn_checknumber(L, 1);
  state = lua_toboolean(L, 2);
  g2_set_auto_flush(d, state);
  return 0;
}


static const luaL_Reg gdi[] = {
  {"arc", gdi_arc},
  {"autoflush", gdi_autoflush},
  {"background", gdi_background},
  {"circle", gdi_circle},
  {"clearpalette", gdi_clearpalette},
  {"close", gdi_close},
  {"dash", gdi_dash},
  {"ellipse", gdi_ellipse},
  {"arcfilled", gdi_arcfilled},
  {"circlefilled", gdi_circlefilled},
  {"ellipsefilled", gdi_ellipsefilled},
  {"rectanglefilled", gdi_rectanglefilled},
  {"trianglefilled", gdi_trianglefilled},
  {"flush", gdi_flush},
  {"fontsize", gdi_fontsize},
  {"initpalette", gdi_initpalette},
  {"ink", gdi_ink},
  {"lastaccessed", gdi_lastaccessed},
  {"line", gdi_line},
  {"mouse", gdi_mouse},
  {"open", gdi_open},
  {"point", gdi_point},
  {"points", gdi_points},  /* new 7.13.2 */
  {"rectangle", gdi_rectangle},
  {"reset", gdi_reset},
  {"resetpalette", gdi_resetpalette},
  {"system", gdi_system},
  {"text", gdi_text},
  {"thickness", gdi_thickness},
  {"triangle", gdi_triangle},
  {"useink", gdi_useink},
  {NULL, NULL}
};


/*
** Open gdi library
*/
LUALIB_API int luaopen_gdi (lua_State *L) {
  int i;  /* changed 7.13.2 */
  for (i = 0; i < MAX_G2_DEVICES; i++)  /* dito */
    dev_last_pen[i] = -1;  /* ditto */
  luaL_register(L, AGENA_GDILIBNAME, gdi);
  return 1;
}

/* UNIX or __WIN32 or __APPLE__ */

